# Compila o recompilador (ps2_recomp) e o analisador do PS2Recomp.
param([string]$BuildDir = '')
$ErrorActionPreference = 'Continue'  # avisos no stderr nao sao erro; vale o codigo de saida
$projectRoot = Split-Path $PSScriptRoot -Parent
if (-not $BuildDir) { $BuildDir = Join-Path $projectRoot 'build' }
Import-Module (Join-Path $PSScriptRoot 'Build.Common.psm1')
$cmake = Get-TarzanCMake
$deps = Get-TarzanDepArgs $BuildDir
& $cmake -S (Join-Path $projectRoot 'tools\PS2Recomp') -B (Join-Path $BuildDir 'ps2recomp') -G 'Visual Studio 17 2022' -A x64 @deps -DPS2X_BUILD_STUDIO=OFF -DPS2X_BUILD_TEST=OFF -DPS2X_BUILD_RUNTIME=OFF
if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o PS2Recomp' }
& $cmake --build (Join-Path $BuildDir 'ps2recomp') --config Release --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o PS2Recomp' }
