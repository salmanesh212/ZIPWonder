# ADR-0009 — Livraison de la v1 : signature, installateur, licence, publication

- Statut : **proposée le 17 décembre 2026**, en attente de l'accord du propriétaire. Les choix ci-dessous
  sont ceux qui ne coûtent rien et peuvent être changés plus tard.
- Contexte : M10 doit livrer ZipWonder. ADR-0007 a reporté le choix d'une signature reconnue, et
  ADR-0008 celui de l'installateur grand public. ADR-0005 laisse la licence « propriétaire provisoire ».
  M9 (Linux) est reporté : la v1 vise Windows 11 seulement (Windows 10 n'est pas essayé, même si
  l'installateur l'accepte).

## 1. Signature du code

Options (ADR-0007) : Azure Artifact Signing (abonnement mensuel, éligibilité à vérifier), certificat d'une
autorité commerciale (plusieurs centaines d'euros par an), ou pas de signature reconnue.

**Proposition : pas de signature reconnue pour la première version de test.**
- Coût nul, et aucun achat ne peut être fait sans le propriétaire.
- Conséquences, à écrire dans les notes de version :
  - Windows affiche l'alerte SmartScreen (« Windows a protégé votre ordinateur ») au premier lancement de
    `setup.exe` ;
  - le paquet sparse ne s'installe pas, donc les entrées vont dans l'**ancien menu** (« Afficher plus
    d'options »), solution de repli essayée dans Windows Sandbox (M8) ; le reste fonctionne.
- À revoir **avant une diffusion large** : une signature reconnue supprime l'alerte et active le nouveau
  menu de Windows 11.

## 2. Installateur

**Proposition : Inno Setup 6** (`packaging/windows/ZipWonder.iss`).
- Licence d'Inno Setup : gratuite, y compris pour un usage commercial, et ce n'est pas la GPL (ADR-0005).
  L'installateur produit ne contient pas de code sous GPL.
- Installation pour l'utilisateur courant, **sans droits d'administrateur**, dans
  `%LOCALAPPDATA%\Programs\ZipWonder`, avec une entrée dans « Applications installées ».
- Il réutilise les scripts de M8 (`Install-ZipWonder.ps1 -InPlace`, `Uninstall-ZipWonder.ps1 -KeepFiles`)
  : un seul code d'enregistrement, déjà essayé en sandbox.
- Option écartée : WiX, plus lourd à écrire pour le même résultat.

## 3. Licence de ZipWonder

**Proposition : rester « propriétaire, tous droits réservés »** (ADR-0005) pour la première version.
Passer plus tard à une licence ouverte reste possible ; l'inverse est plus difficile. Les composants tiers
gardent leurs licences (`docs/licenses/THIRD_PARTY_NOTICES.md`).

## 4. Publication et version

**Proposition : version `0.1.0`, publiée seulement comme « pré-version » dans le dépôt GitHub privé**, et
seulement quand le propriétaire le demande. Aucune publication publique dans M10 sans son autorisation
écrite. Le numéro `1.0.0` est gardé pour une version signée, essayée par de vrais utilisateurs
(critères d'acceptation 7 et 8).

## Conséquences
- M10 peut se terminer sans dépense.
- La v1 n'est pas encore une version grand public : alerte SmartScreen, ancien menu, pas de Linux.
