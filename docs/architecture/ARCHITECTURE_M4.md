# ZipWonder — Architecture proposée (jalon M4)

> Statut : **approuvée le 14 décembre 2026** (choix 1a, 1b et 1c ; décisions dans `docs/decisions/`). Aucun code n'existe encore. Le jalon M5 créera le squelette CMake/Qt6 à partir de ce document, après votre feu vert.
> v1 : seuls ZIP, TAR, gzip et bzip2 sont activés (ADR-0004). Les filtres `xz` et le format 7z restent prévus dans la structure, mais désactivés.
> Sources utilisées : le brief v5, `SPEC.md` v1.0 approuvée, la documentation publique Qt et Microsoft. Aucun code ni aucune documentation interne d'un autre archiveur n'a été consulté.

## 0. Petit glossaire

| Terme | Définition simple |
|---|---|
| **Couche** | Une partie du programme qui a une seule responsabilité et ne parle qu'aux couches prévues. Exemple : l'interface ne lit jamais un octet d'archive elle-même. |
| **Interface (C++)** | Une classe « contrat » qui déclare des fonctions sans les implémenter. Plusieurs classes peuvent remplir le même contrat. |
| **Adaptateur / backend** | Une classe qui remplit le contrat « lire ou écrire une archive » pour **un** format précis, souvent en s'appuyant sur une bibliothèque externe. |
| **Registre des formats** | La liste centrale des formats connus. On lui demande « quel backend sait ouvrir ce fichier ? » ou « qui sait créer du TAR ? ». |
| **Capacité** | Une chose qu'un backend sait **réellement** faire : lister, extraire, créer, chiffrer… Elle est déclarée par le backend et prouvée par des tests. |
| **Filtre de flux** | Un module qui compresse ou décompresse un flot d'octets (gzip, bzip2, xz, zstd) sans savoir ce qu'il y a dedans. Un `.tar.gz` est un flux TAR passé dans un filtre gzip. |
| **Job (tâche)** | Une opération longue (compresser, extraire, tester) exécutée hors du fil de l'interface, avec progression, pause et annulation. |
| **Fil d'exécution (thread)** | Un « travailleur » qui tourne en parallèle. L'interface a le sien. Les jobs tournent sur un autre pour ne jamais figer la fenêtre. |
| **TOCTOU** | *Time Of Check to Time Of Use*. On vérifie un chemin, puis quelqu'un le modifie (par exemple il le remplace par un lien) avant qu'on écrive. Une extraction sûre doit s'en protéger. |
| **Lien symbolique / jonction / point d'analyse (reparse point)** | Des « raccourcis » du système de fichiers qui redirigent ailleurs. Ce sont des vecteurs classiques d'évasion du dossier d'extraction. |
| **Mark-of-the-Web (MotW)** | Sous Windows, une petite étiquette cachée (flux `Zone.Identifier`) qui dit « ce fichier vient d'Internet ». Elle déclenche des protections (SmartScreen, mode protégé d'Office). |
| **QML / Qt Quick** | Le langage déclaratif de Qt pour décrire des interfaces animées et entièrement personnalisées. La logique reste en C++. |
| **Qt Widgets** | L'ancienne boîte à outils d'interface de Qt, plus « classique », stylable par feuilles de style (QSS) mais de façon plus limitée. |
| **MSIX « sparse » (paquet avec emplacement externe)** | Un petit paquet Windows signé qui donne une « identité de paquet » à une application installée normalement. Cette identité est exigée pour apparaître dans le **nouveau** menu contextuel de Windows 11. |
| **IExplorerCommand** | L'interface COM que l'Explorateur Windows 11 appelle pour afficher et exécuter une entrée du nouveau menu contextuel. |

## 1. Vue d'ensemble

```text
┌────────────────────────────────────────────────────────────────────┐
│  ui/          Qt Quick (QML) + style ZipWonder + modèles C++         │
│               écrans, dialogues, palette Ctrl+K, thèmes, RTL         │
└───────────────▲────────────────────────────────────────────────────┘
                │ signaux/slots Qt, modèles (QAbstractItemModel)
┌───────────────┴────────────────────────────────────────────────────┐
│  services/    JobRunner · Settings · Recents · UpdateChecker · Log   │
└───────▲──────────────────────▲─────────────────────────────▲───────┘
        │                      │                             │
┌───────┴────────┐   ┌─────────┴──────────┐   ┌──────────────┴───────┐
│ core/          │   │ security/          │   │ platform/            │
│ Entry, Job,    │   │ PathPolicy         │   │ windows/ : MotW,     │
│ Progress,      │◄──│ ExtractionPlanner  │   │   noms réservés,     │
│ Cancellation,  │   │ SafeWriter         │──►│   chemins longs      │
│ Capabilities   │   │ ConflictResolver   │   │ linux/ : openat2,    │
└───────▲────────┘   └─────────▲──────────┘   │   xattr…             │
        │                      │              └──────────────────────┘
┌───────┴──────────────────────┴─────────────────────────────────────┐
│ formats/      FormatRegistry · IArchiveReader · IArchiveWriter      │
│   zip/  tar/  (rar/ 7z/ plus tard)       compression/ : filtres      │
│   zip/ → minizip-ng · tar/ → code ZipWonder · gzip, bzip2 → zlib, bzip2 │
└────────────────────────────────────────────────────────────────────┘
shell/windows (DLL COM IExplorerCommand + MSIX sparse)   shell/linux (Nautilus, Dolphin, Nemo)
```

**Règle de dépendance.** Les flèches vont vers le bas, jamais vers le haut :
- `formats/` ne connaît ni l'interface ni la politique de sécurité ;
- `security/` ne fait confiance à **aucun** backend : c'est lui, et lui seul, qui écrit sur le disque pendant une extraction.

Cette séparation permet d'ajouter RAR ou 7z sans toucher à l'interface ni à l'extraction sûre (brief §3, test d'acceptation 3).

## 2. Choix de la technologie d'interface : Qt Quick (QML)

**Recommandation : Qt Quick + Qt Quick Controls avec un style ZipWonder entièrement personnalisé.** La logique et les modèles de données restent en C++.

| Critère | Qt Quick (recommandé) | Qt Widgets |
|---|---|---|
| Design original, animations (fermeture éclair, transitions) | Naturel | Possible mais laborieux (peinture à la main, QSS limité) |
| Thèmes clair et sombre complets | Un objet `Theme` en QML, changement à chaud | QSS et palettes, souvent incomplet |
| RTL arabe | `LayoutMirroring` intégré | Pris en charge, mais les composants personnalisés sont à miroiter à la main |
| Très grandes listes (100 000 entrées) | `TableView`/`ListView` virtualisés + modèle C++ | Excellent (`QTreeView`) |
| Accessibilité (lecteurs d'écran) | Bonne, mais à **soigner explicitement** (`Accessible.name`, rôles) | Plus « native » par défaut |
| Dialogues de fichiers natifs | `QtQuick.Dialogs` utilise le dialogue natif | Natif |

Le brief fait du design une priorité égale aux fonctions. Qt Widgets nous pousserait vers l'apparence « application Qt par défaut » que le brief refuse explicitement. **Compromis accepté :** l'accessibilité doit être traitée comme une exigence de chaque composant, avec des tests au clavier et au lecteur d'écran (Narrateur, Orca).

## 3. Couche d'abstraction des formats

### 3.1 Les contrats

```cpp
// Esquisse d'API, pas du code final. Noms en anglais dans le code, conformément à l'usage C++.
enum class Capability : uint32_t {
    List = 1, ReadMetadata = 2, Extract = 4, Test = 8,
    Create = 16, Modify = 32, EncryptRead = 64, EncryptWrite = 128,
    MultiVolumeRead = 256, MultiVolumeWrite = 512, PreserveTimes = 1024, ...
};
using Capabilities = QFlags<Capability>;

struct FormatInfo {               // déclaré par chaque backend
    FormatId id;                  // "zip", "tar", "tar+gzip"…
    QString displayName;          // "ZIP"
    QStringList extensions;       // indicatif seulement
    Capabilities capabilities;    // ce que CE backend sait faire, dans CETTE build
    QString backendName, backendVersion, licence; // pour « À propos » et docs/licenses
};

struct EntryInfo {                // une entrée telle que l'archive la décrit
    QByteArray rawName;           // octets bruts stockés : jamais « nettoyés » ici
    QString    decodedName;       // décodage (UTF-8, CP437…) pour l'affichage
    EntryType  type;              // File, Directory, Symlink, Hardlink, Device, Fifo, Other
    std::optional<quint64> size, compressedSize;
    std::optional<QDateTime> mtime;
    QByteArray linkTarget;        // pour les liens (jamais suivi en v1 : D12)
    bool encrypted = false;
};

class IArchiveReader {            // un objet par archive ouverte
public:
    virtual ~IArchiveReader() = default;
    virtual Result<void> open(InputSource src, const OpenOptions&) = 0;  // fichier ou flux imbriqué
    virtual Result<bool> next(EntryInfo& out, CancellationToken) = 0;  // parcours séquentiel
    virtual Result<void> readData(DataSink& sink, CancellationToken, ProgressSink&) = 0; // contenu de l'entrée courante
};

class IArchiveWriter {
public:
    virtual Result<void> begin(OutputTarget, const WriteOptions&) = 0;  // niveau, chiffrement…
    virtual Result<void> addEntry(const NewEntry&, DataSource&, CancellationToken, ProgressSink&) = 0;
    virtual Result<void> finish() = 0;   // l'archive n'est « valide » qu'après finish() réussi
};
```

**Pourquoi un parcours séquentiel (`next`) plutôt qu'un accès direct ?**
- TAR et les flux compressés ne permettent pas d'accès direct ;
- un seul contrat commun évite une double logique dans l'interface ;
- pour l'affichage, `core/` construit une fois un **index** en mémoire (arborescence et métadonnées), qui sert à la liste, à la recherche et au plan d'extraction.

### 3.2 Le registre des formats et des capacités

- `FormatRegistry` est rempli **au démarrage, en statique** : chaque backend compilé s'y enregistre. Il n'y a pas de plugins dynamiques (brief §3 : « éviter une architecture de plugins compliquée »).
- **Détection par signature** (les premiers octets du fichier, appelés « nombre magique »), puis par extension seulement en dernier recours. Un `.zip` renommé en `.dat` s'ouvre, et un faux `.zip` est refusé proprement.
- L'interface ne demande jamais « est-ce du ZIP ? ». Elle demande « ce lecteur peut-il `Extract` ? » ou « quels formats peuvent `Create` ? ». Les menus, préréglages (« Chiffré ») et formats proposés sont **générés à partir des capacités**. C'est ainsi qu'on garantit le test d'acceptation 10.
- **Capacités prouvées.** Une suite de tests `tests/formats/capabilities` vérifie, pour chaque backend, chaque capacité déclarée (aller-retour créer → lire → comparer les SHA-256). Une capacité déclarée mais non testée fait échouer la CI.

### 3.3 Formats composés : TAR + filtres

```text
FormatId "tar+gzip"  =  TarBackend  ∘  GzipFilter
FormatId "tar+xz"    =  TarBackend  ∘  XzFilter
```

`compression/` définit `IStreamFilter` (décompresser, compresser). Le moteur TAR existe une seule fois, et chaque variante est une simple composition (brief §3). Les fichiers `.gz`, `.xz` seuls (sans TAR) deviennent plus tard un pseudo-format « un seul fichier » réutilisant les mêmes filtres.

### 3.4 Nouveaux formats

Ajouter RAR revient à :
1. créer `formats/rar/RarBackend` ;
2. déclarer ses capacités (`List | Extract | Test`, **jamais** `Create`) ;
3. l'enregistrer ;
4. ajouter ses tests.

L'interface, la progression et l'extraction sûre ne changent pas.

## 4. Extraction sûre (cœur de la sécurité)

L'extraction se fait en **deux phases**, et **aucun backend n'écrit sur le disque** : le backend fournit des octets, `security/` décide où ils vont.

### Phase 1 — Planifier (aucune écriture)

`ExtractionPlanner` parcourt toutes les entrées et produit un `ExtractionPlan`. Pour chaque entrée, il calcule une **destination relative sous forme de liste de composants** (jamais par concaténation de chaînes) et un statut :

| Statut | Cas | Traitement (SPEC) |
|---|---|---|
| `Safe` | Chemin normal | Sera écrit |
| `Unsafe.Traversal` | Un `..` ferait sortir du dossier | D1, D2 : avertissement, choix de l'utilisateur |
| `Unsafe.Absolute` | `/x`, `C:\x`, `\\serveur\partage\x`, `\\?\…` | D1, D2 |
| `Renamed.Backslash` | `\` dans un nom TAR sous Windows | D3 : nom de remplacement, signalé |
| `Renamed.Reserved` | `CON`, `NUL`, `COM1`, point ou espace final, caractères interdits | D15 : nom de remplacement, signalé |
| `Skipped.Link` | Lien symbolique ou physique | D12 : non créé, listé |
| `Skipped.Special` | Périphérique, FIFO, flux alternatif NTFS | D12 : non créé, listé |
| `Duplicate` | Deux entrées vers le même chemin, y compris après repli de casse sous Windows ou normalisation Unicode NFC | Signalé ; traité comme un conflit |
| `TooLong` | Dépasse les limites du système | D15 : signalé, jamais tronqué en silence |

Règles de normalisation :
- séparateurs `/` partout, plus `\` pour ZIP (D3) ;
- suppression des composants vides et `.` ;
- résolution de `..` **sur la pile de composants**, avec détection de la sortie ;
- rejet de NUL et des caractères de contrôle ;
- comparaison en Unicode NFC.

L'interface reçoit le plan, affiche les badges (D4) et, s'il existe des entrées `Unsafe`, ouvre le dialogue D2. *Annuler* est le choix par défaut. *Extraire les sûrs* ignore les entrées `Unsafe`. *Tout extraire* les **rebase** : leurs composants restants sont placés sous le dossier cible, avec un nom marqué et listé dans le rapport.

### Phase 2 — Écrire (`SafeWriter`)

Pour chaque entrée du plan :

1. **Créer les dossiers parents un par un** à partir d'un descripteur du dossier cible :
   - sous Linux, `openat`/`mkdirat` avec `O_NOFOLLOW`, ou `openat2(RESOLVE_BENEATH)` si le noyau le permet ;
   - sous Windows, `CreateFileW` avec `FILE_FLAG_OPEN_REPARSE_POINT`, en vérifiant que ce n'est pas un point d'analyse (reparse point).
   - Si un composant existant est un lien ou une jonction, l'entrée est refusée. C'est la défense TOCTOU, qui couvre aussi la classe de failles « écrire à travers un lien » citée dans le brief.
2. **Écrire dans un fichier temporaire** du même dossier (`.nom.zwpart-XXXX`), dans un flux sans tampon partagé, en vérifiant l'annulation entre chaque bloc.
3. **Vérifier** la taille et, si le format en fournit un, le CRC (somme de contrôle).
4. **Résoudre un conflit** éventuel avec `ConflictResolver` :
   - choix de l'utilisateur, ou « appliquer à tous » ;
   - le choix par défaut est *Garder les deux* (D5) ;
   - nouveau nom `nom (2).ext`, puis `(3)`… (D7).
5. **Renommer atomiquement** vers le nom final : `MoveFileExW` sans écrasement, sauf si *Remplacer* a été choisi ; `renameat2(RENAME_NOREPLACE)` sous Linux.
6. **Appliquer la date** stockée dans l'archive (D8).
7. **Appliquer le Mark-of-the-Web** (D13, Windows) : si l'archive source porte une zone Internet (`ZoneId ≥ 3`), le flux `Zone.Identifier` est copié sur chaque fichier extrait. Une archive imbriquée extraite le porte donc aussi, et ses propres fichiers en hériteront à leur tour.

**Annulation ou erreur (D14).** On arrête entre deux blocs, on supprime les `.zwpart` en cours, on garde les fichiers déjà complets et on les **liste honnêtement** dans le rapport. Pour la **compression**, l'archive est écrite sous un nom temporaire et n'est renommée qu'après un `finish()` réussi. Une archive annulée n'existe donc jamais sous son nom final (test d'acceptation 6).

**Tests prévus en M6.** Des archives ZIP et TAR **fabriquées par nos propres scripts** couvrent les cas de Q3, plus les liens, les noms réservés, NFC/NFD, la casse, les chemins longs, les données tronquées et corrompues. Ils tournent sur Windows et Linux en CI, et les cas piégés se rejouent aussi en VM avec snapshot (brief §5). Un *fuzzing* (envoi automatique de données aléatoires au lecteur) est envisagé en M6+ avec libFuzzer sous Linux.

## 5. Jobs, progression, pause, annulation

- `JobRunner` exécute chaque job sur un fil de travail (`QThread` dédié). L'interface ne bloque jamais.
- `CancellationToken` (un drapeau atomique) est vérifié entre chaque bloc de 64 à 256 Ko. L'annulation prend effet en quelques millisecondes.
- La **pause** utilise une variable de condition : le travailleur attend proprement, sans consommer de processeur.
- La progression est envoyée à l'interface **au plus 30 fois par seconde** (regroupement). La vitesse et le temps restant sont calculés par moyenne glissante. Ils ne sont **affichés que si l'estimation est stable** : les variations récentes doivent rester faibles (brief §7).
- Un job produit un `JobReport` structuré (fichiers écrits, ignorés, renommés, erreurs), utilisé par l'écran Résultat et par le « rapport complet ».

## 6. Intégrations système

### Windows 11 (M8)

D'après la documentation Microsoft Learn consultée ([intégrer une application avec l'Explorateur](https://learn.microsoft.com/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)), une application Win32 classique peut apparaître dans le **nouveau** menu contextuel :
- en fournissant une DLL COM qui implémente `IExplorerCommand` ;
- en l'enregistrant via un **paquet MSIX « sparse »** qui donne une identité de paquet à l'application installée ailleurs (`uap10:AllowExternalContent`).

L'architecture de la DLL doit correspondre à celle de l'Explorateur (x64, et ARM64 plus tard).

- `shell/windows/` contient une petite DLL COM, **sans Qt** pour rester légère dans le processus de l'Explorateur. Elle ne fait qu'**appeler `ZipWonder.exe`** avec des arguments (`--compress`, `--extract-here`, `--extract-to`, `--open`). Aucun traitement d'archive ne se fait dans l'Explorateur : un plantage ne peut donc pas le faire tomber.
- Menu court (D10) :
  - pour une sélection quelconque : *Compresser avec ZipWonder* ;
  - pour une archive, en plus : *Extraire ici*, *Extraire vers « nom »*, *Ouvrir avec ZipWonder* (D9).
- **Repli** : des verbes classiques enregistrés dans le registre (menu « Afficher plus d'options ») pour les cas où le paquet sparse n'est pas installé.
- **Signature** : le paquet sparse doit être **signé**. Décision (ADR-0007) : certificat auto-signé pendant M8,
  approuvé seulement dans la VM de test ; signature reconnue à choisir avant M10.

### Linux (M9)

Même application Qt6.
- Nautilus : extension `nautilus-python` ou script ;
- Dolphin : fichier `.desktop` de *service menu* ;
- Nemo : fichier `.nemo_action`.
- **Attention Flatpak** : le bac à sable (sandbox) complique l'intégration aux gestionnaires de fichiers et l'accès aux dossiers. AppImage est plus simple pour ces intégrations, Flatpak pour la distribution. Les deux seront évalués en M9.

## 7. Services transverses

- **Mises à jour** (brief §7). Désactivées tant que vous ne les activez pas au premier lancement, et contrôlables dans les Paramètres. ZipWonder interroge un manifeste JSON en HTTPS (les GitHub Releases du dépôt), compare les versions et **notifie** seulement. En v1, pas d'installation automatique. Le manifeste et les binaires sont vérifiés par signature avant d'être proposés.
- **Langues.** Fichiers Qt Linguist (`.ts`) en français, anglais et arabe. RTL via `LayoutMirroring`. Les chemins et noms de fichiers restent toujours en LTR dans un texte RTL (isolation bidirectionnelle Unicode).
- **Journalisation.** `QLoggingCategory` vers un fichier tournant dans le dossier de données de l'utilisateur. Pas de contenu de fichier dans les journaux. Les chemins n'y figurent qu'en mode diagnostic, activé volontairement.
- **Paramètres et récents.** `QSettings`, avec un format INI sous Linux et le registre utilisateur sous Windows.

## 8. Construction, tests, CI (préparation de M5)

- **CMake** avec `CMakePresets.json` : `windows-msvc-debug/release`, `linux-gcc-debug/release`.
- **Dépendances C/C++ via vcpkg** en mode manifeste (`vcpkg.json` avec versions épinglées). Qt 6 LTS est installé via l'installateur officiel ou `aqtinstall` (à décider en M5).
- **Tests** : Qt Test (inclus dans Qt, aucune dépendance de plus) pour `core/`, `security/`, `formats/` et des tests QML simples. Les tests de sécurité sont une cible séparée (`tests/security`) qui **bloque** la CI.
- **CI** : GitHub Actions Windows et Ubuntu, ajoutée seulement quand le projet compile (brief §14).
- **Qualité** : avertissements traités comme erreurs dans `core/` et `security/`. Analyse statique clang-tidy. AddressSanitizer et UBSan sous Linux en CI. Ces outils sont des « détecteurs » qui trouvent les accès mémoire invalides et les comportements indéfinis pendant les tests.

## 9. Arborescence (rappel du brief, précisée)

```text
src/app/              main.cpp, analyse des arguments (--extract-here…), instance unique
src/core/             EntryInfo, ArchiveIndex, Job*, Capabilities, Result<T>
src/formats/          FormatRegistry, IArchiveReader/Writer, zip/, tar/
src/compression/      IStreamFilter, gzip/, bzip2/, xz/, zstd/
src/security/         PathPolicy, ExtractionPlanner, SafeWriter, ConflictResolver, NameSanitizer
src/services/         JobRunner, Settings, Recents, UpdateChecker, Logging
src/ui/               qml/ (écrans, composants, Theme.qml), models/ (C++), style/
src/platform/windows  MotW, noms réservés, chemins longs \\?\, détection des reparse points
src/platform/linux    openat2, xattr, intégration du bureau
shell/windows         DLL IExplorerCommand + manifeste MSIX sparse
shell/linux           .desktop Dolphin, .nemo_action, extension Nautilus
```

## 10. Décisions à prendre (ADR prévues dans `docs/decisions/`)

Une ADR (*Architecture Decision Record*) est une fiche courte : contexte, décision, conséquences.

1. ADR-0001 : Qt Quick plutôt que Qt Widgets (section 2).
2. ADR-0002 : l'extraction est écrite par ZipWonder, jamais par le backend (section 4).
3. ADR-0003 : registre statique, sans plugins dynamiques (section 3.2).
4. ADR-0004 : choix de la bibliothèque d'archives (voir `docs/licenses/LIBRARY_CANDIDATES.md`). Décidé : ADR-0004 (option A) et ADR-0005 (licence propriétaire pour l'instant).
