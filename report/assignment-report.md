---
title: "Cross-Environment Software Performance Benchmarking and Optimization"
subtitle: "CTEC41022 – Software Hardware Optimization Techniques"
author:
  - "Student name: [ENTER NAME]"
  - "Student ID: [ENTER ID]"
  - "Group: [ENTER GROUP]"
date: "Submission date: [ENTER DATE]"
---

# Abstract

This project investigates how the same C++17 program behaves in three execution environments on one computer: native Windows 11, Ubuntu on Windows Subsystem for Linux 2 (WSL2), and an Ubuntu 24.04 Docker container. Four workloads were implemented to stress CPU computation, memory access, file input/output, and a mixed data-processing pipeline. Each workload has a straightforward baseline and a focused optimized version. Compiler optimization (`-O0` to `-O3`) and OpenMP execution with one and six threads were also compared.

The experiment used a fixed seed and fixed workload sizes. Every official configuration had two warm-ups followed by ten measured repetitions. A checksum was recorded for every run so that faster code could not silently produce a different answer. The final dataset contains 780 successful rows: 260 from each environment. Median time was used as the main result because it is less affected by occasional host interruptions than a single run or the arithmetic mean.

The largest improvement came from memory locality. At `-O3`, changing column-major traversal of row-major data to row-major traversal produced speedups from 27.85× on Windows to 46.83× on WSL2. The optimized CPU algorithm gained 2.37×–3.12×, chunked file I/O gained 2.37×–5.17×, and the mixed optimization gained 1.18×–1.93×. Six OpenMP threads improved optimized CPU execution by 3.81×–4.24×, but optimized memory execution improved by only 1.19×–1.56× because memory bandwidth became the limit. Native Windows was not the fastest in every test because it used GCC 16.1 while Linux used GCC 13.3, and the operating-system and filesystem paths also differed. Therefore, the results support workload-specific deployment decisions rather than one universal environment ranking.

# Introduction

## Background

Software performance depends on more than processor clock speed. The same source code may use different compilers, system libraries, schedulers, filesystems, virtualization layers, and resource limits. A program that is CPU-bound may react differently to WSL2 or containers than a program that repeatedly accesses storage. Compiler optimization can remove unnecessary instructions, but it cannot always repair a poor algorithm or a cache-unfriendly access pattern. These ideas are central to the lecture material for CTEC41022.

This assignment required at least three execution environments, four workload categories, at least two profiling tools, optimization activities, repeated measurements, and evidence-based answers to eight analysis questions. The selected environments were available on the same physical machine, allowing the software stack to change while the processor remained fixed.

## Aim and objectives

The aim was to create a small reproducible benchmark suite and use it to explain performance differences. The objectives were to:

- characterize the physical computer and the three software environments;
- implement CPU, memory, file I/O, and mixed workloads in C++17;
- compare baseline and optimized implementations without changing their outputs;
- compare GCC optimization levels, especially `-O0` and `-O3`;
- compare one-thread and six-thread OpenMP execution where appropriate;
- collect ten official repetitions per configuration;
- use GNU time, gprof, and Valgrind Cachegrind to identify bottlenecks;
- calculate speedup, variability, CPU utilization, throughput, and environment overhead;
- produce conclusions that are supported by raw measurements.

## Scope

The study uses one Intel Core i5-8500 computer. It does not compare different physical computers, a native Ubuntu installation, or separate SSD and HDD runs. Docker is hosted by the same WSL2 kernel, so Docker versus WSL2 represents incremental container and filesystem effects rather than an independent hypervisor. These boundaries are discussed again in the limitations section.

![Figure 1. Three measured environments and the shared analysis path.](figures/environment-flow.png){width=95%}

# Experimental Setup

## Physical hardware

The host is a desktop computer with an Intel Core i5-8500 processor. It has six physical cores, six logical processors, no simultaneous multithreading, and a base frequency of 3.00 GHz. WSL2 reported 192 KiB total L1 data cache, 192 KiB total L1 instruction cache, 1.5 MiB total L2 cache, and one shared 9 MiB L3 cache. Installed memory was 8,502,673,408 bytes, approximately 7.92 GiB.

Two SATA drives were detected: a 120 GB TEAM L5Lite3D SSD and a 1 TB Seagate ST1000DM010 HDD. The Windows C: volume was almost full during the experiment. To avoid growing the WSL virtual disk on C:, experiment repositories and large temporary files were placed on G:. This prevented a failed run but changed the WSL file-I/O path; this is an important limitation, not hidden data.

## Environment configuration

| Item | Native Windows | Ubuntu on WSL2 | Docker container |
|---|---|---|---|
| Operating system | Windows 11 Pro, build 26200 | Ubuntu 24.04.1 LTS | Ubuntu 24.04.4 LTS |
| Kernel / virtualization | Native Windows | Linux 6.6.114.1, Microsoft WSL2 | Same WSL2 kernel, container isolation |
| Visible CPUs | 6 | 6 | Limited to 6 |
| Memory | 7.92 GiB installed | About 3.8 GiB visible + 1 GiB swap | 3 GiB container limit |
| Compiler | MSYS2 GCC/G++ 16.1.0 | GCC/G++ 13.3.0 | GCC/G++ 13.3.0 |
| Build tool | GNU Make 4.4.1 | GNU Make 4.3 | GNU Make 4.3 |
| Profiling tools | gprof/binutils 2.46.1 | GNU time, gprof 2.42, Valgrind 3.22 | Same Linux tools installed in image |
| Timed I/O location | G: NTFS | G: through `/mnt/g` (DrvFs/9P) | Container overlay on an ext4 data image stored on G: |
| Source revision label | `2139dc4` | `2139dc4` | `2139dc4` |

Windows used the native MSYS2 UCRT64 toolchain. WSL2 used the healthy `Ubuntu` distribution. Docker Desktop's existing data virtual disk had ext4 I/O errors and became read-only. Existing Docker images and containers were permitted to be removed, but the active WSL session prevented safe detachment of that disk. A separate Docker Engine 29.6.1 was therefore run inside the healthy WSL2 distribution with a new ext4 data image on G:. The benchmark still ran in a genuine Ubuntu container with CPU and memory limits, while avoiding fabricated results or further damage to C:.

## Environment evidence

**SCREENSHOT 01 – Windows System Information or Task Manager showing CPU, cores, and memory**

![Replace with Screenshot 01.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 02 – WSL2 `lscpu`, `free -h`, and compiler version**

![Replace with Screenshot 02.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 03 – Docker version and container CPU/memory limits**

![Replace with Screenshot 03.](figures/screenshot-placeholder.png){width=78%}

The exact commands for these screenshots are listed in `report/SCREENSHOT-GUIDE.md` and Appendix A.

# Benchmark Design

## Program structure

One command-line executable owns argument validation, timing, checksum validation, and CSV output. Four focused source modules implement the workloads. This structure was deliberately kept simple: the task did not need a benchmark framework, database, web interface, or service architecture.

The executable accepts workload, implementation, thread count, size, seed, repetition, environment label, output file, run identifier, and temporary directory. Each successful call appends one normalized CSV row. Important fields include wall time, process CPU time, approximate CPU utilization, bytes processed, operation count, throughput, checksum, and status.

Approximate process CPU utilization is calculated as:

$$
\text{CPU utilization (\%)} = \frac{T_{CPU}}{T_{wall}} \times 100
$$

Values above 100% are valid when several threads consume CPU time concurrently.

## CPU-intensive workload

The CPU workload counts prime numbers up to 5,000,000. The baseline tests every possible divisor from 2 to the square root of each candidate. The optimized version handles 2 and 3 separately and tests divisors of the form $6k \pm 1$. The mathematical result is unchanged, but fewer remainder operations are executed. OpenMP distributes independent candidate values and combines the result with a reduction.

## Memory-intensive workload

The memory workload uses a flattened 8192 × 8192 logical matrix and repeats a deterministic integer reduction. The baseline visits row-major storage in column-major order. Consecutive accesses are far apart, so fewer useful values arrive in each cache line. The optimized version visits row-major storage in row-major order. Both produce checksum 137,304,735,744. OpenMP divides independent outer-loop ranges among threads.

## File-I/O workload

The I/O workload generates, writes, reads, and verifies 5,000,000 fixed 32-byte records. This represents 160,000,000 bytes in one direction and 320,000,000 total bytes processed. The baseline performs one record operation at a time. The optimized version reuses a 1 MiB buffer. Both versions calculate the same content checksum and delete temporary files after validation.

These are application-visible buffered I/O measurements. They include filesystem and page-cache effects and must not be interpreted as direct physical-disk bandwidth.

## Mixed workload

The mixed workload processes 1,000,000 deterministic records. It loads data, transforms values, sorts records, performs searches, and produces a compact summary. The baseline allows repeated vector growth, uses temporary intermediate buffers, and performs linear searches. The optimized version reserves known capacity, reuses storage, performs transformations in place where possible, and uses binary search after sorting. Both versions return the same checksum.

![Figure 2. Relationship between observed bottlenecks and the applied changes.](figures/optimization-map.png){width=98%}

# Experimental Method

## Build matrix

The full experiment compared `-O0` and `-O3` for every baseline and optimized workload. CPU and memory were measured with one and six threads. I/O and mixed workloads remained single-threaded because parallelizing them would change the benchmark design. A smaller CPU-only sweep measured `-O1` and `-O2` so the lecture's four compiler levels could be compared without unnecessarily multiplying every workload.

| Build | Main flags | Purpose |
|---|---|---|
| O0 | `-O0 -fopenmp` | Compiler-unoptimized reference |
| O1 | `-O1 -fopenmp` | Basic compiler optimization |
| O2 | `-O2 -fopenmp` | More aggressive general optimization |
| O3 | `-O3 -fopenmp` | Highest tested optimization level |
| Profile | `-O2 -g -pg` | Sequential gprof hotspot collection |
| Cachegrind | `-O1 -g -fno-omit-frame-pointer` | Cache simulation and source attribution |

`-march=native` was not used because it would make compiler and environment comparisons less portable.

## Calibration and controls

Pilot runs first used smaller inputs. Worst-case WSL2 calibration then selected sizes large enough to produce measurable times without making the complete matrix impractical. The final values were frozen in `config/experiment.conf` with seed 41022 and six requested threads.

Every official configuration followed the same sequence:

1. rebuild O0, O1, O2, and O3 from the frozen source;
2. run O0 and O3 smoke tests;
3. perform two unrecorded warm-ups;
4. perform ten recorded repetitions;
5. verify and record the checksum after every repetition;
6. pause briefly between configuration groups;
7. write to a new session-specific CSV file rather than overwriting evidence.

The three official files contain 261 lines each: one header and 260 data rows. Combined analysis validated 780 successful data rows and 78 unique configurations.

## Statistical analysis

For each configuration, the analysis script calculates median, mean, minimum, maximum, sample standard deviation, coefficient of variation (CV), average process CPU utilization, average throughput, and checksum. Median wall time is the main comparison because a host operating system may briefly interrupt a benchmark. Speedup is calculated as:

$$
\text{Speedup} = \frac{T_{reference}}{T_{improved}}
$$

Environment overhead relative to native Windows is:

$$
\text{Overhead (\%)} = \frac{T_{environment} - T_{Windows}}{T_{Windows}} \times 100
$$

A negative value means the compared environment was faster in that configuration. It does not prove that virtualization has negative cost; compiler versions, libraries, and filesystem paths are also changing.

**SCREENSHOT 04 – Native Windows smoke test and official CSV completion evidence**

![Replace with Screenshot 04.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 05 – WSL2 smoke test and official CSV completion evidence**

![Replace with Screenshot 05.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 06 – Docker image/build and official CSV completion evidence**

![Replace with Screenshot 06.](figures/screenshot-placeholder.png){width=78%}

# Profiling Methodology and Findings

## GNU time

GNU `/usr/bin/time -v` measured an O3 CPU baseline run. It reported approximately 4.29 seconds elapsed, 100% CPU usage, 4,352 KiB maximum resident set size, no major page faults, 161 minor page faults, one voluntary context switch, and seven involuntary context switches. This confirms that the prime workload is CPU-bound and has a small memory footprint.

**SCREENSHOT 07 – GNU time output**

![Replace with Screenshot 07.](figures/screenshot-placeholder.png){width=78%}

## gprof

The gprof build disabled OpenMP pragmas because traditional gprof does not reliably attribute work executed by multiple OpenMP threads. The flat profile attributed 100% of the sampled 4.41 seconds to `bench::run_cpu`. CSV writing and command-line handling were not meaningful bottlenecks. This supported optimizing prime testing rather than adding complexity to the reporting code.

**SCREENSHOT 08 – gprof flat profile showing `bench::run_cpu`**

![Replace with Screenshot 08.](figures/screenshot-placeholder.png){width=78%}

## Valgrind Cachegrind

Cachegrind compared baseline and optimized memory traversal at a smaller 512 × 512 profile size because simulation is much slower than normal execution. The baseline produced 1,065,034 L1 data read misses, while the row-major version produced 81,969. This is a reduction of approximately 92.3%. The checksums remained identical. The result directly supports the lecture principle that access order and spatial locality can matter more than extra arithmetic.

**SCREENSHOT 09 – Cachegrind baseline and optimized totals**

![Replace with Screenshot 09.](figures/screenshot-placeholder.png){width=78%}

## Binary inspection

GNU `size` reported 106,248 bytes for the O0 executable and 71,476 bytes for the O3 executable, a reduction of about 32.7% for this build. `objdump` assembly files were also preserved. Binary size alone is not a performance measurement, but it shows that compiler optimization substantially changed the generated program.

# Results

## Overall optimized performance

Table 4 presents the median wall time for the O3 optimized, single-thread configuration. These are useful deployment comparisons, but they include OS, compiler, library, and filesystem differences.

| Workload | Windows median (s) | WSL2 median (s) | Docker median (s) |
|---|---:|---:|---:|
| CPU | 1.810957 | 1.380306 | 1.354257 |
| Memory | 0.094977 | 0.087656 | 0.079905 |
| File I/O | 0.124423 | 1.639487 | 0.130235 |
| Mixed | 0.122636 | 0.613799 | 0.125338 |

![Figure 3. O3 optimized single-thread medians. A logarithmic axis keeps all four workloads visible.](figures/environment-comparison.png){width=92%}

Linux was faster than native Windows for optimized CPU execution, most likely because compiler version and runtime code generation differed. Docker was only 1.89% faster than WSL2 for CPU and 8.84% faster for memory. These small differences do not prove that a container accelerates computation; both share the WSL2 kernel and normal run-to-run variation remains.

The WSL2 I/O and mixed results were much slower. WSL2's optimized I/O median was 1.639487 seconds compared with 0.124423 seconds on Windows, equivalent to 1,217.67% overhead. The WSL2 mixed median was 400.51% above Windows. Both workloads read or write temporary data on `/mnt/g`, which crosses the WSL DrvFs/9P boundary to NTFS. Native Windows accesses G: directly, while Docker used its container overlay on ext4. This is therefore a filesystem-path result as well as an environment result.

## Manual optimization

| Workload | Windows speedup | WSL2 speedup | Docker speedup |
|---|---:|---:|---:|
| CPU algorithm | 2.37× | 3.12× | 2.76× |
| Memory locality | 27.85× | 46.83× | 45.24× |
| Chunked I/O | 5.17× | 3.87× | 2.37× |
| Mixed pipeline | 1.83× | 1.18× | 1.93× |

![Figure 4. Speedup of each O3 optimized implementation over its O3 baseline.](figures/optimization-speedups.png){width=92%}

Memory locality was the strongest optimization in every environment. WSL2 memory fell from 4.104565 seconds to 0.087656 seconds. Docker fell from 3.614888 seconds to 0.079905 seconds, and Windows fell from 2.645455 seconds to 0.094977 seconds. Cachegrind explains the direction of this result: row-major traversal uses each fetched cache line much more effectively.

The CPU optimization was consistently useful because it removed divisor tests before any compiler optimization. Chunked I/O reduced library and system-call overhead, although the exact gain depended heavily on the filesystem path and page cache. The mixed optimization was smaller because sorting and file access remain necessary in both implementations.

## Compiler optimization

The optimized one-thread CPU medians were:

| Environment | O0 (s) | O1 (s) | O2 (s) | O3 (s) | O0→O3 speedup |
|---|---:|---:|---:|---:|---:|
| Windows | 1.983 | 1.877 | 1.812 | 1.811 | 1.10× |
| WSL2 | 2.312 | 1.853 | 1.388 | 1.380 | 1.67× |
| Docker | 2.319 | 1.835 | 1.370 | 1.354 | 1.71× |

O2 and O3 were nearly identical for this CPU algorithm. This means O3 is not automatically much faster than O2. Windows also showed a smaller O0-to-O3 gain, which may be related to the different GCC 16.1 toolchain and its unoptimized code generation. Across other optimized workloads, O0-to-O3 effects were larger, particularly for the row-major memory loop: 14.29× on Windows, 9.23× on WSL2, and 9.62× in Docker.

## Parallel execution

| Environment | CPU 1 thread (s) | CPU 6 threads (s) | CPU speedup | Memory 1 thread (s) | Memory 6 threads (s) | Memory speedup |
|---|---:|---:|---:|---:|---:|---:|
| Windows | 1.810957 | 0.426997 | 4.24× | 0.094977 | 0.060806 | 1.56× |
| WSL2 | 1.380306 | 0.362362 | 3.81× | 0.087656 | 0.073626 | 1.19× |
| Docker | 1.354257 | 0.339891 | 3.98× | 0.079905 | 0.066091 | 1.21× |

![Figure 5. Six-thread speedup for optimized CPU and memory workloads.](figures/parallel-speedups.png){width=92%}

No workload reached ideal 6× scaling. CPU achieved about 3.8×–4.2× because work is independent but thread creation, scheduling, reduction, and unequal prime-test costs remain. The optimized memory loop was already very short and sequentially efficient. Six workers competed for shared memory bandwidth, so additional threads provided only 1.19×–1.56×.

## Repeatability

Most CPU measurements were stable. The O3 optimized single-thread CPU CV was 0.97% on Windows, 1.14% on WSL2, and 0.86% in Docker. O3 optimized memory CV ranged from 3.24% to 7.27%. Windows mixed had 15.29% CV and WSL2 I/O had 10.34% CV. Several WSL2 O0 runs experienced large host interruptions, including isolated CPU and mixed outliers. No outlier was deleted from raw data. Median reporting reduced its influence, and the CV records the instability.

**SCREENSHOT 10 – Combined official summary and generated charts**

![Replace with Screenshot 10.](figures/screenshot-placeholder.png){width=78%}

# Comparative Analysis

## 1. Which environment provided the best overall performance?

There was no single winner for every workload. Docker had the lowest optimized O3 CPU median (1.354257 s) and memory median (0.079905 s). Native Windows had the lowest I/O median (0.124423 s) and mixed median (0.122636 s), although Docker was very close at 0.130235 s and 0.125338 s. WSL2 was competitive for CPU and memory but much slower for I/O and mixed processing because temporary files were on a Windows-mounted path. For this measured setup, Docker or WSL2 is suitable for compute-heavy work, while native Windows or container-local storage is preferable to WSL access through `/mnt/g` for file-heavy work.

## 2. What virtualization overheads were observed?

Using Windows as the reference, WSL2's O3 optimized CPU result was 23.78% faster and Docker was 25.22% faster. These negative overhead values are not evidence that virtualization has zero cost; Linux GCC 13.3 and Windows GCC 16.1 generated different code. WSL2 memory was 7.71% faster than Windows with one thread but 20.55% slower with six. The strongest positive overheads were WSL2 I/O (1,217.67%) and mixed processing (400.51%). Docker added little CPU overhead relative to WSL2 and avoided the slow `/mnt/g` timed path by using container-local overlay storage.

## 3. How much improvement resulted from compiler optimization?

For the optimized CPU algorithm, O3 was 1.10× faster than O0 on Windows, 1.67× on WSL2, and 1.71× in Docker. The memory loop gained much more from compiler optimization, up to 14.29× on Windows. O2 and O3 CPU results were almost equal, demonstrating diminishing returns. Compiler flags should therefore be measured on the actual workload rather than assumed to have a fixed benefit.

## 4. Which hardware resource became the primary bottleneck?

The primary resource depended on the workload. GNU time and gprof showed CPU execution was processor-bound. Cachegrind showed memory baseline performance was dominated by cache misses; after fixing locality, shared memory bandwidth limited parallel scaling. File I/O was controlled by filesystem path, buffering, and page cache. The mixed workload combined CPU sorting with file access, so the slow WSL mounted-drive path became visible.

## 5. How did CPU-intensive and I/O-intensive workloads differ?

CPU timings were stable and stayed close across WSL2 and Docker because both execute on the same processor. They benefited from algorithm improvement, compiler optimization, and OpenMP. I/O timings differed far more across environments because each path passed through different filesystem layers. CPU utilization for optimized O3 CPU was approximately 100% in one-thread runs. WSL2 optimized I/O averaged only about 8% process CPU utilization, showing that it spent much of its wall time waiting rather than computing.

## 6. Were results consistent across repeated runs?

CPU results were highly consistent, with CV close to 1% in the principal optimized configuration. Memory was also reasonably consistent. I/O and mixed workloads showed greater variability because caches, storage queues, and background host activity change over time. The use of ten repetitions, warm-ups, medians, CV, and complete raw CSV files makes this variation visible instead of hiding it.

## 7. What optimization technique provided the greatest benefit?

Improved data locality produced the greatest benefit: 27.85×–46.83× at O3. Cachegrind measured about 92.3% fewer L1 data read misses in the profile case. This improvement was larger than adding threads, changing compiler flags alone, or reducing mixed-pipeline allocations. It confirms that arranging access to match memory layout can be more important than adding complex code.

## 8. What deployment recommendations follow?

First, profile before optimizing and preserve a correctness checksum. Second, improve algorithms and memory locality before adding threads. Third, use `-O2` or `-O3` release builds but benchmark both because O3 may not materially beat O2. Fourth, keep file-heavy WSL workloads inside the Linux filesystem instead of `/mnt/c` or `/mnt/g` where possible. Fifth, use container-local or managed Linux volumes for container I/O rather than slow cross-OS bind paths. Finally, choose an environment per workload and operational requirement; small compute differences may be less important than reproducibility, deployment, security, and maintenance.

# Conclusions and Recommendations

The benchmark suite completed all four required workload categories in three environments and preserved 780 official results. Correctness was maintained across compilers, optimizations, threads, and environments through deterministic inputs and checksums. Profiling led to focused changes rather than speculative complexity.

The main conclusion is that source-level structure matters greatly. Row-major memory traversal delivered the largest speedup and was supported by Cachegrind evidence. The CPU algorithm also benefited consistently from doing less work. Compiler optimization was valuable, but its effect varied by workload and compiler. OpenMP was effective for independent CPU tasks but much less effective after the memory loop reached bandwidth limits.

The environment comparison must be read with its constraints. Docker and WSL2 shared a kernel, Windows used a different GCC version, and WSL2 file tests crossed into NTFS because C: lacked safe free space. For this machine, optimized compute performance was similar between WSL2 and Docker, while filesystem placement dominated I/O. A future experiment should repeat I/O on the WSL ext4 filesystem, add a native Ubuntu boot, and compare SSD and HDD using controlled cache conditions.

# AI Use Declaration

OpenAI Codex was used to help structure the C++ project, draft automation and analysis scripts, troubleshoot the local WSL/Docker setup, generate an initial report draft, and check consistency between evidence and written claims. The generated work was verified by compiling O0/O3 builds, running smoke tests, checking deterministic checksums, preserving raw CSV files, validating ten repetitions per configuration, and comparing report values with generated summaries. The student remains responsible for reviewing, explaining, and modifying the submitted work.

# References

1. CTEC41022, *Software Hardware Optimization Techniques*, lecture notes supplied for this assignment, 2026.
2. GNU Project, “Options That Control Optimization,” *GCC Online Documentation*. <https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html> (accessed 28 June 2026).
3. Valgrind Developers, “Cachegrind: a cache and branch-prediction profiler,” *Valgrind User Manual*. <https://valgrind.org/docs/manual/cg-manual.html> (accessed 28 June 2026).
4. GNU Binutils, “GNU gprof,” *Binutils Documentation*. <https://sourceware.org/binutils/docs/gprof/> (accessed 28 June 2026).
5. Microsoft, “Comparing WSL versions,” *Microsoft Learn*. <https://learn.microsoft.com/windows/wsl/compare-versions> (accessed 28 June 2026).
6. Docker, “Resource constraints,” *Docker Engine Documentation*. <https://docs.docker.com/engine/containers/resource_constraints/> (accessed 28 June 2026).
7. OpenMP Architecture Review Board, “OpenMP API Specifications.” <https://www.openmp.org/specifications/> (accessed 28 June 2026).

# Appendix A – Screenshot Commands

The complete capture order, expected output, and paste location are in `report/SCREENSHOT-GUIDE.md`. The following commands are the short reference.

## Windows PowerShell

```powershell
cd G:\ctec41022-benchmark
Get-Content .\evidence\windows\environment.txt
$env:Path = "G:\msys64\ucrt64\bin;G:\msys64\usr\bin;$env:Path"
mingw32-make smoke
(Get-Content .\results\raw\windows\official-windows-20260628T102608Z.csv).Count
Get-Content .\results\raw\windows\official-windows-20260628T102608Z.csv -Tail 5
```

## WSL2 terminal

```bash
cd "/home/prabhath/works/new assignment"
sed -n '1,90p' evidence/wsl2/environment.txt
make smoke
wc -l results/raw/wsl2/official-wsl2-20260628T100303Z.csv
tail -n 5 results/raw/wsl2/official-wsl2-20260628T100303Z.csv
```

## Docker evidence

```bash
cd "/home/prabhath/works/new assignment"
sed -n '1,110p' evidence/docker/environment.txt
wc -l results/raw/docker/official-docker-20260628T141932Z.csv
tail -n 5 results/raw/docker/official-docker-20260628T141932Z.csv
```

## Profiling evidence

```bash
cd "/home/prabhath/works/new assignment"
sed -n '1,35p' evidence/wsl2/profiling-20260628T094613Z/time-cpu.txt
sed -n '1,22p' evidence/wsl2/profiling-20260628T094613Z/gprof-cpu.txt
rg 'PROGRAM TOTALS' evidence/wsl2/profiling-20260628T094613Z/cachegrind-*.txt
```

# Appendix B – Reproduction Commands

```bash
# Build and verify locally
make REVISION=2139dc4 clean o0 o1 o2 o3 smoke

# Official WSL2 run; temporary files were deliberately placed on G:
ALLOW_LOW_DISK=1 \
BENCH_TEMP_DIR=/mnt/g/ctec41022-wsl-temp \
scripts/linux/run-experiments.sh wsl2 official

# Validate combined official data
python3 scripts/analyze.py --input tmp/official-input \
    --output results/processed/official-combined --official

# Regenerate figures and the Word document
python3 scripts/report_assets.py
PANDOC_BIN=/mnt/g/pandoc/pandoc-3.10/bin/pandoc scripts/build-report.sh
```

# Appendix C – Submitted Evidence Map

| Evidence | Repository location |
|---|---|
| Windows official raw data | `results/raw/windows/official-windows-20260628T102608Z.csv` |
| WSL2 official raw data | `results/raw/wsl2/official-wsl2-20260628T100303Z.csv` |
| Docker official raw data | `results/raw/docker/official-docker-20260628T141932Z.csv` |
| Combined summary | `results/processed/official-combined/summary.csv` |
| Calculated comparisons | `results/processed/official-combined/comparisons.csv` |
| Environment captures | `evidence/windows`, `evidence/wsl2`, `evidence/docker` |
| Profiling evidence | `evidence/wsl2/profiling-20260628T094613Z` |
| Source code | `src` and `include` |
| Experiment scripts | `scripts/linux`, `scripts/windows`, and `scripts/analyze.py` |
