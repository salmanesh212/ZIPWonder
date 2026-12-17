# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Essai de l'installateur setup.exe (M10) dans Windows Sandbox, lancé par Start-SandboxTests.ps1 -Setup.
# Dossiers partagés : C:\zw\setup (lecture), C:\zw\data (lecture), C:\zw\run (lecture), C:\zw\results (écriture).
# Installation silencieuse, vérifications, puis désinstallation par le désinstallateur d'Inno Setup.
$ErrorActionPreference = 'Continue'
$ResultsDir = 'C:\zw\results'
Start-Transcript (Join-Path $ResultsDir 'journal.txt') -Force | Out-Null
$checks = [System.Collections.Generic.List[object]]::new()
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    $checks.Add([pscustomobject]@{ essai = $Name; ok = $Ok; detail = $Detail })
    Write-Host ('[{0}] {1}  {2}' -f $(if ($Ok) { 'OK' } else { 'ECHEC' }), $Name, $Detail)
}
function Wait-For([scriptblock]$Cond, [int]$Seconds) {
    for ($i = 0; $i -lt $Seconds * 2; $i++) { if (& $Cond) { return $true }; Start-Sleep -Milliseconds 500 }
    return $false
}
function Batch([object[]]$Requests) {
    $in = Join-Path $env:TEMP 'zw-req.json'; $out = Join-Path $env:TEMP 'zw-res.json'
    ConvertTo-Json -InputObject $Requests -Depth 4 | Set-Content $in -Encoding UTF8
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File 'C:\zw\run\com-batch.ps1' -Requests $in -Out $out
    return @(Get-Content $out -Raw -Encoding UTF8 | ConvertFrom-Json)
}

while (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Sleep 1 }
Start-Sleep 5
$os = Get-CimInstance Win32_OperatingSystem
Check 'Système de la sandbox' $true "$($os.Caption) $($os.Version), langue $((Get-Culture).Name)"

$D = Join-Path ([Environment]::GetFolderPath('Desktop')) 'essais'
Copy-Item 'C:\zw\data\archives' $D -Recurse
$setup = Get-ChildItem 'C:\zw\setup' -Filter 'ZipWonder-*-setup.exe' | Select-Object -First 1
$inst = Join-Path $env:LOCALAPPDATA 'Programs\ZipWonder'
$uninstallKey = 'Registry::HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Uninstall\{E60C39F2-ED80-40A8-8B50-31581AC2D3B9}_is1'

# --- Installation silencieuse, sans droits d'administrateur ---------------------------------------------
$p = Start-Process $setup.FullName -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/LOG=$ResultsDir\setup-install.log" -PassThru -Wait
Check 'setup.exe : installation silencieuse' ($p.ExitCode -eq 0) "$($setup.Name), code $($p.ExitCode)"
Check 'Programme installé' (Test-Path "$inst\ZipWonder.exe") $inst
$u = Get-ItemProperty $uninstallKey -ErrorAction SilentlyContinue
Check 'Entrée dans « Applications installées »' ($null -ne $u) "$($u.DisplayName) $($u.DisplayVersion) ; $($u.Publisher)"
$ids = Get-Content "$inst\zipwonder-ids.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$C = $ids.clsid
# Paquet non signé par un certificat approuvé : l'installation doit se replier sur l'ancien menu.
Check 'Paquet sparse non installé (pas de signature reconnue)' ($null -eq (Get-AppxPackage -Name $ids.packageName))
$k = "Registry::HKEY_CURRENT_USER\Software\Classes\CLSID\{$($C.extractTo)}\InprocServer32"
Check 'Repli : ancien menu enregistré' (Test-Path $k) ((Get-ItemProperty $k -ErrorAction SilentlyContinue).'(default)')
$owp = Get-ItemProperty 'Registry::HKEY_CURRENT_USER\Software\Classes\.zip\OpenWithProgids' -ErrorAction SilentlyContinue
Check '« Ouvrir avec » pour .zip' ($null -ne $owp -and $owp.PSObject.Properties.Name -contains 'ZipWonder.Archive')
Check 'Raccourci du menu Démarrer' (Test-Path (Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk'))

$r = Batch @(@{ op = 'describe'; clsid = $C.extractTo; paths = @("$D\photos.zip") })
Check 'Menu : « Extraire vers » proposé sur une archive' ($r[0] -like 'visible|*') $r[0]
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractTo; paths = @("$D\été 2026.tar.gz") })
$ok = Wait-For { Test-Path "$D\été 2026\dossier\note.txt" } 30
Check 'Clic « Extraire vers » (nom accentué)' $ok "$($r[0]) ; extrait : $ok"
Wait-For { -not (Get-Process ZipWonder -ErrorAction SilentlyContinue) } 20 | Out-Null
Get-Process ZipWonder -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process dllhost -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
Start-Sleep 2

# --- Désinstallation par le désinstallateur d'Inno Setup -------------------------------------------------
$unins = Join-Path $inst 'unins000.exe'
Check 'Désinstallateur présent' (Test-Path $unins)
$p = Start-Process $unins -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -PassThru -Wait
# Le désinstallateur se recopie dans le dossier temporaire et rend la main avant d'avoir fini.
$gone = Wait-For { -not (Test-Path "$inst\ZipWonder.exe") -and -not (Get-ItemProperty $uninstallKey -ErrorAction SilentlyContinue) } 60
Check 'Désinstallation : programme et entrée retirés' $gone "code $($p.ExitCode)"
$left = @(Get-ChildItem $inst -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object Name)
Check 'Désinstallation : dossier vide ou supprimé' ($left.Count -eq 0) ("restants : " + ($left -join ', '))
Check 'Désinstallation : ancien menu retiré' (-not (Test-Path $k))
$owp = Get-ItemProperty 'Registry::HKEY_CURRENT_USER\Software\Classes\.zip\OpenWithProgids' -ErrorAction SilentlyContinue
Check 'Désinstallation : « Ouvrir avec » retiré' (-not ($owp -and $owp.PSObject.Properties.Name -contains 'ZipWonder.Archive'))
Check 'Désinstallation : raccourci retiré' (-not (Test-Path (Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk')))

# Réinstallation, pour un essai à la main dans la sandbox.
$p = Start-Process $setup.FullName -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -PassThru -Wait
Check 'Réinstallation pour l''essai visuel' ($p.ExitCode -eq 0)

$checks | ConvertTo-Json | Set-Content (Join-Path $ResultsDir 'resultats.json') -Encoding UTF8
$checks | Format-Table -AutoSize -Wrap | Out-String -Width 220 | Set-Content (Join-Path $ResultsDir 'resultats.txt') -Encoding UTF8
Stop-Transcript | Out-Null
Set-Content (Join-Path $ResultsDir 'FINI') (Get-Date -Format o)
