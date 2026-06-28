param(
    [Parameter(Mandatory = $true)]
    [string]$Command,
    [string]$MsysRoot = "G:\msys64"
)

$ErrorActionPreference = "Stop"
$Bash = Join-Path $MsysRoot "usr\bin\bash.exe"
if (-not (Test-Path $Bash)) {
    throw "MSYS2 bash was not found at $Bash"
}

$env:MSYSTEM = "UCRT64"
$env:CHERE_INVOKING = "1"
& $Bash -lc $Command
exit $LASTEXITCODE

