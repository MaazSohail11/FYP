param([string]$BuildDir = (Join-Path (Split-Path -Parent $PSScriptRoot) 'build'),
    [int]$Frames = 300,
    [string]$Image = ''
)

$ErrorActionPreference = 'Stop'
$Exe = Join-Path $BuildDir 'bin\fyp_prototype.exe'
if (-not (Test-Path -LiteralPath $Exe)) { throw "FYP Prototype is not built: $Exe" }

$args = @('--benchmark', $Frames.ToString())
if ($Image) { $args = @('--image', $Image) + $args }
& $Exe @args
exit $LASTEXITCODE
