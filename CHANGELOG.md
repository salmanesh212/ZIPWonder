# Journal des changements

Format inspiré de « Keep a Changelog ». Versions selon le « versionnage sémantique ».

## [Non publié]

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
