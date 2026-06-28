#pragma once

#include "benchmark.hpp"

namespace bench {

Result run_cpu(const Config& config);
Result run_memory(const Config& config);
Result run_io(const Config& config);
Result run_mixed(const Config& config);

}  // namespace bench

