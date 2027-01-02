# Build incremental por conteudo.
# O MSBuild decide o que recompilar pela data dos arquivos. Os geradores (recompilador do EE e da VU1) e o git
# regravam arquivos sem mudar nada, e com isso o codigo do jogo inteiro era recompilado. Depois de cada build
# completo guardamos data e hash de cada fonte; antes do proximo, quem so mudou de data volta a data antiga.

$script:Folders = 'src', 'native', 'tools\vu-aot', 'tools\PS2Recomp\ps2xRuntime\src', 'tools\PS2Recomp\ps2xRuntime\include',
    'tools\PS2Recomp\ps2xIOP\src', 'tools\PS2Recomp\ps2xIOP\include'
$script:Extensions = '.c', '.cpp', '.cxx', '.h', '.hpp', '.inl'

function Get-TarzanSources {
    param([Parameter(Mandatory)][string]$Root)
    foreach ($folder in $script:Folders) {
        $path = Join-Path $Root $folder
        if (-not (Test-Path -LiteralPath $path)) { continue }
        foreach ($file in [System.IO.Directory]::EnumerateFiles($path, '*', 'AllDirectories')) {
            if ($script:Extensions -contains [System.IO.Path]::GetExtension($file)) { $file }
        }
    }
}

function Get-TarzanHash {
    param([Parameter(Mandatory)][System.Security.Cryptography.HashAlgorithm]$Sha, [Parameter(Mandatory)][string]$Path)
    [System.BitConverter]::ToString($Sha.ComputeHash([System.IO.File]::ReadAllBytes($Path)))
}

function Read-TarzanStamps {
    param([Parameter(Mandatory)][string]$Manifest)
    $stamps = @{}
    if (Test-Path -LiteralPath $Manifest) {
        foreach ($line in [System.IO.File]::ReadAllLines($Manifest)) {
            $ticks, $hash, $path = $line.Split("`t")
            $stamps[$path] = @([long]$ticks, $hash)
        }
    }
    $stamps
}

# Devolve os fontes cujo conteudo mudou desde o ultimo build. Com -Restore, devolve a data antiga aos demais.
function Compare-TarzanStamps {
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Manifest, [switch]$Restore)
    $stamps = Read-TarzanStamps $Manifest
    $sha = [System.Security.Cryptography.SHA1]::Create()
    foreach ($file in Get-TarzanSources $Root) {
        $old = $stamps[$file]
        if (-not $old) { $file; continue }
        if ([System.IO.File]::GetLastWriteTimeUtc($file).Ticks -eq $old[0]) { continue }
        if ((Get-TarzanHash $sha $file) -ne $old[1]) { $file; continue }
        if ($Restore) { [System.IO.File]::SetLastWriteTimeUtc($file, [datetime]::new($old[0], 'Utc')) }
    }
}

function Save-TarzanStamps {
    param([Parameter(Mandatory)][string]$Root, [Parameter(Mandatory)][string]$Manifest)
    $stamps = Read-TarzanStamps $Manifest
    $sha = [System.Security.Cryptography.SHA1]::Create()
    $lines = foreach ($file in Get-TarzanSources $Root) {
        $ticks = [System.IO.File]::GetLastWriteTimeUtc($file).Ticks
        $old = $stamps[$file]
        $hash = if ($old -and $old[0] -eq $ticks) { $old[1] } else { Get-TarzanHash $sha $file }
        "$ticks`t$hash`t$file"
    }
    [System.IO.File]::WriteAllLines($Manifest, [string[]]$lines)
}

# Cabecalhos que o codigo recompilado do jogo inclui (direta ou indiretamente): mudar um deles recompila tudo.
function Get-TarzanGameHeaders {
    param([Parameter(Mandatory)][string]$Root)
    $includeDirs = "$Root\tools\PS2Recomp\ps2xRuntime\include", "$Root\tools\PS2Recomp\ps2xIOP\include",
        "$Root\src\generated-ghidra"
    $seen = @{}
    $pending = New-Object System.Collections.Generic.Queue[string]
    foreach ($name in 'ps2_runtime.h', 'ps2_runtime_macros.h', 'ps2_recompiled_functions.h', 'ps2_recompiled_stubs.h') {
        $pending.Enqueue($name)
    }
    while ($pending.Count) {
        $name = $pending.Dequeue()
        foreach ($dir in $includeDirs) {
            $path = Join-Path $dir ($name -replace '/', '\')
            if ($seen.ContainsKey($path) -or -not (Test-Path -LiteralPath $path)) { continue }
            $seen[$path] = $true
            foreach ($match in [regex]::Matches([System.IO.File]::ReadAllText($path), '(?m)^\s*#include\s+"([^"]+)"')) {
                $pending.Enqueue($match.Groups[1].Value)
            }
        }
    }
    $seen.Keys
}

Export-ModuleMember -Function Compare-TarzanStamps, Save-TarzanStamps, Get-TarzanGameHeaders
