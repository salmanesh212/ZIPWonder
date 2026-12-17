# Journal des changements

Format inspiré de « Keep a Changelog ». Versions selon le « versionnage sémantique ».

## [Non publié]

## [0.1.0] — 17 décembre 2026 (pré-version, Windows 11)

Première pré-version publiée sur GitHub (dépôt privé), avec `ZipWonder-0.1.0-setup.exe` non signé.

### Ajouté (M10 — livraison)
- Installateur `setup.exe` (Inno Setup 6, `packaging/windows/ZipWonder.iss`) : installation pour
  l'utilisateur courant sans droits d'administrateur, entrée dans « Applications installées ». Essayé dans
  Windows Sandbox (installation, menu, désinstallation : 17 essais sur 17). ADR-0009, acceptée.
- `Install-ZipWonder.ps1 -InPlace` et `Uninstall-ZipWonder.ps1 -KeepFiles`, utilisés par l'installateur.
- Essais d'intégration dans Windows Sandbox, rangés dans `tools/sandbox/` (`Start-SandboxTests.ps1`).
  Les archives piégées sont fabriquées au moment de l'essai, jamais versionnées. `-Setup` essaie `setup.exe`.
- Captures authentiques de la version compilée (`design/screenshots/m10/`, 66 images) ; README mis à jour.

### Corrigé (M10)
- Petit écran : la fenêtre de départ ne dépasse plus la zone utilisable de l'écran et s'ouvre centrée.
- Une archive plus grosse que son contenu affiche « Aucun gain de taille » au lieu d'un taux négatif
  (par exemple « −2 067 % »).

### Ajouté (M8 — intégration Windows, essayée dans Windows Sandbox le 17 décembre 2026)
- Menu contextuel de Windows 11 : DLL `IExplorerCommand` (`ZipWonderShell.dll`, sans Qt) avec
  « Compresser avec ZipWonder », « Extraire ici », « Extraire vers « nom » » et « Ouvrir avec ZipWonder ».
  Les entrées dépendent de la sélection, et leurs titres sont en français, en anglais ou en arabe.
- Paquet MSIX « sparse » (identité Windows, nouveau menu), avec l'ancien menu (« Afficher plus d'options »)
  comme solution de repli, par le registre de l'utilisateur.
- Scripts : certificat de développement, préparation du dossier d'installation (windeployqt, licences),
  installation et désinstallation pour l'utilisateur courant, sans droits d'administrateur (ADR-0008).
  « Ouvrir avec » ne change pas l'application par défaut.
- Ligne de commande : `--compress`, `--extract-here`, `--extract-to`, `--open` et `--list` (fichier de
  chemins, pour les grandes sélections). Depuis l'Explorateur, ZipWonder se ferme seul quand il n'y a
  rien à signaler, mais il montre toujours l'avertissement d'une archive piégée.
- Barre de titre intégrée à l'en-tête sous Windows : glisser pour déplacer, double-clic pour agrandir.
  Les boutons de Windows et les dispositions d'ancrage sont conservés. En arabe, la place des boutons
  reste à droite.
- Icône de l'application (`assets/icons/zipwonder.ico`, 16 à 256 px), informations de version et
  manifeste de l'exécutable.
- Textes officiels de la LGPL v3 et de la GPL v3, livrés avec Qt.
- Dossier d'installation autonome (81 Mo) : runtime Visual C++ copié à côté du programme, sans les
  modules inutiles (débogage QML, réseau, OpenGL logiciel, compilateurs de shaders). La DLL du menu
  contextuel embarque son runtime et ne dépend que de Windows.
- Tests : `tst_shell_launch`, `tst_shell_logic`, `tst_shell_com` (vraie DLL, vrai `ZipWonder.exe`).

### Corrigé (M8)
- Thème sombre ou clair choisi dans ZipWonder : il est maintenant transmis à Windows. Les boutons de la
  barre de titre restent lisibles.
- La touche « Échap » de la palette de commandes est traduite (« Esc » en anglais et en arabe).
- qmllint ne signale plus aucun avertissement (61 avant) : délégués liés à leur composant
  (`pragma ComponentBehavior: Bound`), tailles fixées par les propriétés de mise en page.
- Grande sélection depuis l'Explorateur : la liste temporaire de chemins est maintenant supprimée même
  quand le dossier temporaire s'écrit avec des noms courts « 8.3 » (`C:\Users\WDAGUT~1\…`). Défaut
  trouvé dans Windows Sandbox ; test `listFileWithShortTempPathIsDeleted`.
- Icône de la barre des tâches : les logos du paquet sont copiés dans le dossier d'installation, où
  Windows les cherche pour un paquet sparse. Avant, la barre des tâches montrait un carré gris.

### Modifié (avant M8, 16 décembre 2026)
- Noms qui visent un flux NTFS caché (« a.txt:secret ») : sous Windows, l'entrée est maintenant ignorée et
  signalée (badge « Flux caché »), au lieu d'être écrite sous le nom « a.txt_secret » (ADR-0006, conforme à D12).
- Titulaire des droits d'auteur fixé dans les en-têtes : Mohamed Salmane SHAME.
- Décision de signature du paquet MSIX pendant M8 : certificat auto-signé (ADR-0007).
- Dépôt Git local créé ; les rapports de jalons (`M*_REPORT.md`) restent hors du dépôt.

### Ajouté (M7 — interface principale)
- Interface Qt Quick « Signal » branchée sur le moteur : accueil (Compresser et Extraire), écran d'archive
  (arborescence, tableau triable, détails, groupe « À vérifier »), dialogues d'extraction, d'avertissement
  (archive piégée), de conflit, de progression (pause, reprise, annulation, arrière-plan), de résultat et de
  création d'archive (formats réellement pris en charge, objectifs « Plus petit », « Plus rapide », « Partager »).
- Palette de commandes `Ctrl K` (actions et recherche dans l'archive), raccourcis clavier, glisser-déposer
  partout dans la fenêtre, archives récentes.
- Thèmes clair, sombre et « système » ; taille du texte 100, 115 ou 130 % ; mouvements réduits.
- Français, anglais et arabe (affichage de droite à gauche), polices IBM Plex Sans, Sans Arabic et Mono embarquées.
- Vitesse et temps restant affichés seulement quand ils sont fiables ; une archive créée est relue et
  supprimée si la relecture échoue.
- Tests : `tst_ui_controllers` (15 cas, moteur piloté par l'interface) ; outil de captures `zw_screens`.

### Ajouté (M6 — moteur d'archives)
- Formats ZIP (minizip-ng), TAR, TAR.GZ et TAR.BZ2 (TAR écrit par ZipWonder) : lister, extraire, tester,
  créer. Détection par signature ; 7z, xz, RAR, gzip et bzip2 seuls reconnus mais refusés avec un message.
- Extraction en deux phases : plan complet sans écriture, puis écriture sûre (fichier temporaire puis
  renommage, refus des liens et jonctions, vérification du chemin réel, dates conservées, marque
  « venu d'Internet » recopiée). Politiques « Annuler » (défaut), « Seulement les fichiers sûrs »,
  « Tout, en gardant les fichiers à risque dans le dossier ».
- Conflits : « Garder les deux » par défaut (`nom (2).ext`), Remplacer, Ignorer, Annuler, « appliquer à tous ».
- Travaux en arrière-plan avec progression limitée à 30 envois par seconde, pause et annulation.
- 8 nouvelles suites de tests, dont des archives piégées et un test de robustesse (archives abîmées).
- vcpkg pour zlib, bzip2 et minizip-ng ; CI mise à jour (non exécutée).

### Corrigé (M6)
- `.tar.gz` et `.tar.bz2` : la somme de contrôle finale du flux compressé n'était pas vérifiée
  (trouvé par le test de robustesse, avant toute publication).


### Ajouté (M5 — fondations techniques)
- Projet CMake/Qt6 (C++20, Qt Quick), avec des préréglages MSVC Debug, Release, AddressSanitizer et Linux.
- Journalisation par catégories (`zw.app`, `zw.core`, `zw.formats`, `zw.security`, `zw.ui`) : fichier
  UTF-8 avec rotation, niveau « debug » coupé par défaut.
- Palette Signal clair et sombre, lue directement depuis les tokens du design.
- Fenêtre provisoire (logo, thème clair et sombre).
- Tests automatiques : journalisation, palette avec contrôle des contrastes WCAG, chargement de la fenêtre QML.
- CI GitHub Actions (Windows et Linux), écrite mais pas encore exécutée.
