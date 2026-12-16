# État du projet

- **Jalon courant** : M8 — intégration Windows, **réalisé sur le poste, en attente des essais dans la VM**
  et de la validation du propriétaire (rapport `M8_REPORT.md`, gardé en local).
- **Dernier jalon validé** : M7 — interface principale, validé le 16 décembre 2026.
- **Ensuite** : M9 — Linux (compilation, AppImage ou Flatpak, gestionnaires de fichiers).
- **Jalons précédents** : M6 — moteur, validé ; M5 — fondations, validé le 14 décembre 2026.

## Décisions en vigueur
- Direction visuelle **Signal** (`design/DESIGN_DIRECTION.md`).
- ADR-0001 Qt Quick · ADR-0002 extraction écrite par ZipWonder · ADR-0003 registre statique ·
  ADR-0004 v1 limitée à ZIP, TAR, gzip et bzip2 · ADR-0005 licence propriétaire provisoire ·
  ADR-0006 flux NTFS ignorés et signalés · ADR-0007 MSIX auto-signé pendant M8 ·
  ADR-0008 installation par scripts PowerShell pendant M8.
- Titulaire des droits d'auteur : Mohamed Salmane SHAME (fixé le 16 décembre 2026).
- Dépôt Git **local uniquement** (choix du propriétaire, 16 décembre 2026) : pas de dépôt GitHub pour l'instant.

## Limites connues
- **Aucune sauvegarde hors de ce PC** : le dépôt Git est local. Un disque perdu = projet perdu.
- La CI est écrite mais n'a jamais tourné : elle a besoin d'un dépôt GitHub.
- Linux : jamais compilé. Ubuntu 24.04 est présent dans WSL mais sans compilateur (installation à faire par
  le propriétaire, `sudo` demande son mot de passe).
- L'arabe a été traduit sans relecteur natif : relecture nécessaire avant publication.
- Pas encore de tests avec de vrais utilisateurs (critères d'acceptation 7 et 8 de la spécification).
- Tests d'archives piégées jamais rejoués dans une VM isolée : procédure prête (`docs/testing/VM_M8.md`).
- Menu contextuel, installation et Narrateur jamais essayés dans Windows : seulement testés sans
  enregistrement (DLL chargée par les tests). Essais prévus dans la VM.
- Texte de la GPL v3 manquant dans `docs/licenses/` (gnu.org injoignable depuis ce PC) : la préparation du
  paquet refuse de s'exécuter tant qu'il manque.
- Pas encore d'installateur grand public ni de signature reconnue (avant M10, ADR-0007 et ADR-0008).
- Aperçu des fichiers et recherche de mises à jour non faits ; le chiffrement reste masqué.
- qmllint signale des avertissements de style (accès non qualifiés) sans effet à l'exécution.
- Écrivain sûr Linux/macOS provisoire, jamais compilé (durcissement prévu en M9).
- Archives chiffrées non prises en charge ; fichiers de plus de 4 Gio non testés.
- clang-format et clang-tidy ne sont pas installés : le style n'est pas vérifié automatiquement.

## Prochaines actions
1. Sauvegarde hors de ce PC (dépôt GitHub privé quand le propriétaire le souhaite, ou copie externe).
2. Compilation Linux dans WSL une fois les outils installés.
3. M8 (y compris la reprise des tests d'archives piégées dans une VM isolée).
