# Compile ZipWonder et lance les tests sous Windows.
# Usage : .\scripts\build.ps1 [-Preset msvc-debug] [-NoTests] [-Fresh]
param(
    [string]$Preset = 'msvc-debug',
    [switch]$NoTests,
    [switch]$Fresh   # reconfigure de zéro (après un changement de dépendances)
)
$ErrorActionPreference = 'Stop'

if (-not $env:QT_ROOT_DIR) { $env:QT_ROOT_DIR = 'C:\Qt\6.10.3\msvc2022_64' }
if (-not $env:VCPKG_ROOT) { $env:VCPKG_ROOT = Join-Path $env:USERPROFILE '.zipwonder-tools\vcpkg' }
if (-not (Test-Path "$env:VCPKG_ROOT\vcpkg.exe")) { throw "vcpkg introuvable : $env:VCPKG_ROOT (définissez VCPKG_ROOT)" }
if (-not (Test-Path $env:QT_ROOT_DIR)) { throw "Qt introuvable : $env:QT_ROOT_DIR (définissez QT_ROOT_DIR)" }

# Ouvre l'environnement du compilateur MSVC (cl.exe, Ninja, SDK Windows) si besoin.
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $installer = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
    $env:PATH = "$installer;$env:PATH"   # Enter-VsDevShell appelle lui-même vswhere.exe
    $vswhere = Join-Path $installer 'vswhere.exe'
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'Outils C++ de Visual Studio introuvables.' }
    Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
}

Set-Location (Split-Path $PSScriptRoot -Parent)
# Les outils écrivent leurs avertissements sur stderr : on juge seulement leur code de retour.
$ErrorActionPreference = 'Continue'
if ($Fresh) { cmake --preset $Preset --fresh } else { cmake --preset $Preset }
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build --preset $Preset
if ($LASTEXITCODE) { exit $LASTEXITCODE }
if (-not $NoTests) {
    ctest --preset $Preset
    exit $LASTEXITCODE
}
