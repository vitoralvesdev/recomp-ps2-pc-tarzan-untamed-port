# Ponto unico para localizar as ferramentas. Use sempre este arquivo.
# Ferramentas pesadas (CMake, Ghidra, JDK, 7-Zip) e fontes das dependencias ja baixadas vem de tools\ deste
# projeto ou, se nao houver, do port irmao do Disney's Extreme Skate Adventure (TARZAN_SHARED_PORT para mudar).
#   . "$PSScriptRoot\Env.ps1"; Get-TarzanTool cmake
$Raiz = Split-Path $PSScriptRoot -Parent
$Shared = if ($env:TARZAN_SHARED_PORT) { $env:TARZAN_SHARED_PORT } else { Join-Path (Split-Path $Raiz -Parent) 'Disneys-Extreme-Skate-Adventure-port' }

function Get-TarzanPath([string]$Relative) {
    foreach ($base in @($Raiz, $Shared)) {
        $p = Join-Path $base $Relative
        if (Test-Path -LiteralPath $p) { return $p }
    }
    throw "Ferramenta ausente: $Relative (nem no projeto nem em $Shared)"
}

function Get-TarzanTool([ValidateSet('cmake', '7z', 'ghidra', 'jdk')][string]$Nome) {
    switch ($Nome) {
        # Os .exe do port irmao rodam em integridade baixa (sandbox do Codex) e nao gravam aqui: usar os instalados.
        'cmake' {
            $vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -products * -latest -property installationPath
            Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
        }
        '7z' { Get-TarzanPath 'tools\7-Zip\7z.exe' }
        'ghidra' { Get-TarzanPath 'tools\ghidra-12.1.4' }
        'jdk' { $j = Get-ChildItem "$env:ProgramFiles\Java" -Directory -Filter 'jdk-2*' | Sort-Object Name | Select-Object -Last 1
                if (-not $j) { throw 'Instale um JDK 21 ou mais novo.' }; $j.FullName }
    }
}

# Argumentos do CMake que apontam para as dependencias ja baixadas (nada e baixado de novo).
function Get-TarzanDepArgs {
    $map = @{ RAYLIB = 'raylib'; ELFIO = 'elfio'; FMT = 'fmt'; TOML11 = 'toml11'; LIBDWARF = 'libdwarf'; RABBITIZER = 'rabbitizer'; NLOHMANN_JSON = 'nlohmann_json' }
    foreach ($k in $map.Keys) {
        foreach ($base in @($Raiz, $Shared)) {
            $p = Join-Path $base "build\deps\$($map[$k])-src"
            if (Test-Path -LiteralPath $p) { "-DFETCHCONTENT_SOURCE_DIR_$k=$($p.Replace('\','/'))"; break }
        }
    }
}
