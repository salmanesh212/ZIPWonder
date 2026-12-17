# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Prépare un dossier d'installation complet de ZipWonder (M8, ADR-0008) :
#   build\<preset>\stage\ZipWonder\   programme, DLL du menu, Qt (windeployqt), licences, scripts
#   ...\ZipWonder.msix                 paquet sparse signé (identité Windows, nouveau menu contextuel)
# Le projet doit déjà être compilé avec ce préréglage (.\scripts\build.ps1 -Preset msvc-release).
#
# Usage : .\packaging\windows\Build-ZipWonderPackage.ps1 [-Preset msvc-release] [-NoSign] [-Setup]
param(
    [string]$Preset = 'msvc-release',
    [switch]$NoSign,  # prépare le dossier sans signer (le paquet ne pourra pas être installé)
    [switch]$Setup    # produit aussi setup.exe avec Inno Setup 6 (M10)
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$build = Join-Path $root "build\$Preset"
$package = Join-Path $build 'package'
$stage = Join-Path $build 'stage\ZipWonder'
if (-not $env:QT_ROOT_DIR) { $env:QT_ROOT_DIR = 'C:\Qt\6.10.3\msvc2022_64' }

foreach ($f in 'ZipWonder.exe', 'ZipWonderShell.dll', 'package\AppxManifest.xml', 'zipwonder-ids.json') {
    if (-not (Test-Path (Join-Path $build $f))) { throw "Introuvable : build\$Preset\$f. Compilez d'abord ce préréglage." }
}
$licenses = Join-Path $root 'docs\licenses'
foreach ($f in 'LGPL-3.0.txt', 'GPL-3.0.txt') {
    if (-not (Test-Path (Join-Path $licenses $f))) {
        throw "Licence manquante : docs\licenses\$f (texte officiel de gnu.org, à livrer avec Qt, ADR-0005)."
    }
}

# Outils du SDK Windows : la version la plus récente installée.
$kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
$sdk = Get-ChildItem $kits -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'x64\makeappx.exe') } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $sdk) { throw 'makeappx.exe introuvable : installez le SDK Windows.' }
$makeappx = Join-Path $sdk.FullName 'x64\makeappx.exe'
$signtool = Join-Path $sdk.FullName 'x64\signtool.exe'

Write-Host "1/4 Dossier d'installation : $stage"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Force $stage | Out-Null
Copy-Item (Join-Path $build 'ZipWonder.exe'), (Join-Path $build 'ZipWonderShell.dll') $stage

Write-Host '2/4 Bibliothèques Qt (windeployqt)'
$deploy = Join-Path $env:QT_ROOT_DIR 'bin\windeployqt.exe'
$mode = if ($Preset -match 'debug|asan') { '--debug' } else { '--release' }
# Exclus : débogage QML (qmltooling, jamais chez un utilisateur), réseau (ZipWonder n'en utilise pas),
# OpenGL logiciel et compilateurs de shaders (Qt Quick dessine avec Direct3D 11, fourni par Windows),
# installateur du runtime Visual C++ (ses DLL sont copiées juste après).
& $deploy $mode --qmldir (Join-Path $root 'src\ui\qml') --no-compiler-runtime --no-opengl-sw `
    --no-system-d3d-compiler --no-system-dxc-compiler `
    --skip-plugin-types 'qmltooling,networkinformation,tls,generic' `
    (Join-Path $stage 'ZipWonder.exe') | Out-Null
if ($LASTEXITCODE) { throw "windeployqt a échoué ($LASTEXITCODE)" }

# Runtime Visual C++ « local » : ses DLL à côté de ZipWonder.exe, comme Microsoft l'autorise. Ainsi
# l'installation ne demande ni droits d'administrateur ni installateur séparé.
if ($mode -eq '--release') {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $crt = Get-ChildItem (Join-Path $vs 'VC\Redist\MSVC') -Directory |
        Where-Object { Test-Path (Join-Path $_.FullName 'x64\Microsoft.VC143.CRT') } |
        Sort-Object { [version]($_.Name -replace '[^0-9.]', '') } -Descending | Select-Object -First 1
    if (-not $crt) { throw 'Runtime Visual C++ redistribuable introuvable (VC\Redist\MSVC\*\x64\Microsoft.VC143.CRT).' }
    Copy-Item (Join-Path $crt.FullName 'x64\Microsoft.VC143.CRT\*.dll') $stage
} else {
    Write-Warning 'Préréglage de débogage : runtime Visual C++ non copié (ses DLL de débogage ne sont pas redistribuables).'
}

Write-Host '3/4 Licences et scripts'
$lic = New-Item -ItemType Directory -Force (Join-Path $stage 'licenses')
Copy-Item (Join-Path $licenses 'THIRD_PARTY_NOTICES.md'), (Join-Path $licenses 'LGPL-3.0.txt'), (Join-Path $licenses 'GPL-3.0.txt') $lic
Copy-Item (Join-Path $root 'src\ui\fonts\OFL.txt') (Join-Path $lic 'OFL-IBM-Plex.txt')
Copy-Item (Join-Path $build 'zipwonder-ids.json') $stage
Copy-Item (Join-Path $PSScriptRoot 'Install-ZipWonder.ps1'), (Join-Path $PSScriptRoot 'Uninstall-ZipWonder.ps1') $stage
# Logos du paquet : avec un emplacement externe, Windows les lit dans le dossier d'installation, pas dans
# le .msix. Sans eux, la barre des tâches montre un carré gris à la place de l'icône (essai en sandbox, M8).
Copy-Item (Join-Path $package 'Assets') (Join-Path $stage 'Assets') -Recurse
# Marque qui permet à la désinstallation de vérifier qu'elle supprime bien un dossier ZipWonder.
Set-Content -Path (Join-Path $stage '.zipwonder-install') -Value 'ZipWonder' -Encoding ASCII

Write-Host '4/4 Paquet sparse'
$msix = Join-Path $stage 'ZipWonder.msix'
& $makeappx pack /o /d $package /nv /p $msix | Out-Null
if ($LASTEXITCODE) { throw "makeappx a échoué ($LASTEXITCODE)" }
if ($NoSign) {
    Write-Host 'Paquet NON signé (-NoSign) : il ne pourra pas être installé.'
} else {
    $ids = Get-Content (Join-Path $build 'zipwonder-ids.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $cert = Get-ChildItem Cert:\CurrentUser\My | Where-Object { $_.Subject -eq $ids.publisher -and $_.NotAfter -gt (Get-Date) -and $_.HasPrivateKey } |
        Sort-Object NotAfter -Descending | Select-Object -First 1
    if (-not $cert) { throw "Aucun certificat « $($ids.publisher) » : lancez New-ZipWonderDevCertificate.ps1." }
    & $signtool sign /fd SHA256 /sha1 $cert.Thumbprint /s My $msix | Out-Null
    if ($LASTEXITCODE) { throw "signtool a échoué ($LASTEXITCODE)" }
    Write-Host "Paquet signé avec $($cert.Thumbprint)"
}
if ($Setup) {
    # Installateur grand public (M10, ADR-0009 proposé) : Inno Setup 6, installé à part sur ce poste.
    $iscc = @(
        (Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:ProgramFiles 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
    ) | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $iscc) { throw 'Inno Setup 6 introuvable (ISCC.exe) : installez-le pour produire setup.exe.' }
    $ids = Get-Content (Join-Path $build 'zipwonder-ids.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $version = ($ids.version -split '\.')[0..2] -join '.'
    $out = Join-Path $build 'setup'
    & $iscc /Q "/DAppVersion=$version" "/DStageDir=$stage" "/DOutputDir=$out" (Join-Path $PSScriptRoot 'ZipWonder.iss')
    if ($LASTEXITCODE) { throw "Inno Setup a échoué ($LASTEXITCODE)" }
    Write-Host "Installateur : $out\ZipWonder-$version-setup.exe (non signé : Windows affichera SmartScreen)"
}
Write-Host ''
Write-Host "Prêt. Pour installer (VM de test) : & '$stage\Install-ZipWonder.ps1'"
