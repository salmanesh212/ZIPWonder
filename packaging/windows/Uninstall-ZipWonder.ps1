# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Désinstalle ZipWonder de l'utilisateur courant : paquet sparse, entrées de l'ancien menu, « Ouvrir avec »,
# raccourci, puis le dossier %LOCALAPPDATA%\Programs\ZipWonder (seulement s'il porte la marque d'installation).
# Usage : & "$env:LOCALAPPDATA\Programs\ZipWonder\Uninstall-ZipWonder.ps1" [-RestartExplorer] [-KeepFiles]
param(
    [switch]$RestartExplorer,
    [switch]$KeepFiles   # l'installateur setup.exe (M10) supprime lui-même les fichiers
)
$ErrorActionPreference = 'Stop'
$target = Join-Path $env:LOCALAPPDATA 'Programs\ZipWonder'
$idsFile = Join-Path $PSScriptRoot 'zipwonder-ids.json'
if (-not (Test-Path $idsFile)) { $idsFile = Join-Path $target 'zipwonder-ids.json' }
$ids = Get-Content $idsFile -Raw -Encoding UTF8 | ConvertFrom-Json
$classes = 'Software\Classes'  # API .NET : « * » est un nom, pas un joker

Get-AppxPackage -Name $ids.packageName -ErrorAction SilentlyContinue | Remove-AppxPackage

$keys = @()
foreach ($c in $ids.clsid.compress, $ids.clsid.extractHere, $ids.clsid.extractTo, $ids.clsid.open) { $keys += "$classes\CLSID\{$c}" }
foreach ($v in 'ZipWonder.ExtractHere', 'ZipWonder.ExtractTo', 'ZipWonder.Open', 'ZipWonder.Compress') { $keys += "$classes\*\shell\$v" }
$keys += "$classes\Directory\shell\ZipWonder.Compress", "$classes\ZipWonder.Archive", "$classes\Applications\ZipWonder.exe"
$hkcu = [Microsoft.Win32.Registry]::CurrentUser
foreach ($k in $keys) { $hkcu.DeleteSubKeyTree($k, $false) }
foreach ($ext in '.zip', '.tar', '.tgz', '.tbz', '.tbz2', '.gz', '.bz2') {
    $key = $hkcu.OpenSubKey("$classes\$ext\OpenWithProgids", $true)
    if ($key) { $key.DeleteValue('ZipWonder.Archive', $false); $key.Close() }
}
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk'
if (Test-Path $shortcut) { Remove-Item $shortcut -Force }

if ($RestartExplorer) {
    Stop-Process -Name explorer -Force
    Start-Process explorer.exe
}
if ($KeepFiles) {
    Write-Host 'Entrées de ZipWonder retirées de Windows ; les fichiers sont laissés à l''installateur.'
} elseif (Test-Path (Join-Path $target '.zipwonder-install')) {
    # Le script peut tourner depuis ce dossier : la suppression est confiée à un processus séparé.
    Start-Process -WindowStyle Hidden cmd.exe -ArgumentList '/c', "timeout /t 2 >nul & rmdir /s /q `"$target`""
    Write-Host "ZipWonder est désinstallé ; le dossier $target sera supprimé dans un instant."
} else {
    Write-Host 'ZipWonder est désinstallé (aucun dossier d''installation trouvé).'
}
