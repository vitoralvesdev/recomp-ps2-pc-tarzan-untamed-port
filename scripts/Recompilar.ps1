# Traduz o ELF do disco para C++ em src\generated-ghidra, conforme recomp\ghidra.toml.
$ErrorActionPreference = 'Continue'
$projectRoot = Split-Path $PSScriptRoot -Parent
Set-Location $projectRoot
$recompiler = Join-Path $projectRoot 'build\ps2recomp\ps2xRecomp\Release\ps2_recomp.exe'
if (-not (Test-Path -LiteralPath $recompiler)) { & "$PSScriptRoot\Compilar-Ferramentas.ps1" }
New-Item -ItemType Directory -Force -Path src\generated-ghidra, analysis | Out-Null
& $recompiler recomp/ghidra.toml > analysis\recomp.log
if ($LASTEXITCODE -ne 0) { throw 'Falha na recompilacao; veja analysis\recomp.log' }
