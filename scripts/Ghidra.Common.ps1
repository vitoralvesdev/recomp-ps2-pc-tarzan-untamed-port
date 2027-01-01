# Ponto unico para usar Ghidra/JDK (e as demais ferramentas) do projeto. SEMPRE use este arquivo.
# Tudo vem de tools\ (conferido por scripts\Bootstrap-Tools.ps1, sem baixar nada).
#   . "$PWD\scripts\Ghidra.Common.ps1"
#   Invoke-GhidraHeadless -Script Dec.java -ScriptArgs 0x3d9d50   # projeto analysis\Tarzan (somente leitura)
function Initialize-Ghidra {
    $raiz = Split-Path $PSScriptRoot -Parent
    $ghidra = Join-Path $raiz 'tools\ghidra-12.1.4'
    $env:JAVA_HOME = Join-Path $raiz 'tools\jdk-25'
    $dados = Join-Path $raiz 'tools\ghidra-user'
    New-Item -ItemType Directory -Force -Path $dados | Out-Null
    $env:APPDATA = $dados
    $env:PATH = "$env:JAVA_HOME\bin;$env:PATH"
    # O log4j do Ghidra quebra com acento no caminho: inicia por uma juncao ASCII.
    if ($ghidra -match '[^\x00-\x7F]') {
        $juncao = Join-Path $env:SystemDrive 'ghidra-tarzan-link'
        if (-not (Test-Path -LiteralPath $juncao)) { New-Item -ItemType Junction -Path $juncao -Target $ghidra | Out-Null }
        $ghidra = $juncao
    }
    return (Join-Path $ghidra 'support\analyzeHeadless.bat')
}

function Invoke-GhidraHeadless {
    param([Parameter(Mandatory)][string]$Script, [string]$ScriptDir, [string[]]$ScriptArgs = @(), [string]$Process = 'SLES_503.50', [string]$Project = 'Tarzan')
    $raiz = Split-Path $PSScriptRoot -Parent
    if (-not $ScriptDir) { $ScriptDir = Join-Path $raiz 'ghidra-scripts' }
    $headless = Initialize-Ghidra
    & $headless (Join-Path $raiz 'analysis') $Project -process $Process -noanalysis -readOnly -scriptPath $ScriptDir -postScript $Script @ScriptArgs
}

function Get-TarzanTool {
    param([Parameter(Mandatory)][ValidateSet('cmake', '7z', 'rea')][string]$Nome)
    $raiz = Split-Path $PSScriptRoot -Parent
    $c = switch ($Nome) {
        'cmake' { Join-Path $raiz 'tools\cmake\cmake-4.4.4-windows-x86_64\bin\cmake.exe' }
        'rea' { Join-Path $raiz 'tools\rea\node_modules\rea-agents\scripts\rea.mjs' }
        '7z' { Join-Path $raiz 'tools\7-Zip\7z.exe' }
    }
    if (Test-Path -LiteralPath $c -PathType Leaf) { return $c }
    return $null
}
