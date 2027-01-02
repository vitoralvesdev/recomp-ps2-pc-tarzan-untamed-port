# Monta o ZIP da release -> dist\TarzanUntamed-<versao>-windows-x64.zip e dist\SHA256SUMS.txt.
# O RecompLauncher so le o recomplauncher.json que vai dentro do ZIP, ao lado do executavel.
# Compila o launcher e o runtime antes; -SemCompilar empacota o que ja esta compilado.
# O ZIP nunca leva disco, dados do jogo, saves ou logs: so os arquivos listados aqui.
param([switch]$SemCompilar)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent

if (-not $SemCompilar) {
    & "$PSScriptRoot\Compilar-Launcher.ps1"
    & "$PSScriptRoot\Compilar-Port.ps1"
    $ErrorActionPreference = 'Stop'
}

$header = Get-Content -LiteralPath "$projectRoot\src\launcher\version.h" -Raw
if ($header -notmatch 'TARZAN_LAUNCHER_VERSION_STRING_UTF8\s+"([0-9]+\.[0-9]+\.[0-9]+)"') {
    throw 'Versao nao encontrada em src\launcher\version.h.'
}
$version = $Matches[1]

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$visualStudio = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem -LiteralPath "$visualStudio\VC\Redist\MSVC" -Directory |
    Where-Object { $_.Name -match '^\d+(\.\d+){2,3}$' } |
    Sort-Object { [version]$_.Name } -Descending |
    ForEach-Object { Get-ChildItem -Path "$($_.FullName)\x64\Microsoft.VC*.CRT" -Directory } |
    Select-Object -First 1
if (-not $crt) { throw 'Redistribuivel do Visual C++ x64 nao encontrado.' }

# Runtime e as DLLs de que ele depende (dumpbin /dependents). O resto de runtime\ fica fora.
$runtimeFiles = @(
    'TarzanUntamedRuntime.exe',
    'avcodec-61.dll', 'avutil-59.dll', 'swscale-8.dll', 'swresample-5.dll',
    'libwebp.dll', 'libwebpmux.dll', 'libsharpyuv.dll', 'jxl.dll', 'jxl_cms.dll', 'jxl_threads.dll',
    'brotlicommon.dll', 'brotlidec.dll', 'brotlienc.dll', 'zlib1.dll'
)
# destino no ZIP -> origem
$files = [ordered]@{
    'Tarzan Untamed.exe'  = "$projectRoot\Tarzan Untamed.exe"
    'recomplauncher.json' = "$projectRoot\recomplauncher.json"
    'README.md'           = "$projectRoot\README.md"
    'LICENSE'             = "$projectRoot\LICENSE"
}
foreach ($name in $runtimeFiles) { $files["runtime/$name"] = "$projectRoot\runtime\$name" }
foreach ($name in 'msvcp140.dll', 'vcruntime140.dll', 'vcruntime140_1.dll') { $files["runtime/$name"] = Join-Path $crt.FullName $name }
foreach ($file in Get-ChildItem -LiteralPath "$projectRoot\languages\texts" -Filter *.tsv) { $files["languages/texts/$($file.Name)"] = $file.FullName }
foreach ($file in Get-ChildItem -LiteralPath "$projectRoot\docs\third-party-runtime" -File) { $files["licenses/$($file.Name)"] = $file.FullName }
$files['licenses/PS2Recomp-LICENSE'] = "$projectRoot\tools\PS2Recomp\LICENSE"
$files['licenses/rcheevos-LICENSE'] = "$projectRoot\vendor\rcheevos\LICENSE"

$missing = @($files.Values | Where-Object { -not (Test-Path -LiteralPath $_ -PathType Leaf) })
if ($missing) { throw "Arquivos ausentes:`n$($missing -join "`n")" }

# O manifesto precisa apontar para o que vai no ZIP e para o repositorio do launcher.
$manifest = Get-Content -LiteralPath "$projectRoot\recomplauncher.json" -Raw -Encoding UTF8 | ConvertFrom-Json
foreach ($program in @($manifest.prepare.program) + @($manifest.start.program)) {
    if (-not $files.Contains($program)) { throw "recomplauncher.json aponta para um programa fora do pacote: $program" }
}
$repository = 'vitoralvesdev/recomp-ps2-pc-tarzan-untamed-port'
if ($manifest.repo -ne $repository) { throw "recomplauncher.json: repo deveria ser $repository" }
# Cada ajuste mostrado pelo RecompLauncher precisa ser uma chave que o launcher le do config.ini.
$config = Get-Content -LiteralPath "$projectRoot\src\launcher\config.cpp" -Raw
foreach ($setting in $manifest.settings) {
    foreach ($choice in $setting.choices) {
        foreach ($key in $choice.set.PSObject.Properties.Name) {
            if (-not $config.Contains("key == `"$key`"")) { throw "recomplauncher.json: o launcher nao le a chave $key" }
        }
    }
}

$dist = Join-Path $projectRoot 'dist'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
$zipName = "TarzanUntamed-$version-windows-x64.zip"
$zip = Join-Path $dist $zipName
if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }

$commit = (& git -C $projectRoot rev-parse HEAD).Trim()
$dirty = [bool](& git -C $projectRoot status --porcelain)
$runtimeHash = (Get-FileHash -LiteralPath "$projectRoot\runtime\TarzanUntamedRuntime.exe" -Algorithm SHA256).Hash.ToLowerInvariant()
$info = "version=$version`r`nsource_commit=$commit`r`nsource_dirty=$($dirty.ToString().ToLowerInvariant())`r`nruntime_sha256=$runtimeHash`r`n"

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$prefix = "TarzanUntamed-$version/"
$archive = [IO.Compression.ZipFile]::Open($zip, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($entry in $files.Keys) {
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $files[$entry], $prefix + $entry,
            [IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
    $writer = New-Object IO.StreamWriter($archive.CreateEntry($prefix + 'BUILD-INFO.txt').Open())
    try { $writer.Write($info) } finally { $writer.Dispose() }
} finally { $archive.Dispose() }

$hash = (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText((Join-Path $dist 'SHA256SUMS.txt'), "$hash  $zipName`n")
if ($dirty) { Write-Warning 'Ha mudancas nao commitadas: nao publique este ZIP.' }
"Pacote: $zip ($([math]::Round((Get-Item -LiteralPath $zip).Length / 1MB)) MB, $($files.Count + 1) arquivos)"
"SHA-256: $hash"
