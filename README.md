# Cross-Environment C++ Performance Benchmarks

This repository contains the CPU, memory, file I/O, and mixed workloads for the performance-analysis assignment. The same C++17 source is intended to run on native Windows, Ubuntu on WSL2, and Docker.

## Build and test in WSL2

```bash
make o0 o3
make smoke
```

List the available targets with `make help`. Do not collect official measurements until the environment checks in the implementation plan pass and pilot sizes have been frozen.

## Documents

- Design: `docs/superpowers/specs/2026-06-28-performance-benchmark-suite-design.md`
- Implementation plan: `docs/superpowers/plans/2026-06-28-performance-benchmark-suite.md`

Raw measurements and conclusions must come from real executions. The repository contains no fabricated benchmark evidence.

