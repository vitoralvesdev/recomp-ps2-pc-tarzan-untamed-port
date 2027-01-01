# Importa e analisa o executavel do jogo no Ghidra (projeto analysis\Tarzan).
param([string]$ElfPath = '')
$ErrorActionPreference = 'Continue'
$projectRoot = Split-Path $PSScriptRoot -Parent
. "$PSScriptRoot\Ghidra.Common.ps1"
if (-not $ElfPath) { $ElfPath = Join-Path $projectRoot 'original\extracted\SLES_503.50' }
$headless = Initialize-Ghidra
New-Item -ItemType Directory -Force -Path "$projectRoot\analysis" | Out-Null
& $headless "$projectRoot\analysis" Tarzan -import $ElfPath -overwrite -processor 'r5900:LE:32:default' -log "$projectRoot\analysis\ghidra.log"
if ($LASTEXITCODE -ne 0) { throw 'Falha na analise Ghidra; consulte analysis\ghidra.log' }
