# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Essais de non-régression de l'intégration Windows (M8, M10) dans Windows Sandbox : installation, vrai
# paquet sparse signé DANS la sandbox, menu contextuel appelé par COM, archives piégées, tests de sécurité
# rejoués, désinstallation. Rien n'est installé sur ce PC ; tout disparaît à la fermeture de la sandbox.
#
# Prérequis : fonctionnalité Windows « Bac à sable Windows » activée, Python 3, SDK Windows, et un dossier
# d'installation préparé : .\packaging\windows\Build-ZipWonderPackage.ps1 -Preset msvc-release -NoSign
#
# Avec -Setup : essaie plutôt l'installateur setup.exe (Build-ZipWonderPackage.ps1 -NoSign -Setup).
#
# Usage : .\tools\sandbox\Start-SandboxTests.ps1 [-Preset msvc-release] [-TimeoutMinutes 20] [-Setup]
param(
    [string]$Preset = 'msvc-release',
    [int]$TimeoutMinutes = 20,
    [switch]$Setup
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$build = Join-Path $root "build\$Preset"
$stage = Join-Path $build 'stage\ZipWonder'
$work = Join-Path $root 'build\sandbox'
if (-not $env:QT_ROOT_DIR) { $env:QT_ROOT_DIR = 'C:\Qt\6.10.3\msvc2022_64' }

if (-not (Test-Path "$env:SystemRoot\System32\WindowsSandbox.exe")) {
    throw 'Windows Sandbox n''est pas activé (Fonctionnalités de Windows > Bac à sable Windows).'
}
if (Get-Process WindowsSandbox -ErrorAction SilentlyContinue) { throw 'Une sandbox est déjà ouverte : fermez-la d''abord.' }
if (-not (Test-Path (Join-Path $stage 'ZipWonder.msix'))) {
    throw "Dossier d'installation absent : lancez Build-ZipWonderPackage.ps1 -Preset $Preset -NoSign."
}
$setupDir = Join-Path $build 'setup'
if ($Setup -and -not (Get-ChildItem $setupDir -Filter 'ZipWonder-*-setup.exe' -ErrorAction SilentlyContinue)) {
    throw "setup.exe absent : lancez Build-ZipWonderPackage.ps1 -Preset $Preset -NoSign -Setup."
}
$script = if ($Setup) { 'run-setup-test.ps1' } else { 'run-tests.ps1' }
$kits = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin'
$sdk = Get-ChildItem $kits -Directory | Where-Object { Test-Path (Join-Path $_.FullName 'x64\signtool.exe') } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $sdk) { throw 'signtool.exe introuvable : installez le SDK Windows.' }

Write-Host "1/4 Dossier de travail : $work"
if (Test-Path $work) { Remove-Item -Recurse -Force $work }
$data = New-Item -ItemType Directory -Force (Join-Path $work 'data')
$run = New-Item -ItemType Directory -Force (Join-Path $work 'run')
$results = New-Item -ItemType Directory -Force (Join-Path $work 'results')
Copy-Item (Join-Path $PSScriptRoot $script), (Join-Path $PSScriptRoot 'com-batch.ps1'), (Join-Path $PSScriptRoot 'ZwCom.cs') $run

Write-Host '2/4 Données d''essai (dont deux archives piégées, jamais versionnées)'
& python -I (Join-Path $PSScriptRoot 'make_data.py') $data.FullName
if ($LASTEXITCODE) { throw "make_data.py a échoué ($LASTEXITCODE)" }
$tests = New-Item -ItemType Directory -Force (Join-Path $data 'tests\platforms')
foreach ($t in 'tst_planner', 'tst_safe_extraction', 'tst_robustness') {
    Copy-Item (Join-Path $build "$t.exe") (Join-Path $data 'tests')
}
Copy-Item (Join-Path $env:QT_ROOT_DIR 'bin\Qt6Test.dll') (Join-Path $data 'tests')
Copy-Item (Join-Path $env:QT_ROOT_DIR 'plugins\platforms\qoffscreen.dll') $tests

Write-Host '3/4 Lancement de la sandbox (réseau coupé, presse-papiers coupé)'
function Map([string]$host_, [string]$box, [bool]$ro) {
    "    <MappedFolder><HostFolder>$host_</HostFolder><SandboxFolder>$box</SandboxFolder><ReadOnly>$($ro.ToString().ToLower())</ReadOnly></MappedFolder>"
}
$wsb = @(
    '<Configuration>'
    '  <Networking>Disable</Networking>'
    '  <vGPU>Enable</vGPU>'
    '  <ClipboardRedirection>Disable</ClipboardRedirection>'
    '  <PrinterRedirection>Disable</PrinterRedirection>'
    '  <MappedFolders>'
    (Map $stage 'C:\zw\stage' $true)
    (Map $data.FullName 'C:\zw\data' $true)
    (Map $run.FullName 'C:\zw\run' $true)
    (Map (Join-Path $sdk.FullName 'x64') 'C:\zw\sdk' $true)
    (Map $results.FullName 'C:\zw\results' $false)
    $(if ($Setup) { Map $setupDir 'C:\zw\setup' $true })
    '  </MappedFolders>'
    "  <LogonCommand><Command>powershell.exe -NoProfile -ExecutionPolicy Bypass -File C:\zw\run\$script</Command></LogonCommand>"
    '</Configuration>'
) -join "`r`n"
$wsbFile = Join-Path $work 'zipwonder-essais.wsb'
Set-Content -Path $wsbFile -Value $wsb -Encoding UTF8
Start-Process $wsbFile

Write-Host "4/4 Attente des résultats (au plus $TimeoutMinutes min)"
$deadline = (Get-Date).AddMinutes($TimeoutMinutes)
while (-not (Test-Path (Join-Path $results 'FINI'))) {
    if ((Get-Date) -gt $deadline) { throw "Pas de résultat après $TimeoutMinutes min : voir $results\journal.txt" }
    Start-Sleep 5
}
$checks = Get-Content (Join-Path $results 'resultats.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$failed = @($checks | Where-Object { -not $_.ok })
Write-Host ''
Write-Host ("{0} essais, {1} réussis, {2} échoués. Détail : {3}" -f $checks.Count, ($checks.Count - $failed.Count), $failed.Count, (Join-Path $results 'resultats.txt'))
foreach ($f in $failed) { Write-Host "  ÉCHEC : $($f.essai)  $($f.detail)" }
Write-Host 'La sandbox reste ouverte pour un essai visuel ; la fermer efface tout.'
exit $failed.Count
