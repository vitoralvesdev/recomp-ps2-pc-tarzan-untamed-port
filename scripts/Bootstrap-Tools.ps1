# Confere as ferramentas do projeto, todas dentro de tools\. NADA e baixado da internet.
$ErrorActionPreference = 'Stop'
$raiz = Split-Path $PSScriptRoot -Parent
$itens = @{
    'CMake 4.4.4' = 'tools\cmake\cmake-4.4.4-windows-x86_64\bin\cmake.exe'
    '7-Zip' = 'tools\7-Zip\7z.exe'
    'JDK 25' = 'tools\jdk-25\bin\java.exe'
    'Ghidra 12.1.4' = 'tools\ghidra-12.1.4\support\analyzeHeadless.bat'
    'REA (MCP, Node 22+)' = 'tools\rea\node_modules\rea-agents\scripts\rea.mjs'
    'PS2Recomp' = 'tools\PS2Recomp\ps2xRuntime\CMakeLists.txt'
}
$faltam = @()
foreach ($i in $itens.GetEnumerator()) {
    if (Test-Path -LiteralPath (Join-Path $raiz $i.Value) -PathType Leaf) { Write-Output "ok      $($i.Key)" }
    else { Write-Output "AUSENTE $($i.Key)  ($($i.Value))"; $faltam += $i.Key }
}
if ($faltam) { throw ('Ferramentas ausentes em tools\: ' + ($faltam -join ', ')) }
