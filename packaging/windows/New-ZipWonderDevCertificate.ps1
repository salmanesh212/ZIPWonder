# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Crée le certificat AUTO-SIGNÉ de développement qui signe le paquet sparse de ZipWonder (ADR-0007).
# - Le certificat et sa clé privée restent dans le magasin Windows de l'utilisateur (Cert:\CurrentUser\My) :
#   aucun fichier .pfx n'est créé, rien n'entre dans le dépôt.
# - Seule la partie publique (.cer) est exportée, dans %USERPROFILE%\.zipwonder-tools\signing\.
# - -Trust ajoute ce .cer aux « Personnes autorisées » de la MACHINE (Cert:\LocalMachine\TrustedPeople) :
#   Windows ne vérifie la signature d'un paquet MSIX qu'avec ce magasin, pas avec celui de l'utilisateur.
#   Il faut donc une console PowerShell ouverte en administrateur. À faire UNIQUEMENT dans la VM de test.
#
# Usage : .\packaging\windows\New-ZipWonderDevCertificate.ps1 [-Preset msvc-release] [-Trust]
param(
    [string]$Preset = 'msvc-release',
    [switch]$Trust
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$ids = Get-Content (Join-Path $root "build\$Preset\zipwonder-ids.json") -Raw -Encoding UTF8 | ConvertFrom-Json
$subject = $ids.publisher

$cert = Get-ChildItem Cert:\CurrentUser\My | Where-Object { $_.Subject -eq $subject -and $_.NotAfter -gt (Get-Date) -and $_.HasPrivateKey } |
    Sort-Object NotAfter -Descending | Select-Object -First 1
if ($cert) {
    Write-Host "Certificat déjà présent : $($cert.Thumbprint) (valable jusqu'au $($cert.NotAfter.ToString('d')))"
} else {
    # Usage étendu 1.3.6.1.5.5.7.3.3 = signature de code ; contraintes de base vides = pas une autorité.
    $cert = New-SelfSignedCertificate -Type Custom -Subject $subject -KeyUsage DigitalSignature `
        -FriendlyName 'ZipWonder — développement (ADR-0007)' -CertStoreLocation Cert:\CurrentUser\My `
        -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 -NotAfter (Get-Date).AddYears(1) `
        -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
    Write-Host "Certificat créé : $($cert.Thumbprint)"
}

$dir = Join-Path $env:USERPROFILE '.zipwonder-tools\signing'
New-Item -ItemType Directory -Force $dir | Out-Null
$cer = Join-Path $dir 'zipwonder-dev.cer'
Export-Certificate -Cert $cert -FilePath $cer -Force | Out-Null
Write-Host "Partie publique exportée : $cer"

if ($Trust) {
    $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
        [Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) {
        throw "-Trust demande une console PowerShell ouverte en administrateur (magasin de la machine)."
    }
    Import-Certificate -FilePath $cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople | Out-Null
    Write-Host 'Certificat ajouté aux « Personnes autorisées » de la machine.'
    Write-Host "Pour le retirer : Get-ChildItem Cert:\LocalMachine\TrustedPeople | Where-Object Thumbprint -eq '$($cert.Thumbprint)' | Remove-Item"
} else {
    Write-Host 'Non approuvé sur cette machine. Dans la VM de test, relancez avec -Trust (en administrateur).'
}
