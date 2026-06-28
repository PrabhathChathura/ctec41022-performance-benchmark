# Alignment with CTEC41022 Lecture Notes

The benchmark design uses the course concepts directly while keeping the experiment portable and understandable.

| Lecture concept | Project evidence |
| --- | --- |
| Compiler-generated optimization | GCC O0/O1/O2/O3 CPU sweep and O0/O3 full comparison |
| Hand-made optimization | Prime divisor reduction, cache-friendly traversal, buffer reuse, and binary search |
| Output must not change | Deterministic checksums are compared across implementations, builds, threads, and environments |
| Profile before optimizing | GNU time, sequential gprof, Cachegrind, and optional perf workflows |
| Cache hierarchy and locality | Column-major versus row-major flattened-matrix traversal |
| Concurrency | OpenMP reductions on independent CPU and memory ranges |
| CPU utilization | Process CPU time divided by wall time; values may exceed 100% when multiple cores run |
| Assembly inspection | O0/O3 `objdump` output and GNU `size` comparison |
| SIMD/vectorization | O3 compiler auto-vectorization is discussed and inspected in assembly |
| Optimization trade-offs | Report compares speed with readability, portability, and measurement limits |

Manual SIMD intrinsics, inline x86 assembly, and PowerPC assembly are intentionally excluded from the main benchmark. They are course topics, but they are not required by this assignment and would weaken the same-source cross-environment comparison. This is a deliberate scope decision, not an omission hidden from the report.

Lecture reference used by the report:

> Kumara, W. G. C. W. *CTEC41022: Software Hardware Optimization Techniques*. Faculty of Computing and Technology, University of Kelaniya, course lecture slides, 2026.
