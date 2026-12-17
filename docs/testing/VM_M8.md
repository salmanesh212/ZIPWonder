# Essais de M8 dans la VM Windows 11

But : vérifier dans une machine virtuelle **isolée** ce qui ne peut pas l'être sur le poste de développement.
Il s'agit du vrai menu contextuel, de l'installation, de la désinstallation, du lecteur d'écran (Narrateur)
et des archives piégées, toutes ouvertes depuis l'Explorateur.

Rien de ceci ne se fait sur le PC du propriétaire : le certificat de développement doit être approuvé par
la machine (ADR-0007).

**Windows Sandbox convient aussi.** C'est une VM Windows jetable, sans droits d'administrateur à demander.
Les essais du 17 décembre 2026 y ont été faits : 44 sur 44 réussis. Deux remarques :
- L'écran de la sandbox est petit, et le menu contextuel peut y être coupé en bas. Agrandissez la fenêtre
  de la sandbox avant le clic droit.
- Avec plusieurs entrées, Windows 11 les regroupe sous un sous-menu « ZipWonder › ». C'est normal.

## 1. Préparer sur le poste de développement

```powershell
.\scripts\build.ps1 -Preset msvc-release
.\packaging\windows\New-ZipWonderDevCertificate.ps1          # une seule fois ; crée le certificat, sans l'approuver
.\packaging\windows\Build-ZipWonderPackage.ps1 -Preset msvc-release
```

À copier dans la VM (par un dossier partagé en lecture seule, ou une image ISO) :
- le dossier `build\msvc-release\stage\ZipWonder\` ;
- le certificat public `%USERPROFILE%\.zipwonder-tools\signing\zipwonder-dev.cer`. N'envoyez jamais la clé
  privée : elle reste dans le magasin Windows du poste.

Ensuite, faites un **instantané** (snapshot) de la VM, puis coupez le réseau.

## 2. Installer dans la VM

Dans une console PowerShell **administrateur**, une seule fois :

```powershell
Import-Certificate -FilePath .\zipwonder-dev.cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople
```

Puis dans une console **normale** (sans droits d'administrateur), depuis le dossier copié :

```powershell
& .\ZipWonder\Install-ZipWonder.ps1 -RestartExplorer
```

Le script dit lequel des deux menus il a utilisé. Il faut lire « nouveau menu contextuel ». Sinon, notez le
message d'erreur.

## 3. Vérifier le menu (critère d'acceptation 4)

Pour chaque ligne : clic droit dans l'Explorateur, puis notez ce qui apparaît **dans le premier menu**, sans
« Afficher plus d'options ». Faites ensuite l'action et vérifiez le résultat.

| Sélection | Entrées attendues | Résultat attendu |
|---|---|---|
| 1 fichier texte | Compresser avec ZipWonder | Fenêtre « Créer une archive » remplie avec ce fichier |
| 1 dossier | Compresser avec ZipWonder | Idem, avec le dossier |
| 3 fichiers + 1 dossier | Compresser avec ZipWonder | Idem, 4 éléments |
| 1 archive `.zip` | Extraire ici · Extraire vers « nom » · Ouvrir avec ZipWonder | Extraction sans fenêtre de bilan si tout est normal |
| 1 archive `.tar.gz` nommée `été 2026.tar.gz` | Idem | Dossier `été 2026` créé |
| 2 archives sélectionnées | Extraire ici · Extraire chacune dans son dossier | Deux dossiers, puis ZipWonder se ferme |
| 1 archive + 1 fichier texte | Compresser avec ZipWonder | Aucune entrée d'extraction |
| Fond d'un dossier (clic droit dans le vide) | Rien de ZipWonder | — |
| 400 fichiers sélectionnés (Ctrl A) | Compresser avec ZipWonder | Les 400 éléments arrivent (liste temporaire supprimée ensuite) |
| Fichier `.7z` ou `.rar` | Compresser avec ZipWonder seulement | — |

À noter aussi :
- dans un deuxième compte Windows, ZipWonder n'apparaît pas, car l'installation est par utilisateur ;
- avec Windows en anglais puis en arabe, les titres des entrées changent de langue, et le nom de l'archive
  reste lisible en arabe ;
- « Ouvrir avec » propose ZipWonder pour `.zip`, sans changer l'application par défaut.

## 4. Ancien menu (solution de repli)

```powershell
& "$env:LOCALAPPDATA\Programs\ZipWonder\Uninstall-ZipWonder.ps1" -RestartExplorer
& .\ZipWonder\Install-ZipWonder.ps1 -LegacyMenu -RestartExplorer
```

Refaites les lignes 1, 4 et 6 du tableau, dans « Afficher plus d'options ». Les mêmes entrées doivent
apparaître, et le nouveau menu ne doit rien afficher de ZipWonder.

## 5. Archives piégées ouvertes depuis l'Explorateur

Les archives piégées ne sont **jamais** versionnées. Les tests les fabriquent à la volée. Pour les
rejouer dans la VM :
1. copiez dans le dossier installé les exécutables `tst_safe_extraction.exe`, `tst_planner.exe` et
   `tst_ui_controllers.exe` de `build\msvc-release\` (les DLL de Qt sont déjà à côté) ;
2. lancez-les : chacun doit finir par `0 failed` ;
3. pour l'Explorateur, utilisez « Extraire ici » sur une archive qui contient `../../Users/Public/x.bat` et
   sur une autre qui contient `doc.txt:secret`. ZipWonder doit **ouvrir l'avertissement** au lieu
   d'extraire. Après « Ignorer ces éléments », rien n'apparaît dans `C:\Users\Public`, et aucun flux caché
   n'est créé (`Get-Item doc.txt -Stream *` ne montre que `:$DATA`).

## 6. Narrateur (accessibilité)

Lancez le Narrateur (Ctrl + Windows + Entrée), puis vérifiez :
- les entrées du menu contextuel sont lues avec leur titre complet ;
- dans ZipWonder, Tab parcourt l'en-tête (marque, recherche, thème, réglages), puis les boutons de Windows
  sont annoncés « Réduire », « Agrandir » et « Fermer » ;
- l'avertissement d'archive piégée est lu dès son ouverture.

## 7. Barre de titre

- Glisser le fond de l'en-tête déplace la fenêtre ; un double-clic l'agrandit, un autre la restaure.
- Survoler « Agrandir » affiche les dispositions d'ancrage de Windows 11.
- En thème sombre de ZipWonder alors que Windows est en clair, les trois boutons restent lisibles.
- En arabe, la marque est à droite, à côté des boutons, sans chevauchement.

## 8. Désinstaller

```powershell
& "$env:LOCALAPPDATA\Programs\ZipWonder\Uninstall-ZipWonder.ps1" -RestartExplorer
```

Vérifiez qu'il ne reste rien :
- `Get-AppxPackage ZipWonder` ne renvoie rien ;
- `HKCU:\Software\Classes\CLSID` ne contient plus les quatre identifiants de `zipwonder-ids.json` ;
- le dossier `%LOCALAPPDATA%\Programs\ZipWonder` a disparu ;
- le raccourci du menu Démarrer a disparu.

Revenez ensuite à l'instantané. Notez chaque écart dans le rapport M8, avec une capture.
