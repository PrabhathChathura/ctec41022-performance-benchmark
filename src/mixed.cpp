#include "workloads.hpp"

#include <algorithm>
#include <array>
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

struct MixedRecord {
    std::uint64_t id;
    std::uint64_t key;
    std::uint64_t value;
};

std::uint64_t mix(std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

MixedRecord make_record(std::uint64_t id, std::uint64_t seed) {
    return MixedRecord{id, mix(seed ^ id), mix(seed + id * 17ULL)};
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

class TemporaryFiles {
public:
    TemporaryFiles(std::filesystem::path input, std::filesystem::path summary)
        : input_(std::move(input)), summary_(std::move(summary)) {}
    ~TemporaryFiles() {
        std::error_code error;
        std::filesystem::remove(input_, error);
        error.clear();
        std::filesystem::remove(summary_, error);
    }
    const std::filesystem::path& input() const { return input_; }
    const std::filesystem::path& summary() const { return summary_; }

private:
    std::filesystem::path input_;
    std::filesystem::path summary_;
};

}  // namespace

Result run_mixed(const Config& config) {
    if (config.size > 100'000'000ULL) {
        throw std::invalid_argument("mixed workload record count exceeds the supported limit");
    }
    if (config.size > std::numeric_limits<std::uint64_t>::max() / sizeof(MixedRecord)) {
        throw std::invalid_argument("mixed workload size overflows byte count");
    }
    if (!std::filesystem::is_directory(config.temp_dir)) {
        throw std::invalid_argument("temporary directory does not exist: " + config.temp_dir.string());
    }

    const std::uint64_t input_bytes = config.size * sizeof(MixedRecord);
    const auto space = std::filesystem::space(config.temp_dir);
    if (space.available < input_bytes + (1ULL << 20U)) {
        throw std::runtime_error("temporary filesystem has insufficient free space");
    }

    const auto unique = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    const std::string prefix = "mixed-" + safe_name(config.run_id) + "-" +
                               std::to_string(config.repetition) + "-" + std::to_string(unique);
    TemporaryFiles temporary(config.temp_dir / (prefix + ".bin"),
                             config.temp_dir / (prefix + ".summary"));

    {
        std::ofstream output(temporary.input(), std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("cannot create mixed-workload input file");
        }
        for (std::uint64_t id = 0; id < config.size; ++id) {
            const MixedRecord record = make_record(id, config.seed);
            output.write(reinterpret_cast<const char*>(&record), sizeof(record));
        }
        if (!output) {
            throw std::runtime_error("failed while generating mixed-workload input");
        }
    }

    const std::clock_t cpu_start = std::clock();
    const auto wall_start = std::chrono::steady_clock::now();

    std::vector<MixedRecord> records;
    if (config.implementation == "optimized") {
        records.reserve(static_cast<std::size_t>(config.size));
    }

    {
        std::ifstream input(temporary.input(), std::ios::binary);
        if (!input) {
            throw std::runtime_error("cannot read mixed-workload input file");
        }
        MixedRecord record{};
        while (input.read(reinterpret_cast<char*>(&record), sizeof(record))) {
            records.push_back(record);
        }
        if (!input.eof()) {
            throw std::runtime_error("failed while reading mixed-workload input");
        }
    }

    if (records.size() != config.size) {
        throw std::runtime_error("mixed-workload record count mismatch");
    }

    if (config.implementation == "baseline") {
        std::vector<MixedRecord> transformed;
        for (MixedRecord record : records) {
            record.value ^= mix(record.key + config.seed);
            transformed.push_back(record);
        }
        records = std::move(transformed);
    } else {
        for (MixedRecord& record : records) {
            record.value ^= mix(record.key + config.seed);
        }
    }

    std::sort(records.begin(), records.end(), [](const MixedRecord& left, const MixedRecord& right) {
        return left.key < right.key || (left.key == right.key && left.id < right.id);
    });

    const std::uint64_t query_count = std::min<std::uint64_t>(128, config.size);
    std::uint64_t found = 0;
    for (std::uint64_t query = 0; query < query_count; ++query) {
        const std::uint64_t source_id = (query * 7'919ULL) % config.size;
        const std::uint64_t wanted_key = make_record(source_id, config.seed).key;
        if (config.implementation == "baseline") {
            const auto match = std::find_if(records.begin(), records.end(), [wanted_key](const MixedRecord& record) {
                return record.key == wanted_key;
            });
            found += match != records.end();
        } else {
            const auto match = std::lower_bound(records.begin(), records.end(), wanted_key,
                                                [](const MixedRecord& record, std::uint64_t key) {
                                                    return record.key < key;
                                                });
            found += match != records.end() && match->key == wanted_key;
        }
    }

    std::uint64_t checksum = found;
    for (const MixedRecord& record : records) {
        checksum ^= mix(record.id ^ record.key ^ record.value);
    }

    const std::array<std::uint64_t, 3> summary{static_cast<std::uint64_t>(records.size()), found, checksum};
    {
        std::ofstream output(temporary.summary(), std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char*>(summary.data()),
                     static_cast<std::streamsize>(summary.size() * sizeof(summary.front())));
        if (!output) {
            throw std::runtime_error("failed while writing mixed-workload summary");
        }
    }

    const auto wall_end = std::chrono::steady_clock::now();
    const std::clock_t cpu_end = std::clock();

    Result result;
    result.wall_seconds = std::chrono::duration<double>(wall_end - wall_start).count();
    result.cpu_seconds = static_cast<double>(cpu_end - cpu_start) / CLOCKS_PER_SEC;
    result.bytes_processed = input_bytes + summary.size() * sizeof(summary.front());
    result.operation_count = config.size + query_count;
    result.checksum = checksum;
    return result;
}

}  // namespace bench
