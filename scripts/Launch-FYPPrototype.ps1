param([string]$BuildDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build'), [switch]$Benchmark)

$ErrorActionPreference = 'Stop'
$Exe = Join-Path $BuildDir 'bin\fyp_prototype.exe'
if (-not (Test-Path -LiteralPath $Exe)) { throw "FYP Prototype is not built: $Exe" }

if ($Benchmark) {
    & $Exe '--benchmark' '300'
} else {
    Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe)
}
