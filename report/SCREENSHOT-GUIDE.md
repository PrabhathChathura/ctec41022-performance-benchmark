# Screenshot Guide

Use the screenshots below in numerical order. Maximize the relevant window, use a readable font, and crop out unrelated applications or private information. Do not rerun the complete official experiment just for a screenshot; the preserved CSV files are the execution evidence.

## 01 – Windows hardware

1. Press `Ctrl+Shift+Esc`.
2. Open **Performance → CPU**.
3. Keep the processor name, cores, logical processors, utilization, and graph visible.
4. Capture the window and replace **SCREENSHOT 01** in the report.

Suggested caption: *Windows Task Manager showing the Intel Core i5-8500 and six cores/logical processors.*

## 02 – WSL2 environment

Run:

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
printf '%s\n' '--- CPU ---'
lscpu | sed -n '1,25p'
printf '%s\n' '--- MEMORY ---'
free -h
printf '%s\n' '--- COMPILER ---'
g++ --version | sed -n '1p'
```

Capture the complete output and replace **SCREENSHOT 02**.

## 03 – Docker environment

The Docker run is already preserved. This command shows its captured limits and toolchain without rerunning it:

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
sed -n '1,18p' evidence/docker/environment.txt
printf '%s\n' '--- MEMORY AND TOOLCHAIN ---'
sed -n '/\[memory\]/,/\[storage\]/p' evidence/docker/environment.txt
sed -n '/\[toolchain\]/,$p' evidence/docker/environment.txt
```

If the isolated engine is still running, add this before the screenshot:

```bash
DOCKER_HOST=unix:///run/ctec-docker.sock \
  /mnt/g/docker-standalone/docker/docker version --format \
  'Client {{.Client.Version}} / Server {{.Server.Version}}'
```

Replace **SCREENSHOT 03**.

## 04 – Native Windows results

Open Windows PowerShell and run:

```powershell
cd G:\ctec41022-benchmark
$env:Path = "G:\msys64\ucrt64\bin;G:\msys64\usr\bin;$env:Path"
Write-Host "Official CSV lines: $((Get-Content .\results\raw\windows\official-windows-20260628T102608Z.csv).Count)"
Get-Content .\results\raw\windows\official-windows-20260628T102608Z.csv -First 2
Get-Content .\results\raw\windows\official-windows-20260628T102608Z.csv -Tail 3
```

The image should show 261 CSV lines, environment `windows`, and final `ok` rows. Replace **SCREENSHOT 04**.

## 05 – WSL2 results

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
printf 'Official CSV lines: '
wc -l < results/raw/wsl2/official-wsl2-20260628T100303Z.csv
sed -n '1,2p' results/raw/wsl2/official-wsl2-20260628T100303Z.csv
tail -n 3 results/raw/wsl2/official-wsl2-20260628T100303Z.csv
```

The image should show 261 lines, environment `wsl2`, and final successful rows. Replace **SCREENSHOT 05**.

## 06 – Docker execution

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
printf 'Official Docker CSV lines: '
wc -l < results/raw/docker/official-docker-20260628T141932Z.csv
printf '%s\n' '--- FIRST RESULT ---'
sed -n '2p' results/raw/docker/official-docker-20260628T141932Z.csv
printf '%s\n' '--- FINAL RESULTS ---'
tail -n 3 results/raw/docker/official-docker-20260628T141932Z.csv
```

The image should show 261 lines, environment `docker`, revision `2139dc4`, and `ok` status. Replace **SCREENSHOT 06**.

## 07 – GNU time profiling

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
sed -n '1,32p' evidence/wsl2/profiling-20260628T094613Z/time-cpu.txt
```

Keep elapsed time, CPU percentage, and maximum resident set size visible. Replace **SCREENSHOT 07**.

## 08 – gprof hotspot

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
sed -n '1,22p' evidence/wsl2/profiling-20260628T094613Z/gprof-cpu.txt
```

Keep the flat-profile headings and the `bench::run_cpu` 100% row visible. Replace **SCREENSHOT 08**.

## 09 – Cachegrind comparison

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
printf '%s\n' '--- COLUMN-MAJOR BASELINE ---'
rg 'PROGRAM TOTALS' evidence/wsl2/profiling-20260628T094613Z/cachegrind-baseline.txt
printf '%s\n' '--- ROW-MAJOR OPTIMIZED ---'
rg 'PROGRAM TOTALS' evidence/wsl2/profiling-20260628T094613Z/cachegrind-optimized.txt
printf '%s\n' 'Baseline D1 read misses: 1,065,034'
printf '%s\n' 'Optimized D1 read misses: 81,969 (about 92.3% fewer)'
```

Replace **SCREENSHOT 09**.

## 10 – Final analysis

```bash
cd "/home/prabhath/works/ctec41022-performance-benchmark"
printf 'Combined raw rows: '
awk 'FNR>1 {n++} END {print n}' \
  results/raw/windows/official-windows-20260628T102608Z.csv \
  results/raw/wsl2/official-wsl2-20260628T100303Z.csv \
  results/raw/docker/official-docker-20260628T141932Z.csv
printf 'Summary configurations: '
awk 'END {print NR-1}' results/processed/official-combined/summary.csv
printf '%s\n' 'Generated charts:'
ls -1 report/figures/*comparison* report/figures/*speedups*
```

The expected counts are 780 raw rows and 78 summary configurations. Replace **SCREENSHOT 10**.

## Final Word steps

1. Open `CTEC41022-Performance-Benchmark-Report.docx` in Microsoft Word.
2. Fill in name, student ID, group, and submission date.
3. For each numbered marker, delete the placeholder image and paste the matching screenshot.
4. Keep each caption directly below its screenshot.
5. Right-click the table of contents and choose **Update Field → Update entire table**.
6. Read the report and change wording where needed so you can explain every section.
7. Save the Word file, then export a PDF only if the submission system requests one.
