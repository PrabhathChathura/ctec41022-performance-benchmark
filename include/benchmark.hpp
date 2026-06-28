#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace bench {

struct Config {
    std::string workload;
    std::string implementation;
    int threads = 1;
    std::uint64_t size = 0;
    std::uint64_t seed = 0;
    int repetition = 0;
    std::string environment;
    std::string run_id;
    std::filesystem::path output_path;
    std::filesystem::path temp_dir;
};

struct Result {
    double wall_seconds = 0.0;
    double cpu_seconds = 0.0;
    std::uint64_t bytes_processed = 0;
    std::uint64_t operation_count = 0;
    std::uint64_t checksum = 0;
};

}  // namespace bench

