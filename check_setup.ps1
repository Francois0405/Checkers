<#
.SYNOPSIS
    Comprueba que el entorno y las dependencias de Checkers estan listos para compilar.

.DESCRIPTION
    - Busca Visual Studio con el toolset C++ (v145 = VS 2026) mediante vswhere.
    - Comprueba que estan todas las librerias (.lib), cabeceras, DLLs y recursos (data/).
    - Verifica que las DLLs son de 32 bits (x86), que es la unica plataforma soportada.
    - Con -Repair restaura desde git los ficheros de dependencias que falten o esten modificados.
    - Con -Build compila Debug|x86 con MSBuild y muestra el resultado.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\check_setup.ps1
    powershell -ExecutionPolicy Bypass -File .\check_setup.ps1 -Repair -Build
#>
[CmdletBinding()]
param(
    [switch]$Repair,
    [switch]$Build,
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$projDir = Join-Path $root '2. Platforms\0. Windows Desktop'
$resDir = Join-Path $root '1. Resources'
$script:errors = 0
$script:warnings = 0

function Write-Ok($msg)   { Write-Host "  [OK]    $msg" -ForegroundColor Green }
function Write-Warn($msg) { Write-Host "  [AVISO] $msg" -ForegroundColor Yellow; $script:warnings++ }
function Write-Fail($msg) { Write-Host "  [ERROR] $msg" -ForegroundColor Red; $script:errors++ }

# Devuelve la arquitectura de un binario PE (DLL/EXE): x86, x64, ARM64 o desconocida
function Get-PeMachine([string]$path) {
    $fs = [System.IO.File]::OpenRead($path)
    try {
        $br = New-Object System.IO.BinaryReader($fs)
        $fs.Position = 0x3C
        $peOffset = $br.ReadInt32()
        $fs.Position = $peOffset + 4
        switch ($br.ReadUInt16()) {
            0x014C { 'x86' }
            0x8664 { 'x64' }
            0xAA64 { 'ARM64' }
            default { 'desconocida' }
        }
    }
    finally { $fs.Dispose() }
}

# Ficheros necesarios (rutas relativas a la raiz del repo)
$required = @(
    '2. Platforms\0. Windows Desktop\MP_Practica.sln',
    '2. Platforms\0. Windows Desktop\MP_Practica.vcxproj',
    '2. Platforms\0. Windows Desktop\extlibs\SDL2.lib',
    '2. Platforms\0. Windows Desktop\extlibs\SDL2_image.lib',
    '2. Platforms\0. Windows Desktop\extlibs\SDL2_ttf.lib',
    '2. Platforms\0. Windows Desktop\extlibs\libpng16.lib',
    '2. Platforms\0. Windows Desktop\extlibs\SDL\include\SDL.h',
    '2. Platforms\0. Windows Desktop\extlibs\SDL\include\SDL_image.h',
    '2. Platforms\0. Windows Desktop\extlibs\SDL_ttf\include\SDL_ttf.h',
    '2. Platforms\0. Windows Desktop\extlibs\libpng\png.h',
    '1. Resources\data\Games\tauler_inicial.txt',
    '1. Resources\data\Fonts\FreeSans.ttf',
    '1. Resources\data\GUI\fons.png',
    '1. Resources\data\GUI\tauler.png',
    '1. Resources\data\GUI\posicio_valida.png',
    '1. Resources\data\Fitxes\fitxa_blanca.png',
    '1. Resources\data\Fitxes\fitxa_negra.png',
    '1. Resources\data\Fitxes\dama_blanca.png',
    '1. Resources\data\Fitxes\dama_negra.png'
)
$dlls = @('SDL2.dll', 'SDL2_image.dll', 'SDL2_ttf.dll', 'libpng16.dll', 'zlib1.dll', 'libfreetype-6.dll') |
    ForEach-Object { "2. Platforms\0. Windows Desktop\Program\$_" }

Write-Host ''
Write-Host '=== Comprobacion del entorno de Checkers ===' -ForegroundColor Cyan

# ---------------------------------------------------------------- git / reparacion
Write-Host ''
Write-Host '[1/4] Ficheros del repositorio'
$git = Get-Command git -ErrorAction SilentlyContinue
if ($Repair) {
    if (-not $git) {
        Write-Fail 'No se encuentra git en el PATH: no se puede usar -Repair.'
    }
    else {
        $toRestore = @()
        foreach ($rel in ($required + $dlls)) {
            $relGit = $rel -replace '\\', '/'
            $tracked = & git -C $root ls-files -- "$relGit"
            if (-not $tracked) { continue }
            $changed = & git -C $root status --porcelain -- "$relGit"
            if ($changed) { $toRestore += $relGit }
        }
        if ($toRestore.Count -gt 0) {
            & git -C $root checkout HEAD -- @toRestore
            if ($LASTEXITCODE -eq 0) {
                $toRestore | ForEach-Object { Write-Ok "Restaurado desde git: $_" }
            }
            else {
                Write-Fail 'git checkout ha fallado al restaurar dependencias.'
            }
        }
        else {
            Write-Ok 'No hay dependencias que restaurar.'
        }
    }
}

$missing = @()
foreach ($rel in $required) {
    if (-not (Test-Path -LiteralPath (Join-Path $root $rel))) { $missing += $rel }
}
if ($missing.Count -eq 0) {
    Write-Ok "Librerias, cabeceras y recursos presentes ($($required.Count) ficheros)."
}
else {
    $missing | ForEach-Object { Write-Fail "Falta: $_" }
    Write-Host '          Ejecuta de nuevo con -Repair, o haz "git pull" / vuelve a clonar.' -ForegroundColor Yellow
}

# ---------------------------------------------------------------- DLLs
Write-Host ''
Write-Host '[2/4] DLLs de ejecucion (deben ser x86)'
foreach ($rel in $dlls) {
    $full = Join-Path $root $rel
    $name = Split-Path $rel -Leaf
    if (-not (Test-Path -LiteralPath $full)) {
        Write-Fail "Falta: $rel"
        continue
    }
    $arch = Get-PeMachine $full
    if ($arch -eq 'x86') { Write-Ok "$name ($arch)" }
    else { Write-Fail "$name es $arch; el proyecto solo soporta x86." }
}

# ---------------------------------------------------------------- Visual Studio
Write-Host ''
Write-Host '[3/4] Visual Studio / MSBuild'
$msbuild = $null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    Write-Fail 'No se encuentra vswhere.exe: Visual Studio no parece estar instalado.'
}
else {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vsPath) {
        Write-Fail 'Visual Studio esta instalado pero sin la carga de trabajo "Desarrollo para el escritorio con C++".'
    }
    else {
        $vsName = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property displayName
        Write-Ok "$vsName en $vsPath"
        $msbuild = Join-Path $vsPath 'MSBuild\Current\Bin\MSBuild.exe'
        if (-not (Test-Path -LiteralPath $msbuild)) {
            Write-Fail 'No se encuentra MSBuild.exe dentro de la instalacion.'
            $msbuild = $null
        }
        $toolsets = Get-ChildItem -Path (Join-Path $vsPath 'MSBuild\Microsoft\VC') -Recurse -Directory -Filter 'v14*' -ErrorAction SilentlyContinue |
            Where-Object { $_.Parent.Name -eq 'PlatformToolsets' } | Select-Object -ExpandProperty Name -Unique
        if ($toolsets -contains 'v145') {
            Write-Ok 'Toolset v145 (VS 2026) disponible.'
        }
        else {
            Write-Fail ("El proyecto usa el toolset v145 (VS 2026) y aqui solo hay: " + ($toolsets -join ', ') +
                '. Instala VS 2026 o haz clic derecho en el proyecto > Redestinar proyectos.')
        }
    }
}

# ---------------------------------------------------------------- compilacion opcional
Write-Host ''
Write-Host '[4/4] Compilacion'
if (-not $Build) {
    Write-Host '  (omitida; usa -Build para compilar Debug|x86)'
}
elseif ($script:errors -gt 0 -or -not $msbuild) {
    Write-Fail 'Se omite la compilacion porque hay errores previos.'
}
else {
    $preset = "x86-$($Configuration.ToLower())"
    Write-Host "  Compilando con CMake (preset $preset) y ejecutando los tests..."
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root 'build.ps1') -Preset $preset -Test
    if ($LASTEXITCODE -eq 0) {
        Write-Ok "Compilado y tests OK: build\$preset\bin\Checkers.exe"
    }
    else {
        Write-Fail "build.ps1 ha fallado (codigo $LASTEXITCODE)."
    }
}

# ---------------------------------------------------------------- resumen
Write-Host ''
if ($script:errors -gt 0) {
    Write-Host "RESULTADO: $($script:errors) error(es), $($script:warnings) aviso(s)." -ForegroundColor Red
    exit 1
}
Write-Host "RESULTADO: todo correcto ($($script:warnings) aviso(s))." -ForegroundColor Green
Write-Host "Compila y juega con: .\build.ps1 -Run   (o abre la carpeta en VS Code / Visual Studio)." -ForegroundColor Green
exit 0
