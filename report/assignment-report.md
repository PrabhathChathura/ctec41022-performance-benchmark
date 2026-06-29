---
title: "Performance Comparison of Windows, WSL2 and Docker"
subtitle: "CTEC41022 – Software Hardware Optimization Techniques"
author:
  - "Student name: [ENTER NAME]"
  - "Student ID: [ENTER ID]"
  - "Group: [ENTER GROUP]"
date: "Submission date: [ENTER DATE]"
---

# Abstract

In this project, we tested the same C++17 program in three environments: native Windows 11, Ubuntu on WSL2, and an Ubuntu Docker container. We created four workloads for CPU, memory, file I/O, and mixed processing. Each workload had a basic version and an optimized version. We also compared compiler levels from `-O0` to `-O3` and tested one thread against six OpenMP threads.

We used the same input sizes and seed in every environment. Each test had two warm-up runs and ten recorded runs. The final dataset contains 780 successful results, with 260 from each environment. Checksums were used to make sure that faster versions still produced the correct answer.

The memory optimization gave the biggest improvement. Changing the access order from column-major to row-major was between 27.85 and 46.83 times faster. The CPU optimization was between 2.37 and 3.12 times faster. Six threads gave around 4 times speedup for the CPU workload, but only a small improvement for the optimized memory workload. The results show that good algorithms and memory access patterns can be more important than only adding more threads.

# Introduction

## Background

Program speed does not depend only on the processor. The operating system, compiler, memory access, storage, virtualization, and number of threads can also change the result. For example, a CPU-heavy program may work well in WSL2, while a file-heavy program may become slow when it uses a Windows-mounted folder.

This assignment asked us to test at least three environments and four types of workloads. It also asked for profiling, optimization, repeated tests, and comparisons. We used one physical computer so that the processor stayed the same while the software environment changed.

## Aim and objectives

The aim was to build a simple benchmark suite and compare its performance. The objectives were to:

- characterize the physical computer and the three software environments;
- implement CPU, memory, file I/O, and mixed workloads in C++17;
- compare baseline and optimized implementations without changing their outputs;
- compare GCC optimization levels, especially `-O0` and `-O3`;
- compare one-thread and six-thread OpenMP execution where appropriate;
- collect ten official repetitions per configuration;
- use GNU time, gprof, and Valgrind Cachegrind to identify bottlenecks;
- calculate speedup, CPU use, throughput, and result variation;
- support the conclusions using real measurements.

## Scope

We used one Intel Core i5-8500 computer for all tests. This was useful because the processor, RAM, and physical storage stayed the same. Therefore, the main changes came from the three selected environments: native Windows, Ubuntu on WSL2, and Docker. Using different computers would also change the hardware and make it harder to explain which environment caused the result.

The assignment recommends different hardware and SSD versus HDD tests where possible, but they are not required for our selected comparison. Docker and WSL2 also share the same Linux kernel, so the Docker result mainly shows the extra container layer.

# Experimental Setup

## Physical hardware

The computer has an Intel Core i5-8500 processor with six physical cores and six logical processors. Its base speed is 3.00 GHz. It has a shared 9 MiB L3 cache and about 7.92 GiB of installed RAM.

The computer has a 120 GB SSD and a 1 TB HDD. The C: drive was almost full, so the project and large temporary files were kept on G:. This allowed the tests to finish safely. However, it also made WSL file access slower because WSL had to access the Windows drive.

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

Windows used MSYS2 with GCC. WSL2 used Ubuntu 24.04. Docker Desktop had a damaged data disk, so a separate Docker Engine was started inside the working WSL2 installation. Its data was stored in a new ext4 image on G:. The benchmark still ran inside a real Ubuntu container with a limit of six CPUs and 3 GiB of memory.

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

We used one command-line program with four C++ source files for the workloads. The main program reads the options, starts the selected workload, measures it, checks the result, and writes one row to a CSV file.

The main options are workload, basic or optimized version, thread count, input size, seed, and output file. Each CSV row stores the time, CPU use, throughput, checksum, and status.

Approximate process CPU utilization is calculated as:

$$
\text{CPU utilization (\%)} = \frac{T_{CPU}}{T_{wall}} \times 100
$$

CPU use can be above 100% when several threads run at the same time.

## CPU-intensive workload

The CPU workload counts prime numbers up to 5,000,000. The basic version checks every possible divisor up to the square root. The optimized version handles 2 and 3 first, then checks values in the form $6k \pm 1$. This removes many unnecessary checks. OpenMP splits the numbers between threads.

The main optimized prime check from `src/cpu.cpp` is shown below:

```cpp
if (value % 2 == 0 || value % 3 == 0) {
    return false;
}
for (std::uint64_t divisor = 5;
     divisor <= value / divisor;
     divisor += 6) {
    if (value % divisor == 0 || value % (divisor + 2) == 0) {
        return false;
    }
}
```

## Memory-intensive workload

The memory workload uses an 8192 × 8192 matrix stored in one array. The basic version reads it column by column even though it is stored row by row. The optimized version reads it row by row. This makes better use of CPU cache. Both versions produce the same checksum.

This is the important row-major loop from `src/memory.cpp`:

```cpp
for (long long row = 0; row < dimension; ++row) {
    const std::size_t offset = static_cast<std::size_t>(row) * dimension;
    for (std::size_t column = 0; column < dimension; ++column) {
        sum += matrix[offset + column];
    }
}
```

## File-I/O workload

The I/O workload writes and reads 5,000,000 fixed-size records. The basic version processes one record at a time. The optimized version uses a reusable 1 MiB buffer. Both versions verify the file and delete the temporary data after the test. These results include operating-system caching, so they are not direct physical-disk speed tests.

The optimized code in `src/io.cpp` fills one buffer and writes many records together:

```cpp
constexpr std::size_t chunk_bytes = 1U << 20U;
constexpr std::size_t records_per_chunk = chunk_bytes / sizeof(Record);
std::vector<Record> buffer(records_per_chunk);

output.write(
    reinterpret_cast<const char*>(buffer.data()),
    static_cast<std::streamsize>(count * sizeof(Record)));
```

## Mixed workload

The mixed workload loads 1,000,000 records, changes values, sorts them, searches them, and creates a summary. The basic version grows vectors when needed, creates temporary buffers, and uses linear search. The optimized version reserves memory early, reuses buffers, and uses binary search after sorting. Both versions return the same checksum.

The following parts of `src/mixed.cpp` avoid extra growth and use binary search:

```cpp
records.reserve(static_cast<std::size_t>(config.size));

for (MixedRecord& record : records) {
    record.value ^= mix(record.key + config.seed);
}

const auto match = std::lower_bound(
    records.begin(), records.end(), wanted_key,
    [](const MixedRecord& record, std::uint64_t key) {
        return record.key < key;
    });
```

# Experimental Method

## Build matrix

We compared `-O0` and `-O3` for all workloads. CPU and memory were tested with one and six threads. I/O and mixed tests used one thread. We also tested the CPU workload with `-O1` and `-O2` so that all four compiler levels from the lectures were included.

| Build | Main flags | Purpose |
|---|---|---|
| O0 | `-O0 -fopenmp` | Compiler-unoptimized reference |
| O1 | `-O1 -fopenmp` | Basic compiler optimization |
| O2 | `-O2 -fopenmp` | More aggressive general optimization |
| O3 | `-O3 -fopenmp` | Highest tested optimization level |
| Profile | `-O2 -g -pg` | Sequential gprof hotspot collection |
| Cachegrind | `-O1 -g -fno-omit-frame-pointer` | Cache simulation and source attribution |

We did not use `-march=native` because we wanted the same build settings in all environments.

## Calibration and controls

We first used small pilot tests. We then increased the sizes until the results were easy to measure but did not take too long. The final sizes and seed 41022 were saved in `config/experiment.conf` and were not changed between environments.

Every official configuration followed the same sequence:

1. build O0, O1, O2, and O3;
2. run the smoke tests;
3. run two warm-ups;
4. record ten test runs;
5. check the checksum after each run;
6. save the results in a new CSV file.

The three official files contain 261 lines each: one header and 260 data rows. Combined analysis validated 780 successful data rows and 78 unique configurations.

## Statistical analysis

The analysis script calculates the median, mean, minimum, maximum, standard deviation, coefficient of variation (CV), CPU use, and throughput. We mainly used the median because one slow background event can affect the mean. Speedup was calculated as:

$$
\text{Speedup} = \frac{T_{reference}}{T_{improved}}
$$

Environment overhead relative to native Windows is:

$$
\text{Overhead (\%)} = \frac{T_{environment} - T_{Windows}}{T_{Windows}} \times 100
$$

A negative overhead means that the compared environment was faster in that test. This can happen because the Windows and Linux compilers were different, so it does not mean virtualization always improves performance.

**SCREENSHOT 04 – Native Windows smoke test and official CSV completion evidence**

![Replace with Screenshot 04.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 05 – WSL2 smoke test and official CSV completion evidence**

![Replace with Screenshot 05.](figures/screenshot-placeholder.png){width=78%}

**SCREENSHOT 06 – Docker image/build and official CSV completion evidence**

![Replace with Screenshot 06.](figures/screenshot-placeholder.png){width=78%}

# Profiling Methodology and Findings

## GNU time

We used GNU `/usr/bin/time -v` on an O3 CPU test. It took about 4.29 seconds, used 100% CPU, and used a maximum of 4,352 KiB of memory. This showed that the prime-number test mainly depends on CPU speed and does not need much memory.

**SCREENSHOT 07 – GNU time output**

![Replace with Screenshot 07.](figures/screenshot-placeholder.png){width=78%}

## gprof

We used gprof on the single-threaded profiling build. It showed that `bench::run_cpu` used 100% of the sampled 4.41 seconds. CSV writing and command-line code were not important in this test. Therefore, we focused on reducing the number of prime divisor checks.

**SCREENSHOT 08 – gprof flat profile showing `bench::run_cpu`**

![Replace with Screenshot 08.](figures/screenshot-placeholder.png){width=78%}

## Valgrind Cachegrind

Cachegrind is much slower than normal execution, so we used a smaller 512 × 512 matrix for profiling. The basic version had 1,065,034 L1 data read misses. The row-major version had only 81,969. This was about 92.3% fewer misses, while both versions produced the same answer. This clearly showed that the memory access order was the problem.

**SCREENSHOT 09 – Cachegrind baseline and optimized totals**

![Replace with Screenshot 09.](figures/screenshot-placeholder.png){width=78%}

## Binary inspection

GNU `size` reported 106,248 bytes for the O0 program and 71,476 bytes for the O3 program. The O3 binary was about 32.7% smaller. Binary size does not directly show speed, but it confirms that the compiler changed the generated code.

# Results and Observations

## Overall optimized performance

The following table shows the median time for the optimized O3 programs using one thread.

| Workload | Windows median (s) | WSL2 median (s) | Docker median (s) |
|---|---:|---:|---:|
| CPU | 1.810957 | 1.380306 | 1.354257 |
| Memory | 0.094977 | 0.087656 | 0.079905 |
| File I/O | 0.124423 | 1.639487 | 0.130235 |
| Mixed | 0.122636 | 0.613799 | 0.125338 |

![Figure 1. O3 optimized single-thread medians. A logarithmic axis keeps all four workloads visible.](figures/environment-comparison.png){width=92%}

Linux was faster than Windows in the optimized CPU test. One reason may be that Windows used GCC 16.1 while Linux used GCC 13.3. Docker and WSL2 were close for CPU and memory because they use the same processor and WSL2 kernel.

WSL2 was much slower for I/O and mixed processing. Its I/O median was 1.639487 seconds, while Windows took 0.124423 seconds. The main reason is that the WSL2 test files were placed on `/mnt/g`, which is a Windows-mounted drive. Windows accessed G: directly, and Docker used its own Linux container filesystem.

# Optimization Activities

## Code optimization

| Workload | Windows speedup | WSL2 speedup | Docker speedup |
|---|---:|---:|---:|
| CPU algorithm | 2.37× | 3.12× | 2.76× |
| Memory locality | 27.85× | 46.83× | 45.24× |
| Chunked I/O | 5.17× | 3.87× | 2.37× |
| Mixed pipeline | 1.83× | 1.18× | 1.93× |

![Figure 2. Speedup of each O3 optimized implementation over its O3 baseline.](figures/optimization-speedups.png){width=92%}

Memory locality was the best optimization in all three environments. In WSL2, memory time fell from 4.104565 seconds to 0.087656 seconds. Docker fell from 3.614888 to 0.079905 seconds, and Windows fell from 2.645455 to 0.094977 seconds. This matches the Cachegrind result because row-major access makes better use of each cache line.

The CPU optimization also worked well because it removed unnecessary divisor checks. The I/O buffer reduced the number of small read and write operations. The mixed optimization gave a smaller improvement because both versions still had to load, sort, search, and save data.

## Compiler optimization

The optimized one-thread CPU medians were:

| Environment | O0 (s) | O1 (s) | O2 (s) | O3 (s) | O0→O3 speedup |
|---|---:|---:|---:|---:|---:|
| Windows | 1.983 | 1.877 | 1.812 | 1.811 | 1.10× |
| WSL2 | 2.312 | 1.853 | 1.388 | 1.380 | 1.67× |
| Docker | 2.319 | 1.835 | 1.370 | 1.354 | 1.71× |

O2 and O3 were almost the same for the CPU workload. Therefore, O3 is not always much faster than O2. Windows had a smaller O0-to-O3 improvement, possibly because it used a different GCC version. The optimized memory loop gained much more from the compiler: 14.29× on Windows, 9.23× on WSL2, and 9.62× in Docker.

## Parallel execution

| Environment | CPU 1 thread (s) | CPU 6 threads (s) | CPU speedup | Memory 1 thread (s) | Memory 6 threads (s) | Memory speedup |
|---|---:|---:|---:|---:|---:|---:|
| Windows | 1.810957 | 0.426997 | 4.24× | 0.094977 | 0.060806 | 1.56× |
| WSL2 | 1.380306 | 0.362362 | 3.81× | 0.087656 | 0.073626 | 1.19× |
| Docker | 1.354257 | 0.339891 | 3.98× | 0.079905 | 0.066091 | 1.21× |

![Figure 3. Six-thread speedup for optimized CPU and memory workloads.](figures/parallel-speedups.png){width=92%}

Six threads did not give a full 6× speedup. The CPU workload reached about 3.8× to 4.2× because creating and managing threads also takes time. The optimized memory loop gained only 1.19× to 1.56× because all threads shared the same memory bandwidth.

## Repeatability

Most CPU results were stable. The CPU CV was close to 1% in every environment. Memory CV was between 3.24% and 7.27%. I/O and mixed tests changed more because of caching and background activity. We kept every official result, including slow outliers, and used the median to reduce their effect.

**SCREENSHOT 10 – Combined official summary and generated charts**

![Replace with Screenshot 10.](figures/screenshot-placeholder.png){width=78%}

# Comparative Analysis

## 1. Which environment provided the best overall performance?

There was no winner for every workload. Docker was fastest for optimized CPU (1.354257 s) and memory (0.079905 s). Windows was fastest for I/O (0.124423 s) and mixed work (0.122636 s). WSL2 was good for CPU and memory but slow for file work on `/mnt/g`. For this computer, Docker or WSL2 is suitable for CPU work, but Windows or Docker-local storage is better for file-heavy work.

## 2. What virtualization overheads were observed?

Compared with Windows, WSL2 CPU was 23.78% faster and Docker CPU was 25.22% faster in the selected O3 test. This does not mean virtualization has no cost because Windows and Linux used different GCC versions. The biggest overhead was WSL2 I/O at 1,217.67%. Docker had very little extra CPU overhead compared with WSL2.

## 3. How much improvement resulted from compiler optimization?

For the optimized CPU algorithm, O3 was 1.10× faster than O0 on Windows, 1.67× on WSL2, and 1.71× in Docker. The memory loop gained up to 14.29×. O2 and O3 CPU results were almost equal, so higher optimization does not always give a large extra improvement.

## 4. Which hardware resource became the primary bottleneck?

The bottleneck changed with the workload. GNU time and gprof showed that the CPU test was processor-bound. Cachegrind showed that the basic memory test had too many cache misses. After fixing the access order, memory bandwidth limited the six-thread result. The I/O workload mainly depended on the filesystem and buffering.

## 5. How did CPU-intensive and I/O-intensive workloads differ?

CPU timings were stable and were close in WSL2 and Docker because both used the same processor. CPU work improved with better code, compiler optimization, and OpenMP. I/O changed much more between environments because each one used a different filesystem path. WSL2 I/O used only about 8% CPU, which means it spent most of its time waiting for file operations.

## 6. Were results consistent across repeated runs?

Yes, especially for CPU tests. Their CV was close to 1%. Memory was also reasonably stable. I/O and mixed results changed more because of cache and background activity. Ten runs and the median made the final comparison more reliable.

## 7. What optimization technique provided the greatest benefit?

Improved memory locality gave the greatest benefit: 27.85× to 46.83×. Cachegrind measured about 92.3% fewer L1 data read misses. This was a larger gain than compiler settings or extra threads.

## 8. What deployment recommendations follow?

Profile the program before changing it. Improve the algorithm and memory access before adding threads. Use `-O2` or `-O3` for release builds, but measure both. Keep file-heavy WSL programs inside the Linux filesystem instead of `/mnt/c` or `/mnt/g`. For Docker, use container-local storage or Linux volumes. Finally, select the environment based on the main workload instead of assuming that one environment is always fastest.

# Conclusions and Recommendations

We completed all four workloads in Windows, WSL2, and Docker. The final dataset has 780 official results. Checksums confirmed that the different versions produced the same answers.

The best optimization was changing memory access from column-major to row-major. The CPU algorithm also improved because it performed fewer checks. Compiler optimization helped, but the amount changed by workload. OpenMP worked well for CPU work but gave only a small gain after the memory loop became limited by memory bandwidth.

This experiment also had limits. Docker and WSL2 shared the same kernel, Windows used a different GCC version, and WSL2 file tests used a Windows-mounted drive. A future test could use native Ubuntu, keep WSL files inside ext4, and compare the SSD and HDD separately.

# AI Use Declaration

OpenAI Codex was used to help organize the project, draft some code and scripts, solve setup problems, and prepare the first report draft. We checked the work by compiling the program, running smoke tests, comparing checksums, keeping all raw CSV results, and checking the report values against the generated summaries. The final work was reviewed and remains our responsibility.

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
cd "/home/prabhath/works/ctec41022-performance-benchmark"
sed -n '1,90p' evidence/wsl2/environment.txt
make smoke
wc -l results/raw/wsl2/official-wsl2-20260628T100303Z.csv
tail -n 5 results/raw/wsl2/official-wsl2-20260628T100303Z.csv
```

## Docker evidence

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
sed -n '1,110p' evidence/docker/environment.txt
wc -l results/raw/docker/official-docker-20260628T141932Z.csv
tail -n 5 results/raw/docker/official-docker-20260628T141932Z.csv
```

## Profiling evidence

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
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
python3 scripts/analyze.py --input results/raw \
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
