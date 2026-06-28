# C++ Performance Benchmark Suite Implementation Plan

**Date:** 2026-06-28  
**Design:** `docs/superpowers/specs/2026-06-28-performance-benchmark-suite-design.md`  
**Current state:** Blocked at environment readiness because Windows `C:` has less than 1 GiB free, the C++ toolchain is absent, and Docker CLI crashes.

## Working Rules

- Keep the existing e-commerce repositories untouched.
- Complete and verify one small step before beginning the next.
- Commit after every working milestone.
- Preserve deterministic checksums before measuring speed.
- Never fabricate measurements, profiler evidence, or screenshots.
- Do not run official experiments until disk, Docker, and toolchain checks pass.

## Task 0: Restore a Safe Development Environment

User-owned Windows actions:

1. Free at least 20 GiB on `C:` without deleting either WSL `ext4.vhdx` file.
2. Reboot Windows after cleanup.
3. Keep healthy `Ubuntu` as the default WSL distribution.
4. Start Docker Desktop and allow it to repair only its own integration components if prompted.

Verification from PowerShell:

```powershell
Get-PSDrive C
wsl --list --verbose
wsl -d Ubuntu -- df -h / /mnt/c
docker version
```

Pass conditions:

- `C:` has at least 20 GiB free;
- `Ubuntu` starts successfully;
- Docker reports client and server versions;
- damaged `Ubuntu-24.04` has not been unregistered.

## Task 1: Install and Record Toolchains

- WSL2: install GCC/G++, Make, GNU time, Valgrind, htop, sysstat, Python, and Matplotlib.
- Windows: install MSYS2 MinGW-w64 GCC, Make, and binutils.
- Docker: install Linux compiler and profiling tools through the project Dockerfile.
- Record exact versions and environment information under `evidence/<environment>/environment.txt`.

Verification:

```bash
g++ --version
make --version
/usr/bin/time --version
valgrind --version
python3 -c "import matplotlib"
```

Commit: `docs: record benchmark environment setup`

## Task 2: Create Minimal Repository Scaffolding

Create:

- `.gitignore` for binaries, temporary data, charts, and local experiments;
- `README.md` with setup and safe experiment workflow;
- `Makefile` with `o0`, `o3`, `profile`, `valgrind`, `smoke`, and `clean` targets;
- directories defined by the approved design;
- short evidence/result instructions without fake data.

Track the existing assignment brief without renaming it.

Verification:

```bash
make help
git status --short
```

Commit: `chore: scaffold performance benchmark project`

## Task 3: Implement CLI, Result Model, and CSV Output

Create:

- `include/benchmark.hpp` for plain configuration and result structures;
- `include/workloads.hpp` for workload function declarations;
- `src/main.cpp` for argument parsing, validation, dispatch, timing, status, and append-only CSV output.

Use direct parsing with clear errors; add no CLI dependency. Require workload, implementation, thread count, size, seed, repetition, environment, run ID, result path, and temporary directory.

Verification:

- missing or invalid arguments return non-zero;
- a valid smoke invocation creates one correctly headed CSV row;
- an incompatible existing CSV header is rejected.

Commit: `feat: add benchmark CLI and result recording`

## Task 4: Implement CPU Workload

Create `src/cpu.cpp` with baseline divisor checks through the integer square root, optimized `6k ± 1` checks, deterministic prime count/checksum, and sequential execution first. Add known-count and baseline-versus-optimized smoke cases.

Verification:

```bash
make smoke
./build/o0/benchmark --workload cpu --implementation baseline --threads 1 --size 10000 --seed 42 --repetition 1 --environment smoke --run-id cpu-smoke --output /tmp/cpu.csv --temp-dir /tmp
```

Commit: `feat: add deterministic CPU benchmark`

## Task 5: Implement Memory Workload

Create `src/memory.cpp` with deterministic flattened-matrix initialization, column-major baseline traversal, row-major optimized traversal, and an exact integer checksum. Add small known-matrix and traversal-equality smoke cases.

Verification: `make smoke`

Commit: `feat: add cache locality memory benchmark`

## Task 6: Implement File I/O Workload

Create `src/io.cpp` with deterministic fixed-size records, one-record baseline I/O, reusable 1 MiB optimized chunks, independent read/write timing, throughput, content verification, collision-safe temporary names, and best-effort cleanup. Add a small round-trip smoke case and invalid-path case.

Verification: run `make smoke` and confirm no temporary files remain.

Commit: `feat: add verified file IO benchmark`

## Task 7: Implement Mixed Pipeline

Create `src/mixed.cpp` to load records, transform fields, sort by key, perform deterministic searches, write a compact summary, and calculate a checksum.

- Baseline uses ordinary vector growth and temporary buffers.
- Optimized mode reserves known capacity and reuses buffers.
- Both remain single-threaded and produce identical output.

Add sorted-order, search-result, and checksum smoke cases.

Verification: `make smoke`

Commit: `feat: add mixed data pipeline benchmark`

## Task 8: Add OpenMP Without Shared Mutable State

Add OpenMP reductions to independent CPU candidates and memory ranges. Keep I/O and mixed workloads single-threaded. Use the requested thread count explicitly and report the effective count.

Verification:

- one-thread and six-thread checksums match;
- O0 and O3 checksums match;
- all smoke tests pass under both builds.

```bash
make o0 o3 smoke
```

Commit: `feat: add OpenMP benchmark modes`

## Task 9: Add Environment Build and Run Scripts

Create Linux environment/experiment scripts under `scripts/linux/`, Windows PowerShell equivalents under `scripts/windows/`, and the project `Dockerfile`.

Scripts check free space, source revision, expected checksum, tool versions, output collisions, two warm-ups, ten repetitions, and cooldowns. Each official session creates a unique raw CSV file.

Verification: run a tiny non-official session in each environment and compare checksums and CSV schemas.

Commit: `feat: automate cross-environment benchmark runs`

## Task 10: Add Profiling Workflows

Add documented commands and thin scripts for GNU `time -v`, `gprof`, Valgrind Cachegrind, `objdump`, GNU `size`, and Windows Resource Monitor evidence. Add a focused CPU-only O0/O1/O2/O3 sweep. Keep profiler outputs outside normal timing CSV files.

Verification:

- each tool produces readable output for a small run;
- normal result CSV files contain no instrumented timings.

Commit: `feat: add profiling workflows`

## Task 11: Add Analysis and Chart Generation

Create `scripts/analyze.py` to validate raw schemas, filter `status=ok`, group configurations, and calculate median, mean, min, max, sample standard deviation, coefficient of variation, throughput, speedups, and overhead percentages.

Generate processed CSV tables and labelled PNG charts under `results/processed/`. Reject official groups with fewer than ten successful repetitions.

Verification: use checked-in synthetic fixtures clearly labelled as test data, then verify formulas and failure handling.

Commit: `feat: add benchmark result analysis`

## Task 12: Add Report and Evidence Templates

Create `report/assignment-report.md` with the required eleven sections, explicit analysis-question headings, figure/table destinations, limitations, references, appendix commands, and approved AI declaration. Add evidence naming instructions. Do not add conclusions before official results exist.

Verification:

- every rubric category maps to a report section;
- all eight analysis questions have a destination;
- no `TODO`, `TBD`, fake numbers, or unsupported claims exist.

Commit: `docs: add report and evidence templates`

## Task 13: Pilot Calibration

On the slowest normal configuration, select frozen workload sizes targeting approximately 5–15 seconds. Record sizes and seeds in a versioned experiment configuration. Keep pilot results separate from official results.

Verification:

- all environments accept identical frozen inputs;
- all configurations produce matching checksums;
- fastest configurations remain measurable;
- I/O sizes fit safely within available storage.

Commit: `test: freeze benchmark experiment sizes`

## Task 14: Official Collection and Report Completion

Run controlled Windows, WSL2, and Docker sessions. Preserve raw CSV files, profiler outputs, environment captures, screenshots, processed tables, and charts. Complete the report using only collected evidence and clearly marked inferences.

Final verification:

```bash
make clean o0 o3 smoke
python3 scripts/analyze.py --input results/raw --output results/processed
git status --short
```

Confirm ten successful repetitions per official configuration and directly answer all eight analysis questions.

Commit: `docs: complete performance benchmark report`
