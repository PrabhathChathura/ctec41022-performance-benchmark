param(
    [ValidateSet("pilot", "official")]
    [string]$Mode = "pilot",
    [string]$MsysRoot = "G:\msys64",
    [switch]$AllowLowDisk
)

$ErrorActionPreference = "Stop"
$UcrtBin = Join-Path $MsysRoot "ucrt64\bin"
$MsysBin = Join-Path $MsysRoot "usr\bin"
if (-not (Test-Path $UcrtBin)) {
    throw "MSYS2 UCRT64 tools were not found at $UcrtBin"
}
$env:Path = "$UcrtBin;$MsysBin;$env:Path"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).ProviderPath
if ($Root.StartsWith("\\wsl")) {
    throw "Native Windows experiments must run from an NTFS copy of this repository, not a WSL UNC path"
}
$Config = @{}
Get-Content (Join-Path $Root "config/experiment.conf") | ForEach-Object {
    $Line = $_.Trim()
    if ($Line -and -not $Line.StartsWith("#")) {
        $Name, $Value = $Line.Split("=", 2)
        $Config[$Name] = $Value
    }
}

if ($Mode -eq "official" -and $Config.EXPERIMENT_STATUS -ne "official") {
    throw "Refusing official run: experiment configuration is not frozen"
}
if ($Mode -eq "official" -and (Get-PSDrive C).Free -lt 20GB -and -not $AllowLowDisk) {
    throw "Refusing official run: C: has less than 20 GiB free"
}
if ($Mode -eq "official" -and (Get-PSDrive C).Free -lt 20GB -and $AllowLowDisk) {
    Write-Warning "C: has less than 20 GiB free; benchmark repository and temporary files must remain on another drive"
}

$Make = Get-Command mingw32-make -ErrorAction SilentlyContinue
if (-not $Make) {
    $Make = Get-Command make -ErrorAction Stop
}

Push-Location $Root
try {
    & $Make.Source "REVISION=$($Config.SOURCE_REVISION)" clean o0 o1 o2 o3 smoke
    if ($LASTEXITCODE -ne 0) { throw "Build or smoke tests failed" }

    $Runs = if ($Mode -eq "pilot") { 2 } else { [int]$Config.REPETITIONS }
    $Warmups = if ($Mode -eq "pilot") { 1 } else { [int]$Config.WARMUPS }
    $RunId = "$Mode-windows-$([DateTime]::UtcNow.ToString('yyyyMMddTHHmmssZ'))"
    $ResultDir = Join-Path $Root "results/raw/windows"
    $TempDir = Join-Path $Root "tmp/windows"
    New-Item -ItemType Directory -Force -Path $ResultDir, $TempDir | Out-Null
    $Output = Join-Path $ResultDir "$RunId.csv"
    $WarmupOutput = Join-Path $TempDir "$RunId-warmup.csv"
    if (Test-Path $Output) { throw "Refusing to overwrite $Output" }

    function Get-Benchmark([string]$Optimization) {
        $Base = Join-Path $Root "build/$($Optimization.ToLower())/benchmark"
        if (Test-Path "$Base.exe") { return "$Base.exe" }
        if (Test-Path $Base) { return $Base }
        throw "Benchmark binary not found for $Optimization"
    }

    function Invoke-Case(
        [string]$Optimization,
        [string]$Workload,
        [string]$Implementation,
        [int]$Threads,
        [uint64]$Size
    ) {
        $Binary = Get-Benchmark $Optimization
        for ($Warmup = 1; $Warmup -le $Warmups; $Warmup++) {
            & $Binary --workload $Workload --implementation $Implementation --threads $Threads `
                --size $Size --seed $Config.SEED --repetition 0 --environment windows `
                --run-id "$RunId-warmup" --output $WarmupOutput --temp-dir $TempDir | Out-Null
            if ($LASTEXITCODE -ne 0) { throw "Warmup failed" }
        }
        Remove-Item -Force -ErrorAction SilentlyContinue $WarmupOutput

        for ($Repetition = 1; $Repetition -le $Runs; $Repetition++) {
            & $Binary --workload $Workload --implementation $Implementation --threads $Threads `
                --size $Size --seed $Config.SEED --repetition $Repetition --environment windows `
                --run-id $RunId --output $Output --temp-dir $TempDir
            if ($LASTEXITCODE -ne 0) { throw "Measured run failed" }
        }
        Start-Sleep -Seconds ([int]$Config.COOLDOWN_SECONDS)
    }

    foreach ($Optimization in @("O0", "O3")) {
        foreach ($Implementation in @("baseline", "optimized")) {
            Invoke-Case $Optimization cpu $Implementation 1 ([uint64]$Config.CPU_SIZE)
            Invoke-Case $Optimization cpu $Implementation ([int]$Config.THREADS) ([uint64]$Config.CPU_SIZE)
            Invoke-Case $Optimization memory $Implementation 1 ([uint64]$Config.MEMORY_SIZE)
            Invoke-Case $Optimization memory $Implementation ([int]$Config.THREADS) ([uint64]$Config.MEMORY_SIZE)
            Invoke-Case $Optimization io $Implementation 1 ([uint64]$Config.IO_SIZE)
            Invoke-Case $Optimization mixed $Implementation 1 ([uint64]$Config.MIXED_SIZE)
        }
    }
    foreach ($Optimization in @("O1", "O2")) {
        Invoke-Case $Optimization cpu optimized 1 ([uint64]$Config.CPU_SIZE)
    }

    Write-Host "Completed $Mode session: $Output"
} finally {
    Pop-Location
}
