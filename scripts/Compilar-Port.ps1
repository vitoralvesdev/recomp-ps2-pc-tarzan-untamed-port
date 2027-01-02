# Compila o runtime com o codigo do jogo -> runtime\TarzanUntamedRuntime.exe
# Build incremental: so o que mudou de conteudo e recompilado (ver Build.Incremental.psm1).
# -Plano mostra o que mudou desde o ultimo build e se o codigo do jogo inteiro sera recompilado, sem compilar.
param([string]$BuildDir = '', [switch]$Plano)
$ErrorActionPreference = 'Continue'  # avisos no stderr nao sao erro; vale o codigo de saida
$projectRoot = Split-Path $PSScriptRoot -Parent
if (-not $BuildDir) { $BuildDir = Join-Path $projectRoot 'build' }
Import-Module (Join-Path $PSScriptRoot 'Build.Common.psm1')
Import-Module (Join-Path $PSScriptRoot 'Build.Incremental.psm1') -Force
$manifest = Join-Path $BuildDir 'carimbos.tsv'
if ($Plano) {
    if (-not (Test-Path -LiteralPath $manifest)) { 'Sem build anterior registrado.'; return }
    $changed = @(Compare-TarzanStamps $projectRoot $manifest)
    "$($changed.Count) arquivo(s) com conteudo alterado:"; $changed | Select-Object -First 40
    $headers = @(Get-TarzanGameHeaders $projectRoot | Where-Object { $changed -contains $_ })
    if ($headers) { 'AVISO: o codigo do jogo inteiro sera recompilado por causa de:'; $headers }
    else { 'O codigo do jogo nao sera recompilado inteiro.' }
    return
}
$runtimeExe = Join-Path $projectRoot 'runtime\TarzanUntamedRuntime.exe'
if (Get-Process TarzanUntamedRuntime -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $runtimeExe }) {
    throw 'O jogo esta aberto: feche-o antes de compilar (o executavel nao pode ser substituido).'
}
$watch = [System.Diagnostics.Stopwatch]::StartNew()
$cmake = Get-TarzanCMake
$deps = Get-TarzanDepArgs $BuildDir
if (-not (Test-Path "$projectRoot\src\generated-ghidra\ps2_recompiled_functions.h")) { & "$PSScriptRoot\Recompilar.ps1" }
# Microprogramas de VU1 capturados em jogo (logs\vu1) viram C++ em src\generated-vu; sem capturas, a VU1 e interpretada.
if (Test-Path "$projectRoot\logs\vu1\vu1_*.bin") {
    $aot = Join-Path $BuildDir 'vu-aot'
    & $cmake -S "$projectRoot\tools\vu-aot" -B $aot -G 'Visual Studio 17 2022' -A x64
    if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o recompilador de VU1' }
    & $cmake --build $aot --config Release
    if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o recompilador de VU1' }
    $env:VU1_RECOMP_EXACT_FMAC = '1'; $env:VU1_RECOMP_NORM_LOADS = '1'  # mesma aritmetica do interpretador
    Remove-Item "$projectRoot\src\generated-vu\*.cpp" -ErrorAction SilentlyContinue  # nomes mudam com o tamanho dos blocos
    & "$aot\Release\tarzan_vu_aot.exe" "$projectRoot\logs\vu1" "$projectRoot\src\generated-vu" 32  # blocos pequenos, como no Skate: o compilador otimiza melhor
    if ($LASTEXITCODE -ne 0) { throw 'Falha gerando o codigo de VU1' }
}
$port = Join-Path $BuildDir 'port'
& $cmake -S $projectRoot -B $port -G 'Visual Studio 17 2022' -A x64 @deps -DPS2X_ENABLE_FFMPEG=ON "-DPS2X_FFMPEG_LOCAL_DIR=$($projectRoot.Replace('\','/'))/tools/ffmpeg" '-DCMAKE_CXX_FLAGS=/DWIN32 /D_WINDOWS /EHsc /MP6'
if ($LASTEXITCODE -ne 0) { throw 'Falha configurando o port' }
# Datas antigas de volta para o que nao mudou. O registro sai antes de compilar: um build interrompido ou com erro
# nao deixa um registro que nao corresponde aos objetos gerados.
$changed = @(Compare-TarzanStamps $projectRoot $manifest -Restore)
Write-Output "[build] $($changed.Count) fonte(s) com conteudo alterado"
$previous = "$manifest.anterior"
if (Test-Path -LiteralPath $manifest) { Move-Item -LiteralPath $manifest -Destination $previous -Force }
& $cmake --build $port --config Release --target ps2EntryRunner --parallel
if ($LASTEXITCODE -ne 0) { throw 'Falha compilando o port' }
Save-TarzanStamps $projectRoot $manifest
Write-Output "[build] pronto em $([int]$watch.Elapsed.TotalSeconds) s"
