# CTEC41022 Performance Benchmark

This C++17 project compares CPU, memory, file-I/O, and mixed workloads in native Windows, Ubuntu on WSL2, and Docker.

## Repository structure

- `src` and `include`: benchmark source code
- `config`: fixed experiment settings
- `scripts/linux`: WSL2, Docker, profiling, and environment scripts
- `scripts/windows`: native Windows scripts
- `results/raw`: 260 measured rows from each environment
- `results/processed`: combined summaries and comparisons
- `evidence`: hardware, software, and profiling output
- `report`: final Word report and result charts

## Build

```bash
make o0 o1 o2 o3
```

The main executable is `build/o3/benchmark`. Run `make help` to list the other build targets.

## Run experiments

WSL2 pilot run:

```bash
scripts/linux/run-experiments.sh wsl2 pilot
```

Docker pilot run:

```bash
scripts/linux/run-docker.sh pilot
```

Native Windows uses `scripts/windows/Run-Experiments.ps1` from an NTFS copy of the repository.

The official dataset contains 780 successful measurements: 260 each from Windows, WSL2, and Docker. The frozen settings are in `config/experiment.conf`.
