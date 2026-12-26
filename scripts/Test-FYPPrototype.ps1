param([string]$BuildDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build'))
$ErrorActionPreference = 'Stop'
ctest '--test-dir' $BuildDir '--output-on-failure'
exit $LASTEXITCODE
