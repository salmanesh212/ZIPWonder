# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Installe ZipWonder pour l'utilisateur courant (sans droits administrateur), depuis le dossier préparé
# par Build-ZipWonderPackage.ps1 (M8, ADR-0008). Ce que fait le script, et rien d'autre :
#   1. copie le programme dans %LOCALAPPDATA%\Programs\ZipWonder ;
#   2. enregistre le paquet sparse (identité Windows) : entrées dans le NOUVEAU menu contextuel ;
#      si c'est impossible (Windows trop ancien, certificat non approuvé) ou avec -LegacyMenu, enregistre
#      à la place les mêmes entrées dans l'ancien menu (« Afficher plus d'options »), par le registre ;
#   3. ajoute ZipWonder à « Ouvrir avec » pour .zip, .tar, .tgz, .gz, .bz2… SANS changer l'application
#      par défaut de ces fichiers ;
#   4. crée un raccourci dans le menu Démarrer.
# Tout est écrit dans le profil de l'utilisateur (HKCU) et retiré par Uninstall-ZipWonder.ps1.
#
# Usage : & .\Install-ZipWonder.ps1 [-LegacyMenu] [-RestartExplorer] [-InPlace]
param(
    [switch]$LegacyMenu,       # n'essaie pas le paquet : ancien menu seulement
    [switch]$RestartExplorer,  # redémarre l'Explorateur pour qu'il voie les nouvelles entrées
    [switch]$InPlace           # fichiers déjà copiés (installateur setup.exe, M10) : enregistre seulement
)
$ErrorActionPreference = 'Stop'
$source = $PSScriptRoot
$target = if ($InPlace) { $PSScriptRoot } else { Join-Path $env:LOCALAPPDATA 'Programs\ZipWonder' }
$ids = Get-Content (Join-Path $source 'zipwonder-ids.json') -Raw -Encoding UTF8 | ConvertFrom-Json
if (-not (Test-Path (Join-Path $source 'ZipWonder.exe'))) { throw 'Lancez ce script depuis le dossier préparé.' }
if (-not $InPlace -and (Resolve-Path $source).Path -eq $target) { throw "Ce dossier est déjà l'installation." }

if ($InPlace) {
    Write-Host "1/4 Fichiers déjà en place dans $target"
    Get-AppxPackage -Name $ids.packageName -ErrorAction SilentlyContinue | Remove-AppxPackage -ErrorAction SilentlyContinue
} else {
    Write-Host "1/4 Copie vers $target"
    Get-Process ZipWonder -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$target*" } | ForEach-Object {
        throw 'ZipWonder est ouvert : fermez-le puis relancez.'
    }
    # Retire d'abord l'ancien paquet : il tient la DLL du menu ouverte dans l'Explorateur.
    Get-AppxPackage -Name $ids.packageName -ErrorAction SilentlyContinue | Remove-AppxPackage -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $target | Out-Null
    robocopy $source $target /E /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Copie impossible (robocopy $LASTEXITCODE). Fermez l'Explorateur ou ZipWonder puis réessayez." }
}
$exe = Join-Path $target 'ZipWonder.exe'
$dll = Join-Path $target 'ZipWonderShell.dll'

# Registre : API .NET, qui prend chaque nom au pied de la lettre. Les commandes PowerShell (-Path) liraient
# « * » (tous les fichiers) comme un joker et viseraient d'autres clés.
$classes = 'Software\Classes'
function Set-Key([string]$Path, [hashtable]$Values) {
    $key = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($Path)
    try {
        foreach ($k in $Values.Keys) {
            $name = if ($k -eq '(default)') { '' } else { $k }
            $key.SetValue($name, [string]$Values[$k], [Microsoft.Win32.RegistryValueKind]::String)
        }
    } finally { $key.Close() }
}
function Register-LegacyMenu {
    # Même DLL, enregistrée comme serveur COM de l'utilisateur, puis branchée sur l'ancien menu.
    $verbs = @(
        @{ Id = 'ZipWonder.ExtractHere'; Clsid = $ids.clsid.extractHere; Types = @('*') },
        @{ Id = 'ZipWonder.ExtractTo'; Clsid = $ids.clsid.extractTo; Types = @('*') },
        @{ Id = 'ZipWonder.Open'; Clsid = $ids.clsid.open; Types = @('*') },
        @{ Id = 'ZipWonder.Compress'; Clsid = $ids.clsid.compress; Types = @('*', 'Directory') }
    )
    foreach ($v in $verbs) {
        $clsid = '{' + $v.Clsid + '}'
        Set-Key "$classes\CLSID\$clsid" @{ '(default)' = 'ZipWonder' }
        Set-Key "$classes\CLSID\$clsid\InprocServer32" @{ '(default)' = $dll; 'ThreadingModel' = 'Apartment' }
        foreach ($t in $v.Types) {
            Set-Key "$classes\$t\shell\$($v.Id)" @{ 'ExplorerCommandHandler' = $clsid; 'MultiSelectModel' = 'Player' }
        }
    }
}

Write-Host '2/4 Menu contextuel'
$mode = 'ancien menu'
$build = [Environment]::OSVersion.Version.Build
if (-not $LegacyMenu -and $build -ge 19041) {
    try {
        Add-AppxPackage -Path (Join-Path $target 'ZipWonder.msix') -ExternalLocation $target
        $mode = 'nouveau menu (paquet sparse)'
    } catch {
        Write-Warning "Paquet refusé : $($_.Exception.Message)"
        Write-Warning 'Repli sur l''ancien menu. Le certificat de développement est-il approuvé ? (ADR-0007)'
    }
}
if ($mode -eq 'ancien menu') { Register-LegacyMenu }
Write-Host "   Entrées installées : $mode"

Write-Host '3/4 « Ouvrir avec »'
$progId = 'ZipWonder.Archive'
Set-Key "$classes\$progId" @{ '(default)' = 'Archive' }
Set-Key "$classes\$progId\DefaultIcon" @{ '(default)' = "`"$exe`",0" }
Set-Key "$classes\$progId\shell\open\command" @{ '(default)' = "`"$exe`" --open `"%1`"" }
Set-Key "$classes\Applications\ZipWonder.exe" @{ 'FriendlyAppName' = 'ZipWonder' }
Set-Key "$classes\Applications\ZipWonder.exe\shell\open\command" @{ '(default)' = "`"$exe`" --open `"%1`"" }
foreach ($ext in '.zip', '.tar', '.tgz', '.tbz', '.tbz2', '.gz', '.bz2') {
    Set-Key "$classes\$ext\OpenWithProgids" @{ $progId = '' }
    Set-Key "$classes\Applications\ZipWonder.exe\SupportedTypes" @{ $ext = '' }
}

Write-Host '4/4 Menu Démarrer'
$shortcut = Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk'
$shell = New-Object -ComObject WScript.Shell
$link = $shell.CreateShortcut($shortcut)
$link.TargetPath = $exe
$link.WorkingDirectory = $target
$link.IconLocation = "$exe,0"
$link.Save()

if ($RestartExplorer) {
    Stop-Process -Name explorer -Force
    Start-Process explorer.exe
} else {
    Write-Host ''
    Write-Host 'Si les entrées n''apparaissent pas, redémarrez l''Explorateur ou fermez votre session (-RestartExplorer).'
}
Write-Host "ZipWonder est installé dans $target"
