#include "workloads.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

#ifndef SOURCE_REVISION
#define SOURCE_REVISION "unknown"
#endif

#ifndef OPTIMIZATION_LABEL
#define OPTIMIZATION_LABEL "unknown"
#endif

namespace {

constexpr const char* csv_header =
    "run_id,timestamp_utc,source_revision,environment,os,compiler,workload,implementation,"
    "optimization_level,threads,input_size,seed,repetition,wall_time_seconds,cpu_time_seconds,"
    "cpu_utilization_percent,bytes_processed,operation_count,throughput_mib_per_second,checksum,status";

void print_usage(std::ostream& output) {
    output << "Usage: benchmark --workload <cpu|memory|io|mixed> "
              "--implementation <baseline|optimized> --threads <1|6> --size <n> "
              "--seed <n> --repetition <n> --environment <label> --run-id <id> "
              "--output <csv> --temp-dir <directory>\n";
}

std::uint64_t parse_u64(const std::string& value, const std::string& option) {
    if (value.empty() || value.front() == '-') {
        throw std::invalid_argument(option + " requires a non-negative integer");
    }
    std::size_t consumed = 0;
    std::uint64_t parsed = 0;
    try {
        parsed = std::stoull(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " requires a non-negative integer");
    }
    if (consumed != value.size()) {
        throw std::invalid_argument(option + " requires a non-negative integer");
    }
    return parsed;
}

int parse_int(const std::string& value, const std::string& option) {
    std::size_t consumed = 0;
    int parsed = 0;
    try {
        parsed = std::stoi(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument(option + " requires an integer");
    }
    if (consumed != value.size()) {
        throw std::invalid_argument(option + " requires an integer");
    }
    return parsed;
}

bench::Config parse_config(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        print_usage(std::cout);
        std::exit(0);
    }
    if (argc < 3 || argc % 2 == 0) {
        throw std::invalid_argument("options must be provided as --name value pairs");
    }

    std::map<std::string, std::string> options;
    for (int index = 1; index < argc; index += 2) {
        const std::string name = argv[index];
        if (name.rfind("--", 0) != 0) {
            throw std::invalid_argument("unexpected argument: " + name);
        }
        if (!options.emplace(name, argv[index + 1]).second) {
            throw std::invalid_argument("duplicate option: " + name);
        }
    }

    const auto required = [&options](const std::string& name) -> const std::string& {
        const auto found = options.find(name);
        if (found == options.end() || found->second.empty()) {
            throw std::invalid_argument("missing required option: " + name);
        }
        return found->second;
    };

    bench::Config config;
    config.workload = required("--workload");
    config.implementation = required("--implementation");
    config.threads = parse_int(required("--threads"), "--threads");
    config.size = parse_u64(required("--size"), "--size");
    config.seed = parse_u64(required("--seed"), "--seed");
    config.repetition = parse_int(required("--repetition"), "--repetition");
    config.environment = required("--environment");
    config.run_id = required("--run-id");
    config.output_path = required("--output");
    config.temp_dir = required("--temp-dir");

    if (options.size() != 10) {
        throw std::invalid_argument("unknown option supplied");
    }
    if (config.workload != "cpu" && config.workload != "memory" &&
        config.workload != "io" && config.workload != "mixed") {
        throw std::invalid_argument("unsupported workload: " + config.workload);
    }
    if (config.implementation != "baseline" && config.implementation != "optimized") {
        throw std::invalid_argument("implementation must be baseline or optimized");
    }
    if (config.threads != 1 && config.threads != 6) {
        throw std::invalid_argument("thread count must be 1 or 6");
    }
    if ((config.workload == "io" || config.workload == "mixed") && config.threads != 1) {
        throw std::invalid_argument("I/O and mixed workloads are intentionally single-threaded");
    }
    if (config.size == 0) {
        throw std::invalid_argument("size must be greater than zero");
    }
    if (config.repetition < 0) {
        throw std::invalid_argument("repetition must be non-negative");
    }
    if (!std::filesystem::is_directory(config.temp_dir)) {
        throw std::invalid_argument("temporary directory does not exist");
    }
    const auto parent = config.output_path.parent_path();
    if (!parent.empty() && !std::filesystem::is_directory(parent)) {
        throw std::invalid_argument("CSV output directory does not exist");
    }
    return config;
}

std::string csv_escape(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) {
        return value;
    }
    std::string escaped = "\"";
    for (char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }
    escaped += '"';
    return escaped;
}

std::string timestamp_utc() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
#ifdef _WIN32
    gmtime_s(&utc, &time);
#else
    gmtime_r(&time, &utc);
#endif
    std::ostringstream output;
    output << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return output.str();
}

std::string os_label() {
#ifdef _WIN32
    return "windows";
#elif defined(__linux__)
    return "linux";
#else
    return "unknown";
#endif
}

void append_result(const bench::Config& config, const bench::Result& result, const std::string& status) {
    bool write_header = !std::filesystem::exists(config.output_path);
    if (!write_header) {
        std::ifstream existing(config.output_path);
        std::string first_line;
        std::getline(existing, first_line);
        if (!existing && first_line.empty()) {
            throw std::runtime_error("cannot read existing CSV output");
        }
        if (first_line != csv_header) {
            throw std::runtime_error("existing CSV header is incompatible");
        }
    }

    std::ofstream output(config.output_path, std::ios::app);
    if (!output) {
        throw std::runtime_error("cannot open CSV output");
    }
    if (write_header) {
        output << csv_header << '\n';
    }

    const double cpu_utilization = result.wall_seconds > 0.0
                                            ? result.cpu_seconds / result.wall_seconds * 100.0
                                            : 0.0;
    const double throughput = result.wall_seconds > 0.0
                                  ? static_cast<double>(result.bytes_processed) / (1024.0 * 1024.0) /
                                        result.wall_seconds
                                  : 0.0;

    output << csv_escape(config.run_id) << ',' << timestamp_utc() << ',' << SOURCE_REVISION << ','
           << csv_escape(config.environment) << ',' << os_label() << ',' << csv_escape(__VERSION__) << ','
           << config.workload << ',' << config.implementation << ',' << OPTIMIZATION_LABEL << ','
           << config.threads << ',' << config.size << ',' << config.seed << ',' << config.repetition << ','
           << std::fixed << std::setprecision(9) << result.wall_seconds << ',' << result.cpu_seconds << ','
           << cpu_utilization << ',' << result.bytes_processed << ',' << result.operation_count << ','
           << throughput << ',' << result.checksum << ',' << status << '\n';
    if (!output) {
        throw std::runtime_error("failed while writing CSV output");
    }
}

bench::Result run_workload(const bench::Config& config) {
    if (config.workload == "cpu") {
        return bench::run_cpu(config);
    }
    if (config.workload == "memory") {
        return bench::run_memory(config);
    }
    if (config.workload == "io") {
        return bench::run_io(config);
    }
    return bench::run_mixed(config);
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const bench::Config config = parse_config(argc, argv);
        try {
            const bench::Result result = run_workload(config);
            append_result(config, result, "ok");
            std::cout << "workload=" << config.workload << " implementation=" << config.implementation
                      << " threads=" << config.threads << " seconds=" << std::fixed << std::setprecision(6)
                      << result.wall_seconds << " checksum=" << result.checksum << '\n';
            return 0;
        } catch (const std::exception& error) {
            try {
                append_result(config, bench::Result{}, "error");
            } catch (const std::exception& csv_error) {
                std::cerr << "result logging failed: " << csv_error.what() << '\n';
            }
            throw;
        }
    } catch (const std::exception& error) {
        std::cerr << "benchmark error: " << error.what() << '\n';
        print_usage(std::cerr);
        return 1;
    }
}
