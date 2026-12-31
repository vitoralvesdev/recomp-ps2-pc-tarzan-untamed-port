# Importa e analisa o executavel do jogo no Ghidra (projeto analysis\Tarzan).
param([string]$ElfPath = '')
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\Env.ps1"
if (-not $ElfPath) { $ElfPath = Join-Path $Raiz 'original\extracted\SLES_503.50' }
$env:JAVA_HOME = Get-TarzanTool jdk
$env:PATH = "$env:JAVA_HOME\bin;$env:PATH"
$dados = Join-Path $Raiz 'analysis\ghidra-user'
New-Item -ItemType Directory -Force -Path $dados | Out-Null
$env:APPDATA = $dados
$ghidra = Get-TarzanTool ghidra
# O log4j do Ghidra quebra com acento no caminho: inicia por uma juncao ASCII.
if ($ghidra -match '[^\x00-\x7F]') {
    $juncao = Join-Path $env:SystemDrive 'ghidra-tarzan-link'
    if (-not (Test-Path -LiteralPath $juncao)) { New-Item -ItemType Junction -Path $juncao -Target $ghidra | Out-Null }
    $ghidra = $juncao
}
& (Join-Path $ghidra 'support\analyzeHeadless.bat') (Join-Path $Raiz 'analysis') Tarzan -import $ElfPath -overwrite `
    -processor 'r5900:LE:32:default' -log (Join-Path $Raiz 'analysis\ghidra.log')
if ($LASTEXITCODE -ne 0) { throw 'Falha na analise Ghidra; consulte analysis\ghidra.log' }
