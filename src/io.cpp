#include "workloads.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace bench {
namespace {

struct Record {
    std::uint64_t id;
    std::uint64_t key;
    std::uint64_t value;
    std::uint64_t check;
};

static_assert(sizeof(Record) == 32, "I/O record must remain fixed at 32 bytes");

std::uint64_t mix(std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

Record make_record(std::uint64_t id, std::uint64_t seed) {
    Record record{};
    record.id = id;
    record.key = mix(seed ^ id);
    record.value = mix(record.key + seed);
    record.check = record.id ^ record.key ^ record.value ^ 0xa5a5a5a5a5a5a5a5ULL;
    return record;
}

std::uint64_t record_checksum(const Record& record) {
    return mix(record.id ^ record.key ^ record.value ^ record.check);
}

void verify_record(const Record& actual, std::uint64_t id, std::uint64_t seed) {
    const Record expected = make_record(id, seed);
    if (actual.id != expected.id || actual.key != expected.key ||
        actual.value != expected.value || actual.check != expected.check) {
        throw std::runtime_error("file I/O verification failed at record " + std::to_string(id));
    }
}

std::string safe_name(std::string value) {
    for (char& character : value) {
        const bool valid = (character >= 'a' && character <= 'z') ||
                           (character >= 'A' && character <= 'Z') ||
                           (character >= '0' && character <= '9') || character == '-' || character == '_';
        if (!valid) {
            character = '_';
        }
    }
    return value;
}

class TemporaryFile {
public:
    explicit TemporaryFile(std::filesystem::path path) : path_(std::move(path)) {}
    ~TemporaryFile() {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }
    const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

}  // namespace

Result run_io(const Config& config) {
    if (config.size > std::numeric_limits<std::uint64_t>::max() / (2ULL * sizeof(Record))) {
        throw std::invalid_argument("file I/O size overflows byte count");
    }
    if (!std::filesystem::is_directory(config.temp_dir)) {
        throw std::invalid_argument("temporary directory does not exist: " + config.temp_dir.string());
    }

    const std::uint64_t file_bytes = config.size * sizeof(Record);
    const auto space = std::filesystem::space(config.temp_dir);
    if (space.available < file_bytes + (1ULL << 20U)) {
        throw std::runtime_error("temporary filesystem has insufficient free space");
    }

    const auto unique = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    TemporaryFile temporary(config.temp_dir /
                            ("io-" + safe_name(config.run_id) + "-" +
                             std::to_string(config.repetition) + "-" + std::to_string(unique) + ".bin"));

    const std::clock_t cpu_start = std::clock();
    const auto wall_start = std::chrono::steady_clock::now();

    {
        std::ofstream output(temporary.path(), std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("cannot create temporary I/O file");
        }

        if (config.implementation == "baseline") {
            for (std::uint64_t id = 0; id < config.size; ++id) {
                const Record record = make_record(id, config.seed);
                output.write(reinterpret_cast<const char*>(&record), sizeof(record));
                if (!output) {
                    throw std::runtime_error("failed while writing baseline I/O data");
                }
            }
        } else {
            constexpr std::size_t chunk_bytes = 1U << 20U;
            constexpr std::size_t records_per_chunk = chunk_bytes / sizeof(Record);
            std::vector<Record> buffer(records_per_chunk);
            std::uint64_t next_id = 0;
            while (next_id < config.size) {
                const std::size_t count = static_cast<std::size_t>(
                    std::min<std::uint64_t>(records_per_chunk, config.size - next_id));
                for (std::size_t index = 0; index < count; ++index) {
                    buffer[index] = make_record(next_id + index, config.seed);
                }
                output.write(reinterpret_cast<const char*>(buffer.data()),
                             static_cast<std::streamsize>(count * sizeof(Record)));
                if (!output) {
                    throw std::runtime_error("failed while writing optimized I/O data");
                }
                next_id += count;
            }
        }
        output.close();
        if (!output) {
            throw std::runtime_error("failed while closing temporary I/O file");
        }
    }

    std::uint64_t checksum = 0;
    {
        std::ifstream input(temporary.path(), std::ios::binary);
        if (!input) {
            throw std::runtime_error("cannot reopen temporary I/O file");
        }

        if (config.implementation == "baseline") {
            for (std::uint64_t id = 0; id < config.size; ++id) {
                Record record{};
                input.read(reinterpret_cast<char*>(&record), sizeof(record));
                if (!input) {
                    throw std::runtime_error("failed while reading baseline I/O data");
                }
                verify_record(record, id, config.seed);
                checksum += record_checksum(record);
            }
        } else {
            constexpr std::size_t chunk_bytes = 1U << 20U;
            constexpr std::size_t records_per_chunk = chunk_bytes / sizeof(Record);
            std::vector<Record> buffer(records_per_chunk);
            std::uint64_t next_id = 0;
            while (next_id < config.size) {
                const std::size_t count = static_cast<std::size_t>(
                    std::min<std::uint64_t>(records_per_chunk, config.size - next_id));
                input.read(reinterpret_cast<char*>(buffer.data()),
                           static_cast<std::streamsize>(count * sizeof(Record)));
                if (!input) {
                    throw std::runtime_error("failed while reading optimized I/O data");
                }
                for (std::size_t index = 0; index < count; ++index) {
                    verify_record(buffer[index], next_id + index, config.seed);
                    checksum += record_checksum(buffer[index]);
                }
                next_id += count;
            }
        }
    }

    const auto wall_end = std::chrono::steady_clock::now();
    const std::clock_t cpu_end = std::clock();

    Result result;
    result.wall_seconds = std::chrono::duration<double>(wall_end - wall_start).count();
    result.cpu_seconds = static_cast<double>(cpu_end - cpu_start) / CLOCKS_PER_SEC;
    result.bytes_processed = file_bytes * 2;
    result.operation_count = config.size;
    result.checksum = checksum;
    return result;
}

}  // namespace bench
