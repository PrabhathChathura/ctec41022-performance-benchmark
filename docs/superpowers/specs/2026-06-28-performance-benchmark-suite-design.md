# Cross-Environment C++ Performance Benchmark Suite

**Status:** Approved design  
**Date:** 2026-06-28  
**Project root:** `new assignment/`  

## 1. Purpose

Build a small, repeatable C++17 benchmark suite that measures CPU, memory, file I/O, and mixed-workload performance in three execution environments on one physical computer:

1. Native Windows
2. Ubuntu on WSL2
3. An Ubuntu-based Docker container running through Docker Desktop

The project must collect credible measurements, profile bottlenecks, quantify optimization effects, and provide the evidence needed for the assignment's 15–20-page technical report. The existing e-commerce repositories are outside this project's scope and will not be changed.

## 2. Goals and Success Criteria

The completed submission will:

- implement all four required workload categories;
- compare `-O0` with `-O3` builds;
- run a supplementary CPU-only `-O0/-O1/-O2/-O3` compiler-level sweep aligned with the lecture material;
- compare single-threaded with six-thread OpenMP execution where applicable;
- use at least two profiling or performance-analysis tools;
- run the same inputs and repetitions in all three environments;
- preserve raw results and produce reproducible summary statistics;
- verify correctness with deterministic results or checksums;
- quantify environment, compiler, threading, and targeted-code optimization effects;
- answer all eight analysis questions from the assignment brief;
- include source, scripts, evidence, charts, report content, and an AI-use declaration.

Success means producing an evidence-backed submission, not obtaining a particular environment ranking or speedup.

## 3. Constraints and Declared Limitations

- Only one physical Intel Core i5-8500 computer is available. It has six physical cores and six hardware threads.
- Different physical hardware and SSD-versus-HDD comparisons cannot be performed. The report will state this rather than inventing results.
- Native Ubuntu is unavailable. Native Windows is the native baseline.
- Docker Desktop uses WSL2. Docker-versus-WSL2 measures incremental container overhead, not an independent hypervisor.
- Native Windows uses MinGW-w64 GCC while Linux uses Linux GCC and glibc. Environment comparisons therefore include operating-system, runtime, and potentially compiler-version effects. Exact versions will be recorded.
- OS page caches affect application-visible file I/O measurements. The project will not describe these results as raw-device benchmarks.
- The Windows `C:` drive must have at least 20 GiB free before setup or experiments. Current disk exhaustion and Docker issues must be resolved first.
- If the lecturer explicitly requires native Ubuntu, the environment design must be reviewed before experiments begin.

## 4. Simplicity Boundaries

The project will use one command-line executable, four focused workload modules, thin environment scripts, and one analysis script. It will not add a database, web interface, service architecture, package manager, custom benchmark framework, or unnecessary abstraction.

The initial repository structure will be:

```text
new assignment/
├── assignemnt
├── README.md
├── Makefile
├── Dockerfile
├── include/
│   ├── benchmark.hpp
│   └── workloads.hpp
├── src/
│   ├── main.cpp
│   ├── cpu.cpp
│   ├── memory.cpp
│   ├── io.cpp
│   └── mixed.cpp
├── tests/
│   └── smoke_tests.cpp
├── scripts/
│   ├── linux/
│   ├── windows/
│   └── analyze.py
├── results/
│   ├── raw/
│   │   ├── windows/
│   │   ├── wsl2/
│   │   └── docker/
│   └── processed/
├── evidence/
│   ├── windows/
│   ├── wsl2/
│   └── docker/
├── report/
└── docs/superpowers/specs/
```

Directories for generated results and evidence will contain short instructions explaining the expected artifacts, but no fabricated measurements.

## 5. Program Interface and Components

The executable will accept explicit command-line options for:

- workload: `cpu`, `memory`, `io`, or `mixed`;
- implementation: `baseline` or `optimized`;
- thread count: `1` or `6` for parallel-capable workloads;
- workload size;
- deterministic seed;
- repetition number;
- environment label;
- result CSV path;
- temporary file directory for I/O workloads.

Each workload module will expose a narrow function that accepts validated configuration and returns a result containing elapsed time, process CPU time, throughput when relevant, checksum, and operation count. `main.cpp` will own argument parsing, timing coordination, validation, status reporting, and CSV output.

The program will calculate approximate process CPU utilization as:

```text
process CPU seconds / wall-clock seconds × 100
```

Values above 100% are valid for multithreaded execution. Peak memory will be collected by external tools because there is no simple portable C++17 API for it.

## 6. Workload Definitions

### 6.1 CPU Workload

Count prime numbers in a configurable integer range.

- Baseline: for each candidate, test every integer divisor from 2 through `floor(sqrt(candidate))`.
- Optimized: handle divisibility by 2 and 3 directly, then test only divisors of the form `6k ± 1` through the square root.
- Parallel mode: distribute independent candidate checks using an OpenMP reduction.
- Correctness: prime count and checksum must match across implementations, builds, thread counts, and environments.

This workload demonstrates algorithmic, compiler, and parallel optimization.

### 6.2 Memory Workload

Initialize a deterministic flattened matrix and repeatedly calculate an integer reduction.

- Baseline: cache-unfriendly column-major traversal of row-major storage.
- Optimized: cache-friendly row-major traversal.
- Parallel mode: OpenMP reduction over independent ranges.
- Correctness: both traversal orders must produce the same exact checksum.

The matrix will be large enough to exceed CPU cache while remaining safe within the WSL memory allocation.

### 6.3 File I/O Workload

Generate, write, read, and verify fixed-size deterministic binary records.

- Baseline: perform one-record read/write operations.
- Optimized: process 1 MiB (1,048,576-byte) chunks using a reusable buffer.
- Metrics: write time, read time, total time, bytes processed, and MiB/s.
- Correctness: record count and content checksum must match the generated dataset.

Timed files will live on each environment's native filesystem: NTFS for Windows, the WSL ext4 virtual disk for WSL2, and the container writable filesystem for Docker. Timed Docker files will not use a Windows bind mount. Temporary files will use unique names and be deleted after each validation attempt.

### 6.4 Mixed Workload

Run a deterministic data-processing pipeline:

1. load binary records;
2. transform selected fields;
3. sort records by key;
4. execute deterministic searches;
5. write a compact summary;
6. produce a checksum.

The baseline will use straightforward vector growth and temporary intermediate buffers. The optimized implementation will reserve known vector capacity, reuse buffers, and remove repeated work confirmed by profiling. Both versions must perform the same logical operations and produce identical results.

## 7. Builds and Optimization Matrix

The normal measurement builds will be:

| Build | Compiler flags | Purpose |
| --- | --- | --- |
| O0 | `-O0 -fopenmp` | Compiler-unoptimized comparison |
| O1 | `-O1 -fopenmp` | Supplementary CPU compiler-level sweep |
| O2 | `-O2 -fopenmp` | Supplementary CPU compiler-level sweep |
| O3 | `-O3 -fopenmp` | Compiler-optimized comparison |

The executable will select one or six threads at runtime. CPU and memory workloads will run both modes. I/O and mixed workloads will remain single-threaded because concurrency would change those workloads and add coordination without improving the required comparison.

Profiling will use separate instrumented builds:

- `-O2 -g -pg` with OpenMP pragmas disabled for `gprof`, because `gprof` does not attribute multithreaded samples reliably;
- `-O1 -g -fno-omit-frame-pointer` for Valgrind.

The complete workload matrix uses O0 and O3. O1 and O2 are limited to a focused CPU experiment so compiler-level effects are visible without multiplying every configuration. Instrumented build timings will not be mixed with normal benchmark timings. Official cross-environment builds will not use `-march=native`, because it would weaken portability and compiler comparability.

## 8. Environment Setup and Characterization

### 8.1 Native Windows

- Install MSYS2 with MinGW-w64 GCC, Make, and binutils.
- Record Windows version, CPU, core/thread count, installed RAM, physical storage type, GCC version, and power mode.
- Use Windows Resource Monitor or Task Manager for screenshots and native resource evidence.

### 8.2 Ubuntu on WSL2

- Use the healthy `Ubuntu` distribution, not the damaged `Ubuntu-24.04` distribution.
- Install GCC/G++, Make, GNU time, Valgrind, htop, and sysstat.
- Record `/etc/os-release`, `lscpu`, `free -h`, `lsblk`, WSL version, GCC version, and the effective WSL memory/swap allocation.

### 8.3 Docker

- Build an Ubuntu-based image containing the same Linux build and profiling tools.
- Record base-image digest, OS, GCC version, visible CPU count, effective memory limits, and Docker version.
- Keep resource limits fixed for every run and document them.

## 9. Experimental Protocol

### 9.1 Pilot Calibration

Before official collection, run unrecorded pilot tests to select one input size per workload that takes approximately 5–15 seconds on the slowest normal configuration. Once selected, sizes and seeds are frozen across environments. Calibration results are not official measurements.

### 9.2 Controls

- Connect AC power and use one fixed Windows power mode.
- Close unnecessary applications and wait for heavy background activity to settle.
- Use the same source revision, inputs, seeds, and requested thread counts.
- Run only one benchmark process at a time.
- Shut down Docker and other WSL distributions for native Windows measurements.
- Close Docker Desktop for WSL-only measurements.
- Run Docker measurements with the documented fixed Docker resources.
- Preserve each environment's native filesystem for its I/O workload.
- Record experiment date/time and any unavoidable background activity.

### 9.3 Repetition

For every official configuration:

1. run two unrecorded warm-ups;
2. run ten recorded repetitions;
3. verify the checksum after every run;
4. stop the configuration if validation fails;
5. append every attempt with an explicit status to a new session-specific raw CSV file; analysis includes only `ok` rows.

The scripts will run configuration groups consistently and allow a short cooldown between CPU-heavy groups.

## 10. Data Flow and Storage

```text
environment characterization
    → build requested variants
    → smoke-test correctness
    → pilot calibration
    → warm-ups
    → ten measured repetitions
    → immutable raw CSV files
    → analysis script
    → processed summaries and charts
    → technical report
```

The normalized result fields will include:

```text
run_id,timestamp_utc,source_revision,environment,os,compiler,
workload,implementation,optimization_level,threads,input_size,seed,
repetition,wall_time_seconds,cpu_time_seconds,cpu_utilization_percent,
bytes_processed,operation_count,throughput_mib_per_second,checksum,status
```

External profiling evidence will record peak memory and tool-specific metrics alongside, rather than altering, raw timing rows.

## 11. Profiling and Bottleneck Analysis

The required profiling evidence will use at least:

- GNU `time -v` for elapsed time, CPU usage, and peak resident memory on Linux;
- `gprof` for function-level CPU hotspot evidence.

Valgrind Cachegrind will compare cache references and misses for column-major versus row-major traversal. `objdump` and GNU `size` will compare O0/O3 assembly and binary size. Windows Resource Monitor or Task Manager will provide native Windows screenshots. `perf` is optional because WSL2 access to performance counters may be unavailable or require disproportionate setup.

Profiling occurs before targeted optimization. The report will connect each chosen optimization to observed evidence. Candidate changes are deliberately limited to:

- improved prime divisor checking;
- cache-friendly matrix traversal;
- reusable large I/O buffers;
- capacity reservation and buffer reuse in the mixed pipeline;
- OpenMP on independent CPU or memory operations.

No optimization will be claimed unless normal-build measurements quantify it.

## 12. Analysis Method

The analysis script will use Python's `csv` and `statistics` modules plus Matplotlib in WSL. The benchmark executable and measurement environments do not depend on Python.

For each configuration, it will report:

- all ten observations;
- median as the primary comparison statistic;
- arithmetic mean;
- minimum and maximum;
- sample standard deviation;
- coefficient of variation;
- throughput where relevant.

Calculated comparisons will include:

```text
compiler speedup = median(O0) / median(O3)
parallel speedup = median(1 thread) / median(6 threads)
optimization speedup = median(baseline) / median(optimized)
environment overhead % = (median(test) - median(reference)) / median(reference) × 100
```

Native Windows is the reference for overall environment overhead. WSL2 is the reference for incremental Docker overhead. Negative overhead indicates the tested environment was faster and will be reported as measured, not relabeled.

## 13. Error Handling and Data Integrity

- Invalid workload names, sizes, thread counts, seeds, paths, or output settings produce a clear error and non-zero exit status.
- Allocation, file-open, read, write, and verification failures produce non-zero status.
- Failed or checksum-mismatched attempts are retained with a failure status but excluded from statistics.
- Each official session receives a unique `run_id` and a new raw CSV file. Collection refuses to overwrite an existing session file.
- Raw CSV files are append-only within a session and are never overwritten by analysis.
- Result and temporary paths are distinct.
- Temporary names include environment, process, and repetition identifiers.
- Cleanup removes only files created by the current benchmark run.
- Existing user files are never overwritten.
- Before I/O experiments, scripts verify that the target filesystem has sufficient free space.

## 14. Testing Strategy

A lightweight smoke-test executable will use small deterministic inputs and standard assertions. It will verify:

- known prime counts;
- equality of baseline and optimized CPU results;
- equality of row-major and column-major memory checksums;
- exact binary-record write/read round trips;
- sorted order and expected searches in the mixed pipeline;
- invalid-argument failure behavior;
- identical checksums for O0/O3 and one/six-thread builds.

The smoke suite runs before official measurement in every environment. Performance thresholds will not be automated because normal timing variation would make them flaky. Cross-environment checksum equality provides the final correctness gate.

## 15. Report and Evidence Plan

The report will follow the required structure:

1. Introduction
2. Experimental Setup
3. Hardware and Software Configurations
4. Benchmark Design
5. Profiling Methodology
6. Results and Observations
7. Optimization Activities
8. Comparative Analysis
9. Conclusions and Recommendations
10. References
11. Appendix

Tables and charts will cover environment timing, O0/O3 speedup, single/six-thread speedup, baseline/optimized speedup, I/O throughput, peak memory, CPU utilization, and run variability. Evidence folders will hold clearly named screenshots and profiler outputs for each environment.

The report will answer every required analysis question directly. It will distinguish measurement from inference, discuss compiler/runtime and Docker-on-WSL2 confounders, and avoid claiming different-hardware or raw-device results.

The AI declaration will state that AI assisted with experiment design, code drafting, scripts, analysis structure, and report editing; all generated work was reviewed, compiled, tested, measured, and interpreted by the students, who remain responsible for it.

## 16. Implementation Order

After this design is reviewed, implementation planning will use this order:

1. restore adequate Windows disk space and working Docker access;
2. create repository scaffolding and environment setup documentation;
3. implement CLI configuration and result recording;
4. implement and smoke-test one workload at a time;
5. add build variants and OpenMP modes;
6. add environment collection and run scripts;
7. add profiler workflows;
8. add analysis and report templates;
9. perform pilot calibration;
10. execute official measurements and assemble the final report.

Each step must leave the project understandable and working before the next begins.
