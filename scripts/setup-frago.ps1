# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Installe ZipWonder dans le profil Windows courant (à lancer depuis la session « frago »),
# prépare vcpkg, crée le dépôt Git local et, si -GitHub est donné, le dépôt GitHub PRIVÉ.
#
# Usage (PowerShell, session frago) :
#   powershell -ExecutionPolicy Bypass -File C:\ZipWonder-transfer\zipwonder-m7\scripts\setup-frago.ps1
#   ... -GitHub            # crée aussi le dépôt privé « zipwonder » sur GitHub et pousse
param(
    [string]$Destination = (Join-Path $env:USERPROFILE 'zipwonder'),
    [switch]$GitHub,
    [string]$RepoName = 'zipwonder'
)
$ErrorActionPreference = 'Stop'
$source = Split-Path -Parent $PSScriptRoot

# 1. Copie du projet (refuse d'écraser un dossier existant).
if (Test-Path $Destination) { throw "Le dossier $Destination existe déjà : rien n'a été copié." }
Write-Host "1/4 Copie de $source vers $Destination"
robocopy $source $Destination /E /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw "Échec de la copie (robocopy $LASTEXITCODE)" }

# 2. vcpkg dans le profil courant (là où scripts\build.ps1 le cherche).
$vcpkg = Join-Path $env:USERPROFILE '.zipwonder-tools\vcpkg'
if (-not (Test-Path "$vcpkg\vcpkg.exe")) {
    Write-Host "2/4 Installation de vcpkg dans $vcpkg"
    git clone https://github.com/microsoft/vcpkg.git $vcpkg
    & "$vcpkg\bootstrap-vcpkg.bat" -disableMetrics
} else { Write-Host "2/4 vcpkg déjà présent" }

# 3. Dépôt Git local, branche main, premier commit.
Set-Location $Destination
Write-Host "3/4 Dépôt Git local"
if (-not (git config --global user.name) -or -not (git config --global user.email)) {
    Write-Host "Git ne connaît pas encore votre nom ou votre e-mail. Exemple :"
    Write-Host '  git config --global user.name "Votre Nom"'
    Write-Host '  git config --global user.email "adresse@exemple.com"   (ou l''adresse noreply de GitHub)'
    throw "Configurez Git puis relancez (supprimez d'abord $Destination)."
}
git init -b main
git add -A
git status --short | Select-Object -First 20
git diff --staged --check
git commit -m "chore: import initial de ZipWonder (jalons M4 à M7)"

# 4. Dépôt GitHub privé (seulement avec -GitHub).
if ($GitHub) {
    Write-Host "4/4 Création du dépôt GitHub privé $RepoName"
    gh auth status
    if ($LASTEXITCODE -ne 0) { gh auth login }
    gh repo create $RepoName --private --source . --remote origin --push
} else {
    Write-Host "4/4 GitHub ignoré (relancez avec -GitHub, ou : gh repo create $RepoName --private --source . --push)"
}

Write-Host ""
Write-Host "Terminé. Pour compiler et tester : cd $Destination ; .\scripts\build.ps1 -Preset msvc-debug"
