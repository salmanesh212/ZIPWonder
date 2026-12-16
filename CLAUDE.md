# ZipWonder — instructions permanentes pour Claude Code

Archiveur multiplateforme en C++20 et Qt6 (Qt Quick), dont la priorité est le design. Le brief détaillé est
`ZIPWONDER_BRIEF_CLAUDE_CODE_PRO.md`, et la spécification approuvée est `SPEC.md`. Relis le brief au début
de chaque jalon.

## Règles absolues
- **Clean-room** : ne jamais consulter, télécharger, ouvrir ni utiliser le code source, une décompilation ou
  un binaire de 7-Zip ou d'un autre archiveur. Pas de dossier `analysis/` ici, pas d'accès à `zipwonder-analysis/`.
- Formats activés en v1 : ZIP, TAR, gzip, bzip2. 7z, xz et LZMA restent **désactivés** (ADR-0004).
- Licence provisoire : propriétaire. **Aucune dépendance sous GPL** (ADR-0005). Qt sous LGPLv3, en liaison dynamique.
- Ne jamais présenter ZipWonder comme « sécurisé » sans test qui le prouve.
- Création de RAR interdite.

## Méthode
- Un jalon à la fois. Chaque jalon se termine par un rapport `Mx_REPORT.md` (gardé en local, non versionné), puis on attend la validation.
- Expliquer en français et définir les termes techniques.
- Ne jamais dire qu'un test passe sans l'avoir exécuté. Montrer les résultats réels.

## Git
- Pas de commit, de push ni de création de dépôt GitHub sans l'accord explicite du propriétaire. Le dépôt est privé.
- Conventional Commits (`feat(core): …`). Branches `feat/`, `fix/`, `docs/`, `design/`.
- Avant un commit : `git status`, `git diff --check`, `git diff --staged`.
- Interdits : `reset --hard`, `clean -fd`, force push, réécriture d'historique.
- Ne jamais versionner : secrets, archives piégées, sorties d'analyse, images de VM, dossiers de build.

## Compiler et tester (Windows)
```powershell
.\scripts\build.ps1 -Preset msvc-debug     # configure, compile, teste
.\scripts\build.ps1 -Preset msvc-asan      # avec AddressSanitizer
```
Qt : `C:\Qt\6.10.3\msvc2022_64`, ou la variable `QT_ROOT_DIR`. Détails dans `docs/development/BUILD.md`.

## Architecture (approuvée, voir `docs/architecture/ARCHITECTURE_M4.md` et `docs/decisions/`)
- `src/core` : logique sans interface. Les bibliothèques ne font que lire les archives : **ZipWonder écrit
  lui-même chaque fichier extrait**, en deux phases (plan, puis écriture atomique).
- `src/ui` : module QML `ZipWonder.Ui`. Les couleurs viennent uniquement de `design/tokens/signal.colors.json`.
- `src/app` : point d'entrée.
- Registre des formats statique : chaque capacité déclarée doit être prouvée par un test.

## Code
- Avertissements traités comme des erreurs. Style dans `.clang-format`, conventions dans `docs/development/CONVENTIONS.md`.
- Chaque fichier source commence par l'en-tête SPDX propriétaire.
- Journaux : catégories `zw.*`, niveau minimal « info ». Jamais de contenu de fichier ni de mot de passe dans
  un journal.
