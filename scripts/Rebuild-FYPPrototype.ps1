param([string]$BuildDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build'))
$ErrorActionPreference = 'Stop'
$Repo = Split-Path -Parent $PSScriptRoot
cmake -S $Repo -B $BuildDir -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $BuildDir --parallel 2
exit $LASTEXITCODE
