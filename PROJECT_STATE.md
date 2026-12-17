# État du projet

- **Jalon courant** : aucun. Les jalons prévus pour Windows sont terminés : v1 `0.1.0` (pré-version).
- **Dernier jalon validé** : M10 — livraison, validé le 17 décembre 2026 (ADR-0009 acceptée ; `setup.exe`
  essayé dans Windows Sandbox, 17 essais sur 17 ; rapport `M10_REPORT.md`, gardé en local).
  M8 — intégration Windows, validé le 17 décembre 2026 (sandbox, 44 essais sur 44).
- **Ensuite** : **M9 (Linux) est reporté à plus tard** : décision du propriétaire,
  17 décembre 2026. La v1 sera donc publiée pour Windows seulement, sauf si M9 est repris avant.
- **Jalons précédents** : M7 — interface principale, validé le 16 décembre 2026 ; M6 — moteur, validé ;
  M5 — fondations, validé le 14 décembre 2026.

## Décisions en vigueur
- Direction visuelle **Signal** (`design/DESIGN_DIRECTION.md`).
- ADR-0001 Qt Quick · ADR-0002 extraction écrite par ZipWonder · ADR-0003 registre statique ·
  ADR-0004 v1 limitée à ZIP, TAR, gzip et bzip2 · ADR-0005 licence propriétaire provisoire ·
  ADR-0006 flux NTFS ignorés et signalés · ADR-0007 MSIX auto-signé pendant M8 ·
  ADR-0008 installation par scripts PowerShell pendant M8 · ADR-0009 livraison de la v1 (acceptée).
- Titulaire des droits d'auteur : Mohamed Salmane SHAME (fixé le 16 décembre 2026).
- Dépôt GitHub privé `origin`, que le propriétaire est seul à committer et pousser (constaté le 17 décembre
  2026 : `main` à jour sur `origin`).

## Limites connues
- CI GitHub (`.github/workflows/ci.yml`) : vérifiée le 17 décembre 2026, les 3 derniers passages sur `main`
  réussissent (le dépôt est privé).
- Linux : **compilé et testé par la CI** (Ubuntu 24.04, GCC, 13 suites sur 13), mais la fenêtre n'a jamais
  été lancée sous Linux, et il n'y a ni AppImage ni intégration aux gestionnaires de fichiers (M9 reporté).
- L'arabe a été traduit sans relecteur natif : relecture nécessaire avant publication.
- Pas encore de tests avec de vrais utilisateurs (critères d'acceptation 7 et 8 de la spécification).
- Essais d'installation faits dans **Windows Sandbox** (22621, en anglais, sans réseau), pas dans la VM
  Hyper-V, qui demande des droits d'administrateur. Archives piégées, vrai menu, installation et
  désinstallation : réussis. Pas encore essayés : un Windows en français ou en arabe, et 24H2.
- Narrateur (lecteur d'écran) jamais écouté avec la barre de titre intégrée : à faire par un humain.
- Installateur `setup.exe` (Inno Setup) compilé et essayé dans Windows Sandbox (17 essais sur 17, mode
  silencieux). Pas de signature reconnue (ADR-0009) : alerte SmartScreen et ancien menu.
- Aperçu des fichiers et recherche de mises à jour non faits ; le chiffrement reste masqué.
- Écrivain sûr POSIX (Linux) provisoire : compilé et testé par la CI sous Linux, durcissement prévu en M9 ;
  macOS jamais compilé.
- Archives chiffrées non prises en charge ; fichiers de plus de 4 Gio non testés.
- clang-format et clang-tidy ne sont pas installés : le style n'est pas vérifié automatiquement.

## Prochaines actions
1. Avant une diffusion large (hors dépôt privé) : essais avec 3 personnes (critères d'acceptation 7 et 8),
   relecture native de l'arabe, écoute du Narrateur, signature reconnue (ADR-0009).
2. Pré-version `v0.1.0` publiée le 17 décembre 2026 sur GitHub (dépôt privé), à la demande du propriétaire :
   https://github.com/salmanesh212/ZIPWonder/releases/tag/v0.1.0
3. Plus tard : M9 (Linux) : AppImage, lancement de la fenêtre, gestionnaires de fichiers.
