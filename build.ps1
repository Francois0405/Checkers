<#
.SYNOPSIS
    Windows: configura, compila, (opcionalment prova) i executa Checkers des de la terminal.
    Linux: build-linux.sh | macOS: build-macos.sh

.DESCRIPTION
    Carrega automaticament l'entorn de Visual Studio (compilador cl, CMake i Ninja)
    i despres fa servir els presets de CMakePresets.json.

.EXAMPLE
    .\build.ps1                         # configura, compila x86-debug i executa el joc
    .\build.ps1 -Test                   # executa tests i inicia el joc
    .\build.ps1 -Run                    # compila i executa el joc
    .\build.ps1 -Preset x86-release
    .\build.ps1 -Preset x64-vcpkg-debug # x64 amb dependencies de vcpkg
    .\build.ps1 -Clean                  # esborra build/<preset> abans de compilar
#>
[CmdletBinding()]
param(
    [ValidateSet('x86-debug', 'x86-release', 'x64-vcpkg-debug', 'x64-vcpkg-release')]
    [string]$Preset = 'x86-debug',
    [switch]$Test,
    [switch]$NoRun,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot

function Invoke-Step([string]$title, [scriptblock]$action) {
    Write-Host "`n=== $title ===" -ForegroundColor Cyan
    & $action
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: '$title' ha fallat (codi $LASTEXITCODE)." -ForegroundColor Red
        exit $LASTEXITCODE
    }
}

# --- 1. Localitzar Visual Studio i carregar el seu entorn (cl, cmake, ninja) -----------------
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    Write-Host 'No s''ha trobat Visual Studio. Instal-la VS 2026 (o Build Tools) amb "Desenvolupament per a l''escriptori amb C++".' -ForegroundColor Red
    exit 1
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    Write-Host 'Visual Studio no te les eines de C++ (MSVC) instal-lades.' -ForegroundColor Red
    exit 1
}

$targetArch = if ($Preset -like 'x86-*') { 'x86' } else { 'x64' }
if ($env:VSCMD_ARG_TGT_ARCH -ne $targetArch) {
    # Metode oficial de Microsoft per carregar el "Developer PowerShell" (cl, cmake, ninja, vcpkg)
    Write-Host "Carregant entorn de Visual Studio ($targetArch)..." -ForegroundColor DarkGray
    $env:PATH = "$(Split-Path $vswhere);$env:PATH"
    Import-Module (Join-Path $vsPath 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vsPath -SkipAutomaticLocation -DevCmdArguments "-arch=$targetArch -host_arch=x64 -no_logo" | Out-Null
}
foreach ($tool in 'cl', 'cmake', 'ninja') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Write-Host "No s'ha trobat '$tool' a l'entorn de Visual Studio. Instal-la el component 'C++ CMake tools for Windows'." -ForegroundColor Red
        exit 1
    }
}

if ($Preset -like '*vcpkg*' -and -not $env:VCPKG_ROOT) {
    $env:VCPKG_ROOT = Join-Path $vsPath 'VC\vcpkg'
}

# --- 2. Configurar, compilar, provar, executar --------------------------------------------
Push-Location $root
try {
    if ($Clean) {
        $dir = Join-Path $root "build\$Preset"
        if (Test-Path -LiteralPath $dir) { Remove-Item -LiteralPath $dir -Recurse -Force }
    }

    Invoke-Step "Configurant ($Preset)" { cmake --preset $Preset }
    Invoke-Step "Compilant ($Preset)"   { cmake --build --preset $Preset }

    if ($Test) {
        Invoke-Step 'Tests' { ctest --preset $Preset }
    }

    $exe = Join-Path $root "build\$Preset\bin\Checkers.exe"
    Write-Host "`nExecutable: $exe" -ForegroundColor Green

    if (-not $NoRun) {
        Write-Host "`n=== Executant Checkers ===" -ForegroundColor Cyan
        & $exe
        Write-Host "Checkers ha acabat amb codi $LASTEXITCODE."
    }
}
finally {
    Pop-Location
}
