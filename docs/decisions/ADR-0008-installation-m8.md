# ADR-0008 — Installation de ZipWonder pendant M8

- Statut : acceptée le 16 décembre 2026 (décision du propriétaire)
- Contexte : M8 doit livrer un « installateur » (brief §8). Le menu contextuel moderne de Windows 11 exige un
  paquet MSIX « sparse » signé (ADR-0007, `docs/architecture/ARCHITECTURE_M4.md` §6). Le paquet sparse ne
  contient **pas** le programme : il donne seulement une identité Windows à des fichiers installés ailleurs,
  dans un dossier choisi à l'enregistrement (`Add-AppxPackage -ExternalLocation`). Il faut donc toujours
  quelque chose qui copie les fichiers puis enregistre le paquet.
- Options étudiées :
  1. **scripts PowerShell** fournis avec ZipWonder (installation pour l'utilisateur courant, sans droits
     d'administrateur) ;
  2. un installateur classique (`setup.exe`) produit par un outil tiers, par exemple Inno Setup ou WiX ;
  3. un paquet MSIX complet (le programme dans le paquet) : cela change le système de fichiers vu par
     ZipWonder (virtualisation), ce qui ne convient pas à un archiveur qui écrit partout où l'utilisateur
     le demande.
- Décision pour M8 : option 1. `packaging/windows/Install-ZipWonder.ps1` :
  - copie le dossier préparé dans `%LOCALAPPDATA%\Programs\ZipWonder`, sans droits d'administrateur ;
  - enregistre le paquet sparse (nouveau menu). En cas d'échec (certificat non approuvé, Windows trop ancien,
    paquets de développement interdits par une stratégie), il passe à l'**ancien menu** (« Afficher plus
    d'options »), par des clés dans `HKCU\Software\Classes` qui pointent vers la même DLL ;
  - ajoute ZipWonder à « Ouvrir avec » pour `.zip`, `.tar`, `.tgz`, `.tar.gz`, `.tbz2`, `.tar.bz2`, **sans**
    modifier l'application par défaut choisie par l'utilisateur ;
  - crée un raccourci dans le menu Démarrer.

  `Uninstall-ZipWonder.ps1` défait tout, et ne supprime le dossier que s'il contient le fichier témoin
  `.zipwonder-install` déposé à la préparation.
- Raisons : rien à acheter ni à ajouter comme dépendance ; chaque étape est lisible et rejouable dans la VM.
  Le choix de l'outil d'installation grand public dépend de la signature reconnue, qui n'est décidée qu'avant
  M10 (ADR-0007).
- Conséquences :
  - pas de `setup.exe` ni d'entrée dans « Applications installées » pendant M8 ;
  - l'installation pour tous les utilisateurs d'un PC n'est pas prévue en v1 ;
  - avant M10, choisir l'installateur grand public (option 2, outil sans licence GPL pour l'outil lui-même
    ou dont la sortie n'est pas soumise à la GPL), en reprenant les étapes de ces scripts.
