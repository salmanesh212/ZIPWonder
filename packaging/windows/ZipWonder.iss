; SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
; Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
;
; Installateur grand public de ZipWonder (M10, ADR-0009, proposé) : setup.exe produit par Inno Setup 6
; (licence d'Inno Setup : permissive, pas de GPL). Installation pour l'utilisateur courant, sans droits
; d'administrateur, dans %LOCALAPPDATA%\Programs\ZipWonder, avec une entrée dans « Applications installées ».
;
; Le contenu est le dossier préparé par Build-ZipWonderPackage.ps1. Après la copie, Install-ZipWonder.ps1
; -InPlace enregistre le menu contextuel (nouveau menu si le paquet est signé par un certificat approuvé,
; sinon ancien menu), « Ouvrir avec » et le raccourci. À la désinstallation, Uninstall-ZipWonder.ps1
; -KeepFiles retire ces entrées avant que l'installateur supprime les fichiers.
;
; Compilé par Build-ZipWonderPackage.ps1 -Setup, qui passe /DAppVersion, /DStageDir et /DOutputDir.

#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef StageDir
  #error "StageDir manquant : utilisez Build-ZipWonderPackage.ps1 -Setup"
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif

[Setup]
; Identifiant fixe de ZipWonder pour Windows : ne jamais le changer, sinon les mises à jour s'installent à côté.
AppId={{E60C39F2-ED80-40A8-8B50-31581AC2D3B9}
AppName=ZipWonder
AppVersion={#AppVersion}
AppVerName=ZipWonder {#AppVersion}
AppPublisher=Mohamed Salmane SHAME
AppCopyright=Copyright (c) 2026 Mohamed Salmane SHAME
VersionInfoVersion={#AppVersion}
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=
DefaultDirName={localappdata}\Programs\ZipWonder
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir={#OutputDir}
OutputBaseFilename=ZipWonder-{#AppVersion}-setup
SetupIconFile={#SourcePath}..\..\assets\icons\zipwonder.ico
UninstallDisplayIcon={app}\ZipWonder.exe
UninstallDisplayName=ZipWonder
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
; Pas de page de licence tant que la licence de ZipWonder n'est pas fixée (ADR-0005) ; les licences des
; composants tiers sont installées dans {app}\licenses.

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#StageDir}\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion; Excludes: "ZipWonderShell.dll"
; La DLL du menu peut être chargée par l'Explorateur : si elle est occupée, elle est remplacée ou
; supprimée au prochain démarrage de session.
Source: "{#StageDir}\ZipWonderShell.dll"; DestDir: "{app}"; Flags: ignoreversion restartreplace uninsrestartdelete

[Run]
Filename: "powershell.exe"; \
  Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\Install-ZipWonder.ps1"" -InPlace"; \
  Flags: runhidden waituntilterminated; StatusMsg: "Enregistrement du menu contextuel..."
Filename: "{app}\ZipWonder.exe"; Description: "{cm:LaunchProgram,ZipWonder}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "powershell.exe"; \
  Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\Uninstall-ZipWonder.ps1"" -KeepFiles"; \
  Flags: runhidden waituntilterminated; RunOnceId: "ZipWonderUnregister"
