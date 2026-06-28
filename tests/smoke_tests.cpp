#include "workloads.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {

bench::Config base_config(const std::filesystem::path& temp_dir) {
    bench::Config config;
    config.implementation = "baseline";
    config.threads = 1;
    config.seed = 42;
    config.repetition = 1;
    config.environment = "smoke";
    config.run_id = "smoke";
    config.temp_dir = temp_dir;
    return config;
}

}  // namespace

int main() {
    const auto temp_dir = std::filesystem::temp_directory_path() / "performance-benchmark-smoke";
    std::filesystem::remove_all(temp_dir);
    std::filesystem::create_directories(temp_dir);

    auto cpu_baseline = base_config(temp_dir);
    cpu_baseline.workload = "cpu";
    cpu_baseline.size = 100;
    const bench::Result cpu_a = bench::run_cpu(cpu_baseline);
    assert(cpu_a.operation_count == 25);
    assert(cpu_a.checksum == 1'060);

    auto cpu_optimized = cpu_baseline;
    cpu_optimized.implementation = "optimized";
    cpu_optimized.threads = 6;
    const bench::Result cpu_b = bench::run_cpu(cpu_optimized);
    assert(cpu_b.operation_count == cpu_a.operation_count);
    assert(cpu_b.checksum == cpu_a.checksum);

    auto memory_baseline = base_config(temp_dir);
    memory_baseline.workload = "memory";
    memory_baseline.size = 64;
    const bench::Result memory_a = bench::run_memory(memory_baseline);

    auto memory_optimized = memory_baseline;
    memory_optimized.implementation = "optimized";
    memory_optimized.threads = 6;
    const bench::Result memory_b = bench::run_memory(memory_optimized);
    assert(memory_b.operation_count == memory_a.operation_count);
    assert(memory_b.checksum == memory_a.checksum);

    auto io_baseline = base_config(temp_dir);
    io_baseline.workload = "io";
    io_baseline.size = 1'000;
    const bench::Result io_a = bench::run_io(io_baseline);

    auto io_optimized = io_baseline;
    io_optimized.implementation = "optimized";
    const bench::Result io_b = bench::run_io(io_optimized);
    assert(io_b.operation_count == io_a.operation_count);
    assert(io_b.checksum == io_a.checksum);

    auto io_invalid = io_baseline;
    io_invalid.temp_dir = temp_dir / "missing";
    bool invalid_path_rejected = false;
    try {
        static_cast<void>(bench::run_io(io_invalid));
    } catch (const std::invalid_argument&) {
        invalid_path_rejected = true;
    }
    assert(invalid_path_rejected);

    auto mixed_baseline = base_config(temp_dir);
    mixed_baseline.workload = "mixed";
    mixed_baseline.size = 2'000;
    const bench::Result mixed_a = bench::run_mixed(mixed_baseline);

    auto mixed_optimized = mixed_baseline;
    mixed_optimized.implementation = "optimized";
    const bench::Result mixed_b = bench::run_mixed(mixed_optimized);
    assert(mixed_b.operation_count == mixed_a.operation_count);
    assert(mixed_b.checksum == mixed_a.checksum);

    std::filesystem::remove_all(temp_dir);
    std::cout << "smoke tests passed\n";
    return 0;
}
