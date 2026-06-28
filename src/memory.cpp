#include "workloads.hpp"

#include <chrono>
#include <cstdint>
#include <ctime>
#include <limits>
#include <stdexcept>
#include <vector>

#include <omp.h>

namespace bench {

Result run_memory(const Config& config) {
    if (config.size == 0 || config.size > 16'384) {
        throw std::invalid_argument("memory matrix dimension must be between 1 and 16384");
    }
    if (config.size > std::numeric_limits<std::size_t>::max() / config.size) {
        throw std::invalid_argument("memory matrix size overflows this platform");
    }

    const std::size_t dimension = static_cast<std::size_t>(config.size);
    const std::size_t elements = dimension * dimension;
    if (elements > (1ULL << 28)) {
        throw std::invalid_argument("memory workload would allocate more than 1 GiB");
    }

    std::vector<std::uint32_t> matrix(elements);
    for (std::size_t index = 0; index < elements; ++index) {
        matrix[index] = static_cast<std::uint32_t>((index * 1'103'515'245ULL + config.seed * 12'345ULL) % 1'024ULL);
    }

    constexpr std::uint64_t passes = 4;
    std::uint64_t sum = 0;
    omp_set_dynamic(0);
    omp_set_num_threads(config.threads);

    const std::clock_t cpu_start = std::clock();
    const auto wall_start = std::chrono::steady_clock::now();

    if (config.implementation == "baseline") {
        for (std::uint64_t pass = 0; pass < passes; ++pass) {
#pragma omp parallel for reduction(+ : sum) schedule(static)
            for (long long column = 0; column < static_cast<long long>(dimension); ++column) {
                for (std::size_t row = 0; row < dimension; ++row) {
                    sum += matrix[row * dimension + static_cast<std::size_t>(column)];
                }
            }
        }
    } else {
        for (std::uint64_t pass = 0; pass < passes; ++pass) {
#pragma omp parallel for reduction(+ : sum) schedule(static)
            for (long long row = 0; row < static_cast<long long>(dimension); ++row) {
                const std::size_t offset = static_cast<std::size_t>(row) * dimension;
                for (std::size_t column = 0; column < dimension; ++column) {
                    sum += matrix[offset + column];
                }
            }
        }
    }

    const auto wall_end = std::chrono::steady_clock::now();
    const std::clock_t cpu_end = std::clock();

    Result result;
    result.wall_seconds = std::chrono::duration<double>(wall_end - wall_start).count();
    result.cpu_seconds = static_cast<double>(cpu_end - cpu_start) / CLOCKS_PER_SEC;
    result.bytes_processed = static_cast<std::uint64_t>(elements) * sizeof(std::uint32_t) * passes;
    result.operation_count = static_cast<std::uint64_t>(elements) * passes;
    result.checksum = sum;
    return result;
}

}  // namespace bench

