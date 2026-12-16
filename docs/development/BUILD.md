# Compiler ZipWonder

## Prérequis (Windows 11)

| Outil | Version testée | Rôle |
|---|---|---|
| Visual Studio Build Tools 2022, charge « C++ » | MSVC 14.44, SDK Windows 10.0.26100 | Compilateur, éditeur de liens |
| CMake | 4.3.2 (3.24 minimum) | Génère les fichiers de compilation |
| Ninja | celui fourni avec Visual Studio | Lance la compilation en parallèle |
| Qt | 6.10.3, `msvc2022_64` | Interface et bibliothèque de base |
| vcpkg | commit `912a0edc` (figé dans `vcpkg.json`) | Télécharge et compile zlib, bzip2 et minizip-ng |

Qt a été installé avec **aqtinstall**, un outil libre (MIT) qui télécharge les binaires officiels de Qt
depuis `download.qt.io` et vérifie leurs sommes de contrôle :

```powershell
python -m venv $env:USERPROFILE\.zipwonder-tools\aqt-venv
& $env:USERPROFILE\.zipwonder-tools\aqt-venv\Scripts\python.exe -m pip install aqtinstall
& $env:USERPROFILE\.zipwonder-tools\aqt-venv\Scripts\aqt.exe install-qt windows desktop 6.10.3 win64_msvc2022_64 --outputdir C:\Qt
```

Qt 6.11 et 6.12 n'ont pas pu être installés : leurs sommes de contrôle étaient introuvables sur le serveur
le 14 décembre 2026. Nous n'avons pas contourné cette vérification.

### vcpkg (bibliothèques C)

**vcpkg** est le gestionnaire de bibliothèques C/C++ de Microsoft (licence MIT). Il lit `vcpkg.json`, télécharge
les sources de zlib, bzip2 et minizip-ng, vérifie leurs sommes de contrôle et les compile avec le même
compilateur que ZipWonder. Le « triplet » `x64-windows-static-md` signifie : 64 bits, bibliothèques intégrées
dans l'exécutable (statiques), avec la bibliothèque d'exécution C++ partagée de Windows, comme Qt.

```powershell
git clone https://github.com/microsoft/vcpkg $env:USERPROFILE\.zipwonder-tools\vcpkg
git -C $env:USERPROFILE\.zipwonder-tools\vcpkg checkout 912a0edc0f3735364dbb855ee0eb6b69418fdf5f
& $env:USERPROFILE\.zipwonder-tools\vcpkg\bootstrap-vcpkg.bat -disableMetrics
```

`build.ps1` utilise ce dossier par défaut, ou la variable `VCPKG_ROOT`. La première configuration compile les
bibliothèques (quelques minutes), ensuite elles sont réutilisées. Après un changement de `vcpkg.json` :
`.\scripts\build.ps1 -Fresh`.

## Compiler et tester

```powershell
.\scripts\build.ps1                       # msvc-debug : configure, compile, lance les tests
.\scripts\build.ps1 -Preset msvc-release  # version optimisée
.\scripts\build.ps1 -Preset msvc-asan     # avec AddressSanitizer (détecte les accès mémoire invalides)
```

Le script ouvre automatiquement l'environnement du compilateur MSVC. Les résultats sont dans
`build/<preset>/`. Le programme s'appelle `ZipWonder.exe`.

Pour lancer l'application sans l'installer, Qt doit être dans le `PATH` :

```powershell
$env:PATH = "C:\Qt\6.10.3\msvc2022_64\bin;$env:PATH"; .\build\msvc-release\ZipWonder.exe
```

Le déploiement autonome (`windeployqt`, installateur MSIX) arrive au jalon M8.

## Traductions

Les textes sont écrits en français dans le QML (`qsTr`). Les fichiers `src/ui/i18n/zipwonder_*.ts` se
mettent à jour avec :

```powershell
cmake --build build/msvc-debug --target update_translations
```

Ils sont compilés en `.qm` et embarqués dans l'exécutable à chaque compilation.

## Captures d'écran de l'interface

`zw_screens.exe` (non lancé par ctest) crée des archives d'exemple dans un dossier temporaire, ouvre la
vraie fenêtre et enregistre 11 captures par thème et par langue :

```powershell
$env:PATH = "C:\Qt\6.10.3\msvc2022_64\bin;$env:PATH"; .\build\msvc-debug\zw_screens.exe design\screenshots\m7 fr en ar
```

## Linux

Les préréglages `linux-debug` et `linux-asan` existent, et la CI les utilise. Ils n'ont pas encore été
exécutés sur une vraie machine Linux (jalon M9).

## Journaux

- Windows : `%LOCALAPPDATA%\ZipWonder\ZipWonder\logs\zipwonder.log`, encodé en UTF-8. Le journal tourne à
  1 Mo et garde 3 anciens fichiers.
- Plus de détail pour une partie du programme : `$env:QT_LOGGING_RULES = "zw.core.debug=true"`.
