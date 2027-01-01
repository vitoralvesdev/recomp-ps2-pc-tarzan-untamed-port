# Abre o jogo por N segundos com o diagnostico ligado, fecha e mostra o resumo com nomes das funcoes.
# Capturas e logs ficam em analysis\boot\.
param([int]$Segundos = 30)
$raiz = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $raiz 'runtime\TarzanUntamedRuntime.exe'
$dir = Join-Path $raiz 'analysis\boot'
New-Item -ItemType Directory -Force $dir | Out-Null
Remove-Item "$dir\*.png", "$dir\*.log" -ErrorAction SilentlyContinue
$env:TARZAN_TRACE = '1'
$p = Start-Process $exe -ArgumentList "`"$raiz\original\extracted\SLES_503.50`"" -WorkingDirectory $dir `
    -RedirectStandardOutput "$dir\out.log" -RedirectStandardError "$dir\err.log" -PassThru
$env:TARZAN_TRACE = $null
$null = $p.Handle
if (-not $p.WaitForExit($Segundos * 1000)) { Stop-Process -Id $p.Id; "rodou $Segundos s sem cair" } else { "saiu com codigo $($p.ExitCode)" }
python "$PSScriptRoot\nomes.py" "$dir\err.log" | Set-Content "$dir\nomes.log" -Encoding utf8
Get-ChildItem $dir | Select-Object Name, Length
