# Compila so o launcher -> "Tarzan Untamed.exe" na raiz (nao precisa de disco).
$ErrorActionPreference = 'Continue'
$projectRoot = Split-Path $PSScriptRoot -Parent
Import-Module (Join-Path $PSScriptRoot 'Build.Common.psm1')
$cmake = Get-TarzanCMake
$build = Join-Path $projectRoot 'build\launcher'
& $cmake -S $projectRoot -B $build -G 'Visual Studio 17 2022' -A x64 -DTARZAN_BUILD_LAUNCHER_ONLY=ON
if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o launcher' }
& $cmake --build $build --config Release --target TarzanUntamedLauncher
if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o launcher' }
