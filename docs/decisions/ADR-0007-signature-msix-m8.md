# ADR-0007 — Signature du paquet MSIX « sparse » pendant M8

- Statut : acceptée le 16 décembre 2026 (décision du propriétaire)
- Contexte : pour apparaître dans le **nouveau** menu contextuel de Windows 11, ZipWonder enregistre une DLL
  `IExplorerCommand` au moyen d'un paquet MSIX « sparse » (un paquet qui donne une identité Windows à une
  application installée ailleurs, voir `docs/architecture/ARCHITECTURE_M4.md` §6). Windows n'installe un
  paquet MSIX que s'il est **signé** par un certificat approuvé sur la machine.
- Options étudiées :
  1. certificat **auto-signé**, créé localement : gratuit, mais approuvé seulement sur les machines où on
     l'installe à la main ;
  2. **Azure Artifact Signing** (ex-« Trusted Signing ») : service payant de Microsoft, reconnu partout ;
     conditions d'éligibilité (pays, statut de la personne ou de l'entreprise) à vérifier ;
  3. certificat de signature de code d'une **autorité commerciale** : plusieurs centaines d'euros par an,
     clé stockée sur un support matériel obligatoire.
- Décision : pendant M8, le paquet est signé avec un **certificat auto-signé** créé pour le développement.
  Il n'est approuvé que dans la VM Windows de test. Le choix d'une signature reconnue (option 2 ou 3) est
  reporté avant la publication (M10).
- Règles :
  - la clé privée (`*.pfx`) n'est **jamais** versionnée (déjà dans `.gitignore`) et reste hors du dépôt ;
  - un paquet signé ainsi n'est jamais distribué à d'autres personnes ;
  - le nom du signataire dans le certificat doit être identique à l'attribut `Publisher` du manifeste MSIX.
- Conséquences : M8 peut avancer sans frais ; l'installation sur une machine ordinaire demandera un vrai
  certificat avant M10.
