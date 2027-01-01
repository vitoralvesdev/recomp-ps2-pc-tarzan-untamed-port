function Get-TarzanCMake {
    # 1) CMake do proprio projeto (tools\, incluido no projeto)
    $local = Join-Path (Split-Path $PSScriptRoot -Parent) 'tools\cmake\cmake-4.4.4-windows-x86_64\bin\cmake.exe'
    if (Test-Path -LiteralPath $local -PathType Leaf) { return $local }
    $command = Get-Command cmake.exe -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }

    $programFilesX86 = [Environment]::GetEnvironmentVariable('ProgramFiles(x86)')
    if ($programFilesX86) {
        $vswhere = Join-Path $programFilesX86 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (Test-Path -LiteralPath $vswhere -PathType Leaf) {
            $install = & $vswhere -latest -products '*' -property installationPath
            if ($install) {
                $bundled = Join-Path $install 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
                if (Test-Path -LiteralPath $bundled -PathType Leaf) { return $bundled }
            }
        }
    }

    throw 'CMake 3.21+ não foi encontrado. Instale o CMake ou o componente CMake do Visual Studio e tente novamente.'
}

function Write-TarzanProgress {
    param([ValidateRange(0, 100)][int]$Percent, [Parameter(Mandatory)][string]$Message)
    $singleLine = $Message.Replace("`r", ' ').Replace("`n", ' ')
    Write-Output "[TARZAN_PROGRESS] $Percent $singleLine"
}

# Dependencias ja presentes em build\deps: usadas sem baixar nada (um clone limpo baixa pelo FetchContent).
function Get-TarzanDepArgs {
    param([Parameter(Mandatory)][string]$BuildDir)
    $base = Join-Path $BuildDir 'deps'
    "-DFETCHCONTENT_BASE_DIR=$base"
    foreach ($n in 'raylib', 'elfio', 'fmt', 'toml11', 'libdwarf', 'rabbitizer', 'nlohmann_json') {
        $p = Join-Path $base "$n-src"
        if (Test-Path -LiteralPath $p) { "-DFETCHCONTENT_SOURCE_DIR_$($n.ToUpper())=$($p.Replace('\','/'))" }
    }
}

Export-ModuleMember -Function Get-TarzanDepArgs, Get-TarzanCMake, Write-TarzanProgress
