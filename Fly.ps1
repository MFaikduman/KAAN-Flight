param([string]$Engine=$env:UE_5_7_ROOT,
    [ValidateSet('Hangar','Valley','Night','Sunset','CloudStart','High')][string]$Scene='Valley',
    [switch]$Quiet)
$ErrorActionPreference='Stop'
if (!$Engine) { $Engine = 'C:\Program Files\Epic Games\UE_5.7' }
$exe = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor.exe'
if (!(Test-Path -LiteralPath "$PSScriptRoot\Binaries\Win64\UnrealEditor-KaanSim.dll")) { throw 'Run Setup.ps1 first' }
$options = @(('"' + "$PSScriptRoot\KaanSim.uproject" + '"'), '-game','-NoSplash','-d3d12','-windowed','-ResX=1920','-ResY=1080','-NoScreenMessages','-NoP4')
if ($Scene -ne 'Hangar') { $options += "-$Scene" }
if ($Scene -eq 'Night') { $options += '-High' }
if ($Quiet) { $options += '-QuietStart' }
Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory $PSScriptRoot
