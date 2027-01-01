# Compila o runtime com o codigo do jogo -> runtime\TarzanUntamedRuntime.exe
param([string]$BuildDir = '')
$ErrorActionPreference = 'Continue'  # avisos no stderr nao sao erro; vale o codigo de saida
$projectRoot = Split-Path $PSScriptRoot -Parent
if (-not $BuildDir) { $BuildDir = Join-Path $projectRoot 'build' }
Import-Module (Join-Path $PSScriptRoot 'Build.Common.psm1')
$cmake = Get-TarzanCMake
$deps = Get-TarzanDepArgs $BuildDir
if (-not (Test-Path "$projectRoot\src\generated-ghidra\ps2_recompiled_functions.h")) { & "$PSScriptRoot\Recompilar.ps1" }
$port = Join-Path $BuildDir 'port'
& $cmake -S $projectRoot -B $port -G 'Visual Studio 17 2022' -A x64 @deps -DPS2X_ENABLE_FFMPEG=ON "-DPS2X_FFMPEG_LOCAL_DIR=$($projectRoot.Replace('\','/'))/tools/ffmpeg" '-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc /MP6'
if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o port' }
& $cmake --build $port --config Release --target ps2EntryRunner
if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o port' }
