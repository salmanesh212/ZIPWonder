# Bibliothèques envisagées et licences à vérifier (jalon M4)

> **Rien n'est intégré.** Les licences ci-dessous sont celles **annoncées publiquement** par chaque projet, selon mes connaissances et une recherche rapide. Elles doivent être **vérifiées sur la source officielle, pour la version exacte retenue**, avant toute intégration en M5/M6 (brief §3).
> Ce document n'est pas un avis juridique.
>
> Colonnes : **Statut** = `à vérifier` (rien n'a encore été confirmé) / `bloquant` (une question de votre part est nécessaire avant de continuer).

## 1. Cadre applicatif

| Bibliothèque | Usage | Licence annoncée | Points de vigilance | Statut |
|---|---|---|---|---|
| **Qt 6 LTS** (Core, Gui, Qml, Quick, QuickControls2, Svg, Concurrent, Network, Test ; outils Linguist) | Application entière | LGPL v3 / GPL / commerciale | En LGPL : édition de liens **dynamique**, possibilité pour l'utilisateur de remplacer Qt, mention et texte de licence, sources des éventuelles modifications de Qt. **Certains modules Qt sont GPL uniquement** : il ne faut utiliser que des modules disponibles en LGPL (liste exacte à vérifier pour la version choisie). | à vérifier |

## 2. Archives et compression

| Bibliothèque | Usage | Licence annoncée | Capacités à confirmer par test | Statut |
|---|---|---|---|---|
| **libarchive** | Backend principal envisagé pour ZIP et TAR (lecture/écriture), plus tard 7z (lecture/écriture) et RAR4/RAR5 (**lecture seule**) | BSD (2 clauses pour l'essentiel ; quelques fichiers sous d'autres licences permissives à inventorier) | Chiffrement ZIP (PKWARE classique, WinZip AES) via un backend crypto ; « la plupart » des RAR5 seulement ; **pas** de RAR chiffré ; multi-volume RAR limité. Voir la **question Q-L1** sur l'origine de certains codecs. | **v1 : ZIP et TAR seulement (Q-L1, option A)** |
| **minizip-ng** | Alternative ou complément ZIP, notamment pour l'AES | zlib | Support de l'AES et des noms UTF-8 | à vérifier |
| **zlib** (ou **zlib-ng**) | Deflate (ZIP, gzip) | zlib | — | à vérifier |
| **bzip2** | `.tar.bz2` | Licence de type BSD propre à bzip2 | — | à vérifier |
| **XZ Utils (liblzma)** | `.tar.xz`, LZMA dans 7z | 0BSD (depuis 5.6.0), domaine public pour les versions antérieures | **Incident CVE-2024-3094** : les versions 5.6.0 et 5.6.1 contenaient une porte dérobée. Il faut épingler une version saine et vérifiée. Voir aussi Q-L1. | **désactivé en v1 (Q-L1, option A)** |
| **zstd** | `.tar.zst` (plus tard) | Double licence BSD-3 ou GPLv2 (choix BSD) | — | à vérifier |
| **UnRAR (source officielle RARLAB)** | Uniquement si libarchive ne suffit pas pour le RAR chiffré ou multi-volume (jalon RAR dédié) | Licence UnRAR (propriétaire gratuite) : extraction autorisée, **interdiction de l'utiliser pour recréer la compression RAR** | Compatibilité avec la licence de ZipWonder (**question Q-L2**), redistribution, conditions de mention | à vérifier (compatible avec une licence propriétaire) |

## 3. Cryptographie (si le préréglage « Chiffré » est retenu)

| Bibliothèque | Usage | Licence annoncée | Points de vigilance | Statut |
|---|---|---|---|---|
| **Windows CNG** (système) | AES et dérivation de clés sous Windows | Fait partie de Windows | Rien à redistribuer | à vérifier |
| **OpenSSL 3** ou **Mbed TLS** | AES sous Linux, via libarchive ou minizip-ng | Apache-2.0 (les deux) | Apache-2.0 impose une mention et un NOTICE. Taille de la dépendance. | à vérifier |
| **Nettle** | Alternative | LGPLv3 ou GPLv2 | Liaison dynamique obligatoire en LGPL | à vérifier |

## 4. Windows et Linux

| Élément | Usage | Licence annoncée | Statut |
|---|---|---|---|
| **WIL** (Windows Implementation Libraries) | Aides COM et RAII pour la DLL du menu contextuel | MIT | à vérifier |
| Windows SDK / outils MSIX (`makeappx`, `signtool`) | Paquet sparse et signature | Licence du SDK Microsoft (outils de build, rien n'est redistribué) | à vérifier |
| **nautilus-python** | Extension Nautilus (script séparé, non lié au binaire) | GPL (à confirmer) : n'affecte pas ZipWonder si c'est un script séparé, **à confirmer** | à vérifier |
| Fichiers `.desktop` Dolphin et `.nemo_action` | Intégration KDE et Nemo | Simples fichiers de configuration | — |

## 5. Polices et icônes (design)

| Ressource | Direction | Licence annoncée | Statut |
|---|---|---|---|
| IBM Plex Sans, Plex Mono, **Plex Sans Arabic** | Signal | SIL Open Font License 1.1 | à vérifier |
| Readex Pro | Nocturne | OFL 1.1 | à vérifier |
| Bricolage Grotesque, Instrument Sans | Pli | OFL 1.1 | à vérifier |
| JetBrains Mono | Nocturne, Pli | OFL 1.1 | à vérifier |
| Icônes | Toutes | **Dessinées pour ZipWonder** (recommandé). Lucide (ISC) peut servir de grille de référence, sans copie. | — |

L'OFL permet d'embarquer les polices dans l'application. Il faut fournir le texte de la licence et ne pas les revendre seules.

## 6. Outils de construction et de test (non redistribués)

CMake (BSD-3), vcpkg (MIT), Qt Test (inclus dans Qt), clang-tidy et sanitizers (LLVM, Apache-2.0 avec exception LLVM), GitHub Actions.

## Questions tranchées le 14 décembre 2026

- **Q-L1 → option A.** La v1 n'active que ZIP, TAR, gzip (zlib) et bzip2. 7z, xz et LZMA restent désactivés jusqu'à la vérification de leur origine par le propriétaire.
- **Q-L2 → propriétaire pour l'instant.** Aucune bibliothèque GPL (Nettle sous GPL exclu ; préférer Windows CNG, OpenSSL 3 ou Mbed TLS). Qt sous LGPLv3, en liaison dynamique, avec ses avis de licence livrés.

## Questions (texte d'origine)

- **Q-L1 — Origine des codecs (règle clean-room).** À ma connaissance, sans l'avoir vérifié dans le code (je ne l'ai pas ouvert), certaines parties de bibliothèques tierces ont été **dérivées du « LZMA SDK »**, un kit public publié par l'auteur de l'archiveur de référence :
  - dans libarchive, des filtres et codecs utilisés pour 7z (par exemple PPMd ou BCJ) ;
  - dans XZ Utils, en partie l'historique de liblzma.

  Le brief interdit d'utiliser « le code source, les bibliothèques ou le binaire » de cet archiveur, sans mentionner ce SDK distinct. **Je ne tranche pas cette question.** Je propose :
  - (a) pour la v1 ZIP/TAR, n'activer dans libarchive que ZIP, TAR, zlib et bzip2, sans le module 7z ;
  - (b) faire vérifier ce point par l'Analyste ou par vous, sans qu'il me soit transmis, avant tout jalon 7z ou xz.
- **Q-L2 — Licence de ZipWonder lui-même.** Logiciel libre (laquelle ? GPL, MIT, Apache…) ou propriétaire ? Cela détermine la compatibilité avec Qt LGPL (contraintes différentes), UnRAR et Nettle, et les obligations de mention. À décider avant M5.

## Mise à jour M5 (14 décembre 2026)

- **Qt 6.10.3** est installé et utilisé. Modules utilisés : Core, Gui, Qml, Quick, QuickControls2, Test, tous
  sous LGPLv3 ou sous des licences compatibles, à confirmer sur la page de licences de Qt pour cette version.
  ZipWonder s'y lie dynamiquement (DLL de Qt séparées).
- **aqtinstall 3.3.0** (MIT) sert seulement à installer Qt sur le poste de développement et en CI. Il n'est
  pas livré avec ZipWonder.
- Aucune autre dépendance n'est encore utilisée : libarchive, zlib et bzip2 arrivent en M6.

## Mise à jour M6 (14 décembre 2026)

- **libarchive n'est pas utilisé** (voir la révision M6 d'ADR-0004) : il compile toujours son lecteur 7z.
- Bibliothèques réellement utilisées, installées par vcpkg (commit `912a0edc`) et liées statiquement :

| Bibliothèque | Version | Licence (lue dans son fichier `copyright`) | Rôle |
|---|---|---|---|
| zlib | 1.4 | zlib | gzip et méthode « Deflate » du ZIP |
| bzip2 (libbzip2) | 1.0.8 | type BSD (« bzip2-1.0.6 ») | bzip2 |
| minizip-ng | 4.1.0, options `zlib` et `bzip2` seulement | zlib | Lecture et écriture ZIP |

- Aucune n'est sous GPL. Les avis à livrer sont dans `THIRD_PARTY_NOTICES.md`.
