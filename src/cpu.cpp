#include "workloads.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <stdexcept>

#include <omp.h>

namespace bench {
namespace {

bool is_prime_baseline(std::uint64_t value) {
    if (value < 2) {
        return false;
    }
    const auto limit = static_cast<std::uint64_t>(std::sqrt(static_cast<long double>(value)));
    for (std::uint64_t divisor = 2; divisor <= limit; ++divisor) {
        if (value % divisor == 0) {
            return false;
        }
    }
    return true;
}

bool is_prime_optimized(std::uint64_t value) {
    if (value <= 3) {
        return value >= 2;
    }
    if (value % 2 == 0 || value % 3 == 0) {
        return false;
    }
    for (std::uint64_t divisor = 5; divisor <= value / divisor; divisor += 6) {
        if (value % divisor == 0 || value % (divisor + 2) == 0) {
            return false;
        }
    }
    return true;
}

}  // namespace

Result run_cpu(const Config& config) {
    if (config.size > 1'000'000'000ULL) {
        throw std::invalid_argument("CPU size exceeds the supported limit");
    }

    const bool optimized = config.implementation == "optimized";
    std::uint64_t prime_count = 0;
    std::uint64_t prime_sum = 0;

    omp_set_dynamic(0);
    omp_set_num_threads(config.threads);

    const std::clock_t cpu_start = std::clock();
    const auto wall_start = std::chrono::steady_clock::now();

#pragma omp parallel for reduction(+ : prime_count, prime_sum) schedule(static)
    for (long long candidate = 2; candidate <= static_cast<long long>(config.size); ++candidate) {
        const auto value = static_cast<std::uint64_t>(candidate);
        const bool prime = optimized ? is_prime_optimized(value) : is_prime_baseline(value);
        if (prime) {
            ++prime_count;
            prime_sum += value;
        }
    }

    const auto wall_end = std::chrono::steady_clock::now();
    const std::clock_t cpu_end = std::clock();

    Result result;
    result.wall_seconds = std::chrono::duration<double>(wall_end - wall_start).count();
    result.cpu_seconds = static_cast<double>(cpu_end - cpu_start) / CLOCKS_PER_SEC;
    result.operation_count = prime_count;
    result.checksum = prime_sum;
    return result;
}

}  // namespace bench

