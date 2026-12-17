# SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
# Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#
# Lance une série d'appels IExplorerCommand dans un processus à part (la DLL chargée ici est libérée
# quand il se termine, ce qui permet ensuite la désinstallation).
param([string]$Requests, [string]$Out)
$ErrorActionPreference = 'Stop'
Add-Type -Path 'C:\zw\run\ZwCom.cs'
$req = Get-Content $Requests -Raw -Encoding UTF8 | ConvertFrom-Json
$res = @(foreach ($r in $req) {
    try {
        if ($r.op -eq 'describe') { [ZwCom]::Describe($r.clsid, [string[]]$r.paths) }
        else { 'hr=' + [ZwCom]::Invoke($r.clsid, [string[]]$r.paths) }
    } catch { 'erreur: ' + $_.Exception.Message }
})
ConvertTo-Json -InputObject $res | Set-Content $Out -Encoding UTF8
