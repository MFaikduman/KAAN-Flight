param([string]$Engine=$env:UE_5_7_ROOT)
$ErrorActionPreference = 'Stop'
if (!$Engine) { $Engine = 'C:\Program Files\Epic Games\UE_5.7' }
$build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$python = Join-Path $Engine 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
if (!(Test-Path -LiteralPath $build) -or !(Test-Path -LiteralPath $python)) {
    throw 'Run .\Setup.ps1 -Engine "D:\Epic Games\UE_5.7" with your engine folder.'
}
& $python -m pip install --disable-pip-version-check --only-binary=:all: --target "$PSScriptRoot\Tools\Runtime" --upgrade 'numpy==1.26.4' 'jsbsim==1.3.3'
if ($LASTEXITCODE) { throw 'Python dependency installation failed' }
& $python "$PSScriptRoot\Tools\verify_flight.py"
if ($LASTEXITCODE) { throw 'Flight worker verification failed' }
& $build KaanSimEditor Win64 Development "-Project=$PSScriptRoot\KaanSim.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6
if ($LASTEXITCODE) { throw 'Editor build failed' }
if (!(Test-Path -LiteralPath "$PSScriptRoot\Content\Flight\JetField.uasset")) {
    & $python "$PSScriptRoot\Tools\foley.py"
    if ($LASTEXITCODE) { throw 'Procedural sound synthesis failed' }
    $editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    & $editor "$PSScriptRoot\KaanSim.uproject" "-ExecutePythonScript=$PSScriptRoot\Tools\import_foley.py" -nullrhi -NoSplash -unattended -nosound -NoP4 -stdout
    if ($LASTEXITCODE -or !(Test-Path -LiteralPath "$PSScriptRoot\Content\Flight\JetField.uasset")) { throw 'Audio import failed' }
}
