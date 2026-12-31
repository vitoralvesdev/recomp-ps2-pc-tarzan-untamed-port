# Compila o recompilador (ps2_recomp) e o analisador do PS2Recomp.
$ErrorActionPreference = 'Continue'  # avisos do CMake no stderr nao sao erro; vale o codigo de saida
. "$PSScriptRoot\Env.ps1"
$cmake = Get-TarzanTool cmake
$build = Join-Path $Raiz 'build\ps2recomp'
$deps = Get-TarzanDepArgs
& $cmake -S (Join-Path $Raiz 'tools\PS2Recomp') -B $build -G 'Visual Studio 17 2022' -A x64 @deps `
    -DPS2X_BUILD_STUDIO=OFF -DPS2X_BUILD_TEST=OFF -DPS2X_BUILD_RUNTIME=OFF
if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o PS2Recomp' }
& $cmake --build $build --config Release --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o PS2Recomp' }

