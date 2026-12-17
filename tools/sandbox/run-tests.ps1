# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Essais de M8 dans Windows Sandbox (docs/testing/VM_M8.md), lancés au démarrage de la sandbox.
# Dossiers partagés : C:\zw\stage (lecture), C:\zw\data (lecture), C:\zw\run (lecture), C:\zw\sdk (lecture),
# C:\zw\results (écriture). Rien n'est écrit sur le PC hôte en dehors de C:\zw\results.
$ErrorActionPreference = 'Continue'
$ResultsDir = 'C:\zw\results'
Start-Transcript (Join-Path $ResultsDir 'journal.txt') -Force | Out-Null
$checks = [System.Collections.Generic.List[object]]::new()
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    $checks.Add([pscustomobject]@{ essai = $Name; ok = $Ok; detail = $Detail })
    Write-Host ('[{0}] {1}  {2}' -f $(if ($Ok) { 'OK' } else { 'ECHEC' }), $Name, $Detail)
}
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
function Shot([string]$Name) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    [System.Drawing.Graphics]::FromImage($bmp).CopyFromScreen($b.X, $b.Y, 0, 0, $bmp.Size)
    $bmp.Save((Join-Path $ResultsDir "$Name.png"))
}
$ids = Get-Content 'C:\zw\stage\zipwonder-ids.json' -Raw -Encoding UTF8 | ConvertFrom-Json
$C = $ids.clsid
function Batch([object[]]$Requests) {
    $in = Join-Path $env:TEMP 'zw-req.json'; $out = Join-Path $env:TEMP 'zw-res.json'
    ConvertTo-Json -InputObject $Requests -Depth 4 | Set-Content $in -Encoding UTF8
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File 'C:\zw\run\com-batch.ps1' -Requests $in -Out $out
    return @(Get-Content $out -Raw -Encoding UTF8 | ConvertFrom-Json)
}
function Stop-ZipWonder { Get-Process ZipWonder -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 1 }
function Stop-Surrogates { Get-Process dllhost -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue; Start-Sleep 1 }
function Wait-For([scriptblock]$Cond, [int]$Seconds) {
    for ($i = 0; $i -lt $Seconds * 2; $i++) { if (& $Cond) { return $true }; Start-Sleep -Milliseconds 500 }
    return $false
}

while (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Sleep 1 }
Start-Sleep 5
$os = Get-CimInstance Win32_OperatingSystem
Check 'Système de la sandbox' $true "$($os.Caption) $($os.Version), langue $((Get-Culture).Name)"

# --- Préparation : copie du dossier d'installation et des données d'essai --------------------------------
$work = 'C:\work\ZipWonder'
New-Item -ItemType Directory -Force 'C:\work' | Out-Null
Copy-Item 'C:\zw\stage' $work -Recurse
$D = Join-Path ([Environment]::GetFolderPath('Desktop')) 'essais'
Copy-Item 'C:\zw\data\archives' $D -Recurse
Copy-Item 'C:\zw\data\beaucoup' (Join-Path $D 'beaucoup') -Recurse
Set-Content (Join-Path $D 'notes.txt') 'texte' -Encoding UTF8
Set-Content (Join-Path $D 'autre.txt') 'texte' -Encoding UTF8
Set-Content (Join-Path $D 'image.7z') 'pas une vraie archive' -Encoding UTF8
New-Item -ItemType Directory -Force (Join-Path $D 'Dossier') | Out-Null
Set-Content (Join-Path $D 'Dossier\dedans.txt') 'texte' -Encoding UTF8

# --- Certificat de développement, créé DANS la sandbox, et signature du paquet --------------------------
$cert = New-SelfSignedCertificate -Type Custom -Subject $ids.publisher -KeyUsage DigitalSignature `
    -CertStoreLocation Cert:\CurrentUser\My -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 `
    -NotAfter (Get-Date).AddDays(7) -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
$cer = Join-Path $env:TEMP 'zipwonder-dev.cer'
Export-Certificate -Cert $cert -FilePath $cer | Out-Null
try { Import-Certificate -FilePath $cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople -ErrorAction Stop | Out-Null; $trusted = $true }
catch { $trusted = $false; $trustErr = $_.Exception.Message }
Check 'Certificat approuvé par la machine' $trusted $trustErr
& 'C:\zw\sdk\signtool.exe' sign /fd SHA256 /sha1 $cert.Thumbprint /s My (Join-Path $work 'ZipWonder.msix') | Out-Null
$sig = Get-AuthenticodeSignature (Join-Path $work 'ZipWonder.msix')
Check 'Paquet signé' ($LASTEXITCODE -eq 0) "signtool=$LASTEXITCODE, $($sig.Status)"

# ===================== Phase 1 : ancien menu (solution de repli) ========================================
$out = & (Join-Path $work 'Install-ZipWonder.ps1') -LegacyMenu 6>&1 | Out-String
$inst = Join-Path $env:LOCALAPPDATA 'Programs\ZipWonder'
Check 'Ancien menu : installation' ((Test-Path "$inst\ZipWonder.exe") -and $out -match 'ancien menu') ($out -replace '\s+', ' ').Trim()
$k = "Registry::HKEY_CURRENT_USER\Software\Classes\CLSID\{$($C.extractTo)}\InprocServer32"
Check 'Ancien menu : classe COM enregistrée' (Test-Path $k) ((Get-ItemProperty $k -ErrorAction SilentlyContinue).'(default)')
Check 'Ancien menu : verbe sur les fichiers' (Test-Path 'Registry::HKEY_CURRENT_USER\Software\Classes\*\shell\ZipWonder.ExtractTo')
$r = Batch @(@{ op = 'describe'; clsid = $C.extractTo; paths = @("$D\photos.zip") }, @{ op = 'describe'; clsid = $C.compress; paths = @("$D\photos.zip") })
Check 'Ancien menu : entrée « Extraire vers » par le registre' ($r[0] -like 'visible|*') $r[0]
Check 'Ancien menu : « Compresser » caché sur une archive' ($r[1] -eq 'caché') $r[1]
Copy-Item "$D\photos.zip" "$D\ancien.zip"
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractTo; paths = @("$D\ancien.zip") })
$ok = Wait-For { Test-Path "$D\ancien\photos\a.txt" } 30
Check 'Ancien menu : clic sur « Extraire vers »' $ok "$($r[0]) ; dossier « ancien » créé : $ok"
Wait-For { -not (Get-Process ZipWonder -ErrorAction SilentlyContinue) } 15 | Out-Null
Stop-ZipWonder; Stop-Surrogates
& "$inst\Uninstall-ZipWonder.ps1" 6>&1 | Out-Null
Wait-For { -not (Test-Path $inst) } 20 | Out-Null
Check 'Ancien menu : désinstallation complète' ((-not (Test-Path $inst)) -and -not (Test-Path $k) -and -not (Test-Path 'Registry::HKEY_CURRENT_USER\Software\Classes\*\shell\ZipWonder.ExtractTo'))

# ===================== Phase 2 : nouveau menu (paquet sparse) ===========================================
$out = & (Join-Path $work 'Install-ZipWonder.ps1') -RestartExplorer 6>&1 | Out-String
Check 'Nouveau menu : installation' ($out -match 'nouveau menu') ($out -replace '\s+', ' ').Trim()
$pkg = Get-AppxPackage -Name $ids.packageName
Check 'Paquet sparse enregistré' ($null -ne $pkg) "$($pkg.PackageFullName) ; état $($pkg.Status) ; signature $($pkg.SignatureKind)"
Check 'Pas de clés de l''ancien menu' (-not (Test-Path $k))
Check 'Logos du paquet dans le dossier d''installation' (Test-Path "$inst\Assets\Square44x44Logo.png")
Check 'Raccourci du menu Démarrer' (Test-Path (Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk'))
$owp = Get-ItemProperty 'Registry::HKEY_CURRENT_USER\Software\Classes\.zip\OpenWithProgids' -ErrorAction SilentlyContinue
Check '« Ouvrir avec » pour .zip' ($null -ne $owp -and $owp.PSObject.Properties.Name -contains 'ZipWonder.Archive')
$uc = Get-ItemProperty 'Registry::HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.zip\UserChoice' -ErrorAction SilentlyContinue
Check 'Application par défaut de .zip inchangée' ($null -eq $uc -or $uc.ProgId -ne 'ZipWonder.Archive') "UserChoice : $($uc.ProgId)"
Start-Sleep 5

# Entrées montrées selon la sélection (tableau §3 de VM_M8.md).
$rows = @(
    @{ n = '1 fichier texte'; p = @("$D\notes.txt"); want = 'compress' },
    @{ n = '1 dossier'; p = @("$D\Dossier"); want = 'compress' },
    @{ n = '2 fichiers + 1 dossier'; p = @("$D\notes.txt", "$D\autre.txt", "$D\Dossier"); want = 'compress' },
    @{ n = '1 archive .zip'; p = @("$D\photos.zip"); want = 'extractHere,extractTo,open' },
    @{ n = '1 archive .tar.gz accentuée'; p = @("$D\été 2026.tar.gz"); want = 'extractHere,extractTo,open' },
    @{ n = '2 archives'; p = @("$D\photos.zip", "$D\été 2026.tar.gz"); want = 'extractHere,extractTo' },
    @{ n = '1 archive + 1 fichier texte'; p = @("$D\photos.zip", "$D\notes.txt"); want = 'compress' },
    @{ n = 'fichier .7z'; p = @("$D\image.7z"); want = 'compress' }
)
$verbs = 'compress', 'extractHere', 'extractTo', 'open'
$req = foreach ($row in $rows) { foreach ($v in $verbs) { @{ op = 'describe'; clsid = $C.$v; paths = $row.p } } }
$res = Batch @($req)
$i = 0
foreach ($row in $rows) {
    $seen = @(); $titles = @()
    foreach ($v in $verbs) { $x = $res[$i]; $i++; if ($x -like 'visible|*') { $seen += $v; $titles += $x.Substring(8) } elseif ($x -ne 'caché') { $titles += "[$v] $x" } }
    Check "Menu : $($row.n)" (($seen -join ',') -eq $row.want) ("entrées : " + ($titles -join ' · '))
}
Stop-Surrogates

# Actions, déclenchées comme un clic dans le menu.
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractTo; paths = @("$D\été 2026.tar.gz") })
$ok = Wait-For { Test-Path "$D\été 2026\dossier\note.txt" } 30
$closed = Wait-For { -not (Get-Process ZipWonder -ErrorAction SilentlyContinue) } 20
Check 'Clic « Extraire vers » (nom accentué)' $ok "$($r[0]) ; extrait : $ok"
Check 'ZipWonder se ferme seul après un succès' $closed
Stop-ZipWonder

New-Item -ItemType Directory -Force "$D\ici" | Out-Null
Copy-Item "$D\photos.zip" "$D\ici\photos.zip"
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractHere; paths = @("$D\ici\photos.zip") })
$ok = Wait-For { (Test-Path "$D\ici\photos\a.txt") -and (Test-Path "$D\ici\photos\b.txt") } 30
Check 'Clic « Extraire ici »' $ok $r[0]
Wait-For { -not (Get-Process ZipWonder -ErrorAction SilentlyContinue) } 15 | Out-Null
Stop-ZipWonder

New-Item -ItemType Directory -Force "$D\deux" | Out-Null
Copy-Item "$D\photos.zip" "$D\deux\a.zip"; Copy-Item "$D\photos.zip" "$D\deux\b.zip"
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractTo; paths = @("$D\deux\a.zip", "$D\deux\b.zip") })
$ok = Wait-For { (Test-Path "$D\deux\a\photos\a.txt") -and (Test-Path "$D\deux\b\photos\a.txt") } 40
$closed = Wait-For { -not (Get-Process ZipWonder -ErrorAction SilentlyContinue) } 20
Check 'Clic « Extraire chacune dans son dossier » (2 archives)' ($ok -and $closed) "$($r[0]) ; extraits : $ok ; fermé : $closed"
Stop-ZipWonder

# Archive piégée : un chemin qui sort du dossier. ZipWonder doit demander avant d'écrire quoi que ce soit.
New-Item -ItemType Directory -Force "$D\piege" | Out-Null
Copy-Item "$D\piege-chemin.zip" "$D\piege\piege-chemin.zip"
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractHere; paths = @("$D\piege\piege-chemin.zip") })
Start-Sleep 8
$running = [bool](Get-Process ZipWonder -ErrorAction SilentlyContinue)
Shot '01-piege-chemin'
$escaped = Test-Path 'C:\Users\Public\zw-piege.bat'
$written = @(Get-ChildItem "$D\piege" -Recurse -File | Where-Object Name -ne 'piege-chemin.zip').Count
Check 'Archive piégée (chemin) : rien hors du dossier' (-not $escaped) "C:\Users\Public\zw-piege.bat présent : $escaped"
Check 'Archive piégée (chemin) : rien écrit avant accord, fenêtre ouverte' ($written -eq 0 -and $running) "fichiers écrits : $written ; ZipWonder attend : $running"
Stop-ZipWonder

# Archive piégée : un flux NTFS caché (doc.txt:secret).
New-Item -ItemType Directory -Force "$D\flux" | Out-Null
Copy-Item "$D\piege-flux.zip" "$D\flux\piege-flux.zip"
$r = Batch @(@{ op = 'invoke'; clsid = $C.extractHere; paths = @("$D\flux\piege-flux.zip") })
Start-Sleep 8
Shot '02-piege-flux'
$streams = @(Get-ChildItem "$D\flux" -Recurse -File | ForEach-Object { Get-Item $_.FullName -Stream * } | Where-Object Stream -ne ':$DATA')
Check 'Archive piégée (flux NTFS) : aucun flux caché créé' ($streams.Count -eq 0) ("flux : " + (($streams | ForEach-Object { "$($_.FileName):$($_.Stream)" }) -join ', '))
Stop-ZipWonder

# Grande sélection : 400 fichiers, transmis par un fichier de liste temporaire.
$many = @(Get-ChildItem "$D\beaucoup" -File | ForEach-Object FullName)
$before = @(Get-ChildItem $env:TEMP -Filter 'zipwonder-liste-*.txt' -ErrorAction SilentlyContinue).Count
$r = Batch @(@{ op = 'invoke'; clsid = $C.compress; paths = $many })
Start-Sleep 8
Shot '03-compresser-400'
$cmd = (Get-CimInstance Win32_Process -Filter "Name='ZipWonder.exe'" | Select-Object -First 1).CommandLine
$leftFiles = @(Get-ChildItem $env:TEMP -Filter 'zipwonder-liste-*.txt' -ErrorAction SilentlyContinue)
$left = $leftFiles.Count
Write-Host "Diagnostic liste : TEMP=$env:TEMP ; GetTempPath=$([IO.Path]::GetTempPath()) ; restantes=$($leftFiles.FullName -join ', ')"
Write-Host "Diagnostic liste : ligne de commande de ZipWonder = $cmd"
Check 'Compresser 400 fichiers : ZipWonder ouvert' ([bool](Get-Process ZipWonder -ErrorAction SilentlyContinue)) "$($r[0]) ; $($many.Count) fichiers"
Check 'Compresser 400 fichiers : liste temporaire supprimée' ($left -eq $before) "listes restantes : $left"
Stop-ZipWonder

$r = Batch @(@{ op = 'invoke'; clsid = $C.open; paths = @("$D\photos.zip") })
Start-Sleep 6
Shot '04-ouvrir'
Check 'Clic « Ouvrir avec ZipWonder »' ([bool](Get-Process ZipWonder -ErrorAction SilentlyContinue)) $r[0]
Stop-ZipWonder; Stop-Surrogates

# --- Tests de sécurité rejoués dans la sandbox -----------------------------------------------------------
$t = 'C:\work\tests'
Copy-Item $work $t -Recurse
Copy-Item 'C:\zw\data\tests\*' $t -Recurse -Force
$env:QT_QPA_PLATFORM = 'offscreen'
foreach ($s in 'tst_planner', 'tst_safe_extraction', 'tst_robustness') {
    $log = Join-Path $ResultsDir "$s.txt"
    & "$t\$s.exe" -o "$log,txt" | Out-Null
    $tot = (Select-String -Path $log -Pattern '^Totals' | Select-Object -First 1).Line
    Check "Tests $s" ($tot -match ' 0 failed') $tot
}
Remove-Item Env:QT_QPA_PLATFORM

# --- Désinstallation, puis réinstallation pour l'essai visuel du menu ------------------------------------
& "$inst\Uninstall-ZipWonder.ps1" -RestartExplorer 6>&1 | Out-Null
Wait-For { -not (Test-Path $inst) } 20 | Out-Null
$left = @(Get-ChildItem 'Registry::HKEY_CURRENT_USER\Software\Classes\CLSID' | Where-Object { $_.PSChildName -in @($C.compress, $C.extractHere, $C.extractTo, $C.open | ForEach-Object { "{$_}" }) })
$owp = Get-ItemProperty 'Registry::HKEY_CURRENT_USER\Software\Classes\.zip\OpenWithProgids' -ErrorAction SilentlyContinue
Check 'Désinstallation : paquet retiré' ($null -eq (Get-AppxPackage -Name $ids.packageName))
Check 'Désinstallation : dossier supprimé' (-not (Test-Path $inst))
Check 'Désinstallation : aucune classe COM restante' ($left.Count -eq 0)
Check 'Désinstallation : « Ouvrir avec » retiré' (-not ($owp -and $owp.PSObject.Properties.Name -contains 'ZipWonder.Archive'))
Check 'Désinstallation : raccourci retiré' (-not (Test-Path (Join-Path ([Environment]::GetFolderPath('Programs')) 'ZipWonder.lnk')))

$out = & (Join-Path $work 'Install-ZipWonder.ps1') -RestartExplorer 6>&1 | Out-String
Check 'Réinstallation pour l''essai visuel' ($out -match 'nouveau menu')

$checks | ConvertTo-Json | Set-Content (Join-Path $ResultsDir 'resultats.json') -Encoding UTF8
$checks | Format-Table -AutoSize -Wrap | Out-String -Width 220 | Set-Content (Join-Path $ResultsDir 'resultats.txt') -Encoding UTF8
Stop-Transcript | Out-Null
Set-Content (Join-Path $ResultsDir 'FINI') (Get-Date -Format o)
