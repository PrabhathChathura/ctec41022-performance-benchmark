# Native Windows Profiling Evidence

1. Build the O0 and O3 binaries from an MSYS2 MinGW terminal with `make clean o0 o3`.
2. Open Windows Resource Monitor (`resmon.exe`) or Task Manager Performance view.
3. Run the CPU and memory workloads with the same frozen inputs used elsewhere.
4. Capture CPU utilization, active cores, and memory screenshots with visible labels.
5. Save screenshots under `evidence/windows/` using names such as `2026-06-28-resource-monitor-cpu-o3.png`.
6. Run `objdump -d -C build/o0/benchmark.exe` and the O3 equivalent from MSYS2 for assembly comparison.

Do not compare profiler-instrumented timings with normal benchmark timings.
