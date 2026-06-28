# Final Report, Docker Evidence, and Screenshot Design

**Status:** Approved conversational design, pending written-spec review  
**Date:** 2026-06-28  
**Project:** CTEC41022 cross-environment performance benchmark

## 1. Outcome

Complete the assignment with three measured environments—native Windows, Ubuntu on WSL2, and an Ubuntu Docker container—and produce a submission-ready Microsoft Word report. The report will use real measurements, simple explanations linked to the lecture material, and clearly numbered spaces where the student can insert screenshots after running the supplied commands.

## 2. Simplicity Boundary

The existing C++ program, Makefile, measurement scripts, CSV analysis, and charts remain the implementation. No web interface, benchmark framework, database, or extra application will be added. Docker support will remain one Dockerfile and one shell runner. Screenshot collection will be a written checklist rather than a new automation system.

## 3. Docker Environment

Docker is the third required execution environment. It will:

- use the existing Ubuntu 24.04 image definition;
- build the same frozen source revision and O0/O1/O2/O3 variants;
- run with six CPUs and a 3 GiB memory limit;
- use the container writable filesystem for timed temporary files;
- bind-mount only result and evidence directories needed to preserve outputs;
- perform two warm-ups and ten measured repetitions per official configuration;
- record environment details, raw CSV rows, checksums, and run status;
- use the same seed, sizes, thread counts, and build flags as Windows and WSL2.

If Docker Desktop cannot run because the host disk is exhausted or its engine is unavailable, the runner and exact recovery command will remain complete, but the report will label Docker measurements as unavailable rather than inventing data. The preferred outcome is a genuine completed Docker run.

## 4. Word Report

The final artifact will be `report/CTEC41022-Performance-Benchmark-Report.docx`. A Markdown source will also be retained so wording and tables can be reviewed easily.

The report will follow the assignment structure:

1. cover page and declaration;
2. introduction and objectives;
3. experimental setup;
4. hardware and software configuration;
5. benchmark design;
6. profiling methodology;
7. results and observations;
8. optimization activities;
9. comparative analysis answering all eight required questions;
10. conclusions and recommendations;
11. references;
12. appendices containing commands, selected code explanations, and screenshot guidance.

Actual summary tables and generated charts will be inserted. Explanations will use straightforward student-level language while remaining technically accurate. Claims will be tied to measurements, profiling output, or a stated limitation. The report will not claim access to unavailable hardware, native Ubuntu, SSD/HDD experiments, or profiling data that was not collected.

The cover page will use visible fields for student name, ID, group, lecturer, and submission date because those values are not present in the repository.

## 5. Screenshot Placeholders

Every screenshot location will use a stable label such as `SCREENSHOT 01`, a short caption, the command to run, and a visible insertion box. The matching `report/SCREENSHOT-GUIDE.md` will explain which terminal or Windows window to open, what output must be visible, and where the image belongs.

The minimum screenshot set will cover:

- Windows system information and Task Manager or Resource Monitor;
- native Windows build, smoke test, and official-run completion;
- WSL2 CPU, memory, storage, and compiler information;
- WSL2 build, smoke test, and official-run completion;
- Docker version, image build, container limits, and official-run completion;
- GNU time output;
- gprof hotspot output;
- Cachegrind cache-miss comparison;
- final processed result tables or charts.

The student will not need to screenshot hundreds of repeated rows. One clear start/completion view plus the preserved CSV and summary tables provides stronger evidence and keeps the report readable.

## 6. Data Flow

The completed Windows result is copied from the NTFS experiment clone into the main repository. WSL2 and Docker raw files are preserved in their environment directories. The analysis script validates at least ten successful rows per configuration, verifies one checksum per comparison group, calculates medians and variability, and generates combined tables and charts. Those processed artifacts feed the report.

```text
Frozen C++ source and experiment configuration
                    |
       +------------+------------+
       |            |            |
 Native Windows    WSL2       Docker Desktop
 MSYS2/GCC       Linux GCC    Ubuntu container
       |            |            |
  260 CSV rows  260 CSV rows 260 CSV rows
       |            |            |
       +------------+------------+
                    |
        checksum and row validation
                    |
          combined statistical analysis
                    |
          tables, charts, and report
```

Docker is therefore a measured third branch, not merely a packaging step. Its raw output belongs in `results/raw/docker/`, its environment capture belongs in `evidence/docker/`, and its rows participate in the same combined comparisons as Windows and WSL2.

## 7. Verification

Completion requires:

- C++ smoke tests passing at O0 and O3;
- 260 valid official rows for each successfully measured environment;
- matching checksums across implementation, compiler, thread, and environment comparisons;
- successful official-mode statistical validation;
- charts generated from official data;
- the Word document opening successfully and containing all required sections;
- every screenshot marker in the Word report having a matching guide entry;
- no unfinished `TODO` or `TBD` text, except clearly intentional student identity fields and numbered screenshot insertion boxes;
- a concise, honest AI-use declaration as required by the assignment brief.

## 8. Handoff

After finalization, the student receives a short ordered checklist: run each screenshot command, paste the image at its numbered marker, fill the cover-page identity fields, review the explanations, export the Word file to PDF if required, and submit the report with source code and scripts.
