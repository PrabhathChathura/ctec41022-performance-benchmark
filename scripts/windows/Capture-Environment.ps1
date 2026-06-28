param(
    [string]$OutputPath,
    [string]$MsysRoot = "G:\msys64"
)

$ErrorActionPreference = "Stop"
$UcrtBin = Join-Path $MsysRoot "ucrt64\bin"
$MsysBin = Join-Path $MsysRoot "usr\bin"
if (Test-Path $UcrtBin) {
    $env:Path = "$UcrtBin;$MsysBin;$env:Path"
}
$Root = (Resolve-Path (Join-Path $PSScriptRoot "../..")).ProviderPath
if (-not $OutputPath) {
    $OutputPath = Join-Path $Root "evidence/windows/environment.txt"
}
New-Item -ItemType Directory -Force -Path (Split-Path $OutputPath) | Out-Null

$Lines = [System.Collections.Generic.List[string]]::new()
$Lines.Add("captured_utc=$([DateTime]::UtcNow.ToString('yyyy-MM-ddTHH:mm:ssZ'))")
$Lines.Add("environment=windows")
$SourceRevision = "unknown"
if (-not $Root.StartsWith("\\wsl")) {
    $Git = Get-Command git -ErrorAction SilentlyContinue
    if ($Git) {
        $SourceRevision = & $Git.Source -C $Root rev-parse HEAD 2>$null
    }
}
$Lines.Add("source_revision=$SourceRevision")
$Lines.Add("")
$Lines.Add("[operating_system]")
$OperatingSystem = Get-CimInstance Win32_OperatingSystem
$Lines.Add("caption=$($OperatingSystem.Caption)")
$Lines.Add("version=$($OperatingSystem.Version)")
$Lines.Add("build=$($OperatingSystem.BuildNumber)")
$Lines.Add("")
$Lines.Add("[cpu]")
$Processor = Get-CimInstance Win32_Processor | Select-Object -First 1
$Lines.Add("name=$($Processor.Name)")
$Lines.Add("cores=$($Processor.NumberOfCores)")
$Lines.Add("logical_processors=$($Processor.NumberOfLogicalProcessors)")
$Lines.Add("")
$Lines.Add("[memory]")
$Computer = Get-CimInstance Win32_ComputerSystem
$Lines.Add("total_bytes=$($Computer.TotalPhysicalMemory)")
$Lines.Add("")
$Lines.Add("[storage]")
Get-PhysicalDisk | ForEach-Object {
    $Lines.Add("name=$($_.FriendlyName); media=$($_.MediaType); bus=$($_.BusType); bytes=$($_.Size)")
}
$Drive = Get-PSDrive -Name C
$Lines.Add("c_used_bytes=$($Drive.Used)")
$Lines.Add("c_free_bytes=$($Drive.Free)")
$Lines.Add("")
$Lines.Add("[toolchain]")
$Tools = @{
    "gcc" = @("gcc")
    "g++" = @("g++")
    "make" = @("make", "mingw32-make")
    "gprof" = @("gprof")
    "objdump" = @("objdump")
}
foreach ($Tool in $Tools.Keys) {
    $Command = $Tools[$Tool] | ForEach-Object {
        Get-Command $_ -ErrorAction SilentlyContinue
    } | Select-Object -First 1
    if ($Command) {
        $Version = & $Command.Source --version 2>&1 | Select-Object -First 1
        $Lines.Add("$Tool=$Version")
    } else {
        $Lines.Add("$Tool=not-installed")
    }
}

$Lines | Set-Content -Encoding UTF8 $OutputPath
Write-Host "Environment evidence written to $OutputPath"
