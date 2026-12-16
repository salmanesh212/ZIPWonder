# ZipWonder — Brief de projet pour Claude Code Pro (version 5)

> **À Claude Code :** lis ce brief en entier avant d'agir. Le fichier `CLAUDE.md` à la racine du dépôt contient les règles persistantes et t'indique de consulter ce brief pour les décisions détaillées. N'invente pas les décisions manquantes : pose une seule question courte si une information réellement bloquante manque. Avance par jalons et attends la validation de l'utilisateur avant de passer au suivant.
>
> **Environnement cible :** Claude Code CLI avec authentification au compte Claude Pro. Claude Pro inclut Claude Code, mais les limites d'usage sont partagées avec les autres usages Claude ; aucun accès API Claude Console n'est inclus par défaut.
>
> **Priorité produit non négociable :** ZipWonder doit être non seulement fonctionnel et sûr, mais aussi visuellement remarquable, cohérent et immédiatement crédible aux yeux des personnes qui le découvrent. L'apparence et la perception du produit sont des exigences centrales, pas une finition facultative.

---

> **État au moment de cette version :** préparation du projet uniquement. Aucun code ZipWonder n'est considéré comme implémenté, aucun test Q1-Q3 n'est déclaré exécuté, aucune VM n'est déclarée créée et aucun outil local n'est déclaré installé sans diagnostic vérifiable.

## 1. Objectif et vision du produit

Construire **ZipWonder**, un logiciel d'archivage de bureau pour Windows et Linux, inspiré par les besoins couverts par des outils comme 7-Zip, mais doté d'une identité propre, d'une expérience utilisateur moderne et d'une architecture extensible.

Stack visée : **C++ / Qt6**, avec une base de code commune autant que possible entre Windows et Linux.

La démarche de développement est une démarche **clean-room stricte** :

1. Le rôle Analyste commence par des expériences en boîte noire sur le binaire officiel, dans une VM isolée avec snapshot.
2. REA/Ghidra ne sont utilisés qu'en renfort lorsqu'une question précise ne peut pas être tranchée par l'observation.
3. L'Analyste rédige une spécification comportementale en mots originaux, avec preuves, rejeux et limites.
4. Après approbation, seul le `SPEC.md` approuvé est transféré vers l'environnement d'implémentation, qui reste techniquement séparé des observations et sorties d'analyse.

**ZipWonder ne doit pas être un clone visuel de 7-Zip.** Le nom, le logo, l'icône, les textes, les composants graphiques et le langage visuel doivent être originaux.

### Vision utilisateur

Une personne qui découvre ZipWonder doit immédiatement comprendre qu'il s'agit d'un archiveur moderne, professionnel, facile à utiliser et digne de confiance. L'application doit inspirer la qualité et la sécurité sans paraître compliquée ou surchargée.

---

## 2. Priorités du produit

Les priorités sont les suivantes. L'optimisation spéciale des lecteurs réseau et les benchmarks de vitesse face à 7-Zip sont **supprimés du périmètre**.

| Priorité | Objectif | Résultat attendu |
|---|---|---|
| 1 | Intégration Windows 11 | Actions « Compresser avec ZipWonder » et « Extraire ici » dans le nouveau menu contextuel, avec solutions de repli lorsque nécessaire |
| 2 | Expérience Linux complète | Même application Qt6, distribution AppImage/Flatpak et intégration Nautilus, Dolphin et Nemo |
| 3 | Style, identité et perception | Application visuellement aboutie, reconnaissable, cohérente et professionnelle ; priorité équivalente aux fonctionnalités majeures |
| 4 | Formats et architecture extensibles | Démarrer avec ZIP/TAR, mais concevoir dès le départ une architecture permettant d'ajouter 7z, RAR et d'autres formats sans réécrire l'application |
| 5 | Sécurité et fiabilité | Extraction sûre, gestion correcte des chemins et liens, protection contre les archives malveillantes et erreurs clairement présentées |

### Constats à vérifier pendant l'analyse

- Interface de 7-Zip jugée datée ou peu intuitive : https://www.g2.com/products/7z/reviews
- Problèmes rapportés avec le menu contextuel Windows 11 : https://www.ghisler.ch/board/viewtopic.php?p=425104
- Expérience graphique Linux à vérifier : https://linuxinsider.com/?p=88019
- Ces sources sont des pistes, pas des preuves définitives. Toute conclusion doit être vérifiée et documentée.

### Références sécurité à étudier

- CVE-2025-0411 : propagation du Mark-of-the-Web pour des archives imbriquées — https://nvd.nist.gov/vuln/detail/CVE-2025-0411
- CVE-2025-11001 / CVE-2025-11002 : vulnérabilités liées à l'extraction et aux liens symboliques dans des ZIP — https://www.tomshardware.com/tech-industry/cyber-security/7-zip-flaws-open-door-to-remote-code-execution
- ZipWonder doit prévoir une stratégie de vérification et de notification des mises à jour.

Ne jamais présenter ZipWonder comme « sécurisé » sur la seule base de l'intention de conception : les affirmations de sécurité doivent être soutenues par des tests et des limites documentées.

---

## 3. Formats d'archives : vision et stratégie

### Formats visés

L'architecture doit être extensible dès la première version. Le fait qu'un format soit prévu dans la vision ne signifie pas qu'il doit être implémenté immédiatement.

| Format / famille | Priorité envisagée | Remarques |
|---|---|---|
| ZIP | Version initiale | Création, lecture et extraction selon les capacités de la bibliothèque retenue |
| TAR | Version initiale | Prendre en charge les opérations pertinentes et les variantes compressées selon le périmètre validé |
| 7z | Évolution prévue | Ajouter via un backend indépendant et une bibliothèque dont la licence est vérifiée |
| RAR / RAR4 / RAR5 | Format cible confirmé pour ZipWonder | Prévoir la détection, l'affichage du contenu et l'extraction via un backend indépendant autorisé. Gérer les archives multi-volumes et chiffrées uniquement si le backend retenu les prend réellement en charge. La lecture, l'inspection et l'extraction RAR sont des objectifs fonctionnels confirmés pour une étape dédiée après le moteur initial ZIP/TAR. La création d'archives RAR reste désactivée tant qu'une solution explicitement autorisée et redistribuable n'a pas été validée. |
| TAR.GZ / TGZ | Évolution prévue | Combinaison TAR + Gzip, à gérer sans dupliquer inutilement le moteur TAR |
| TAR.BZ2 / TBZ2 | Évolution prévue | Combinaison TAR + Bzip2 |
| TAR.XZ / TXZ | Évolution prévue | Combinaison TAR + XZ |
| TAR.ZST / TZST | Évolution à étudier | Combinaison TAR + Zstandard |
| GZ, BZ2, XZ, Zstandard seuls | Évolution à étudier | Formats de compression de flux/fichiers, à distinguer des conteneurs d'archives |
| Autres formats (par exemple CPIO ou ISO) | À évaluer | Seulement si cela apporte une vraie valeur aux utilisateurs et si les licences et spécifications sont maîtrisées |

### Architecture à prévoir dès le départ

- Créer une couche d'abstraction pour les formats : l'interface utilisateur ne doit pas dépendre directement des détails d'un format précis.
- Chaque format doit être implémenté derrière un adaptateur/backend indépendant.
- Prévoir un registre des formats et une déclaration de capacités : lister le contenu, lire les métadonnées, extraire, créer, modifier, chiffrer, gérer les archives multi-volumes, etc.
- Toutes les capacités ne sont pas garanties pour tous les formats. L'interface doit afficher uniquement les actions réellement disponibles pour le format ouvert.
- Éviter une architecture de plugins dynamiques compliquée tant qu'elle n'est pas nécessaire. Une interface interne stable et des adaptateurs séparés suffisent au début.
- Les variantes TAR compressées doivent réutiliser le moteur TAR et des couches de compression, plutôt que devenir des implémentations entièrement séparées.
- Ajouter un format ne doit pas obliger à réécrire l'interface principale, la progression ou la logique commune d'extraction sûre.

### Règles de licence et de dépendances

- Vérifier la licence de chaque bibliothèque, de ses dépendances et de chaque fonctionnalité utilisée avant intégration.
- Vérifier les droits séparément pour lire/extraire et créer/modifier un format.
- Ne pas présumer que toutes les fonctionnalités RAR ou 7z sont disponibles sous les mêmes conditions.
- **RAR :** la lecture, l'inspection et l'extraction constituent un objectif fonctionnel confirmé, à intégrer dans un jalon dédié après le moteur ZIP/TAR initial. Étudier notamment les variantes RAR4 et RAR5, les archives multi-volumes et le chiffrement, sans promettre une capacité avant de l'avoir testée. La création RAR ne doit pas être annoncée ni développée tant qu'une solution explicitement autorisée pour créer et redistribuer des archives RAR n'a pas été vérifiée. La licence UnRAR interdit notamment d'utiliser son code pour recréer l'algorithme de compression RAR propriétaire ; cette restriction doit être respectée. Références à examiner : https://www.rarlab.com/license.htm, https://www.rarlab.com/rar_add.htm et https://www.rarlab.com/technote.htm. Vérifier les licences réelles de la version et de la bibliothèque retenues avant toute intégration ; ce brief ne constitue pas un avis juridique.
- Ne pas utiliser le code source, les bibliothèques ou le binaire de 7-Zip comme raccourci d'implémentation.
- Si une licence ou une capacité est incertaine, consigner le point dans « Inconnues » et ne pas activer la fonctionnalité avant clarification.

---

## 4. Règles clean-room, légales et éthiques (obligatoires)

### Interdiction absolue concernant le code source de 7-Zip

**L'agent chargé d'implémenter ZipWonder ne doit jamais consulter, télécharger, ouvrir, utiliser, copier, adapter ou prendre comme modèle le code source de 7-Zip.** Cette interdiction est absolue.

Cela inclut :

- le dépôt source officiel de 7-Zip ;
- les fichiers source, headers et commentaires ;
- le pseudocode, le code décompilé et les listings d'assemblage issus de 7-Zip ;
- les solutions d'implémentation ou recettes internes dérivées de ces artefacts ;
- l'utilisation de ces éléments pour concevoir une classe, un algorithme ou une structure interne de ZipWonder.

L'analyse comportementale se limite à l'observation du programme binaire dans la VM prévue. Une observation est une donnée sur un comportement externe, pas un modèle d'implémentation à reproduire. ZipWonder définit sa propre politique et son propre code.

### Deux espaces et deux rôles réellement séparés

La séparation est technique, pas seulement conversationnelle.

**Espace A — Analyste**

- Workspace indépendant : `zipwonder-analysis/`, hors du dépôt GitHub de ZipWonder.
- Accès à la VM, au binaire officiel, aux fiches d'expériences, aux captures, aux notes brutes et, si nécessaire, aux sorties REA/Ghidra.
- Produit un `SPEC.md` factuel en langage original, puis le soumet à validation.
- Ne produit pas le code de ZipWonder.

**Espace B — Implémenteur**

- Dépôt Git séparé : `zipwonder/`.
- Claude Code reçoit uniquement le brief approuvé, le `SPEC.md` validé, les normes publiques, la documentation officielle et les bibliothèques dont les licences ont été vérifiées.
- Aucun accès au workspace Analyste, à la VM d'analyse, aux notes brutes, aux sorties REA/Ghidra, aux pseudocodes ou aux décompilations.

**Contrôle d'accès :** ne considère jamais deux conversations Claude Code comme une séparation suffisante si le même compte Windows peut lire les deux dossiers. Utilise des comptes Windows distincts, des ACL NTFS adaptées et/ou des machines virtuelles séparées. Le compte d'implémentation ne doit pas disposer des permissions de lecture sur `zipwonder-analysis/`. Ne monte pas le dossier d'analyse dans l'espace d'implémentation. N'utilise pas `--add-dir` pour donner à Claude Code accès à l'espace Analyste.

Si cette séparation ne peut pas être garantie, suspends toute implémentation et explique le blocage. Une instruction « oublie les résultats précédents » n'est jamais suffisante.

### Sources autorisées pour l'implémentation

- `SPEC.md` approuvé, rédigé avec des mots originaux et débarrassé de tout pseudocode ou détail d'implémentation privée ;
- spécifications publiques des formats (ZIP, TAR, RAR lorsque publiées et utilisables légalement, etc.) ;
- documentations officielles Qt, Windows, Linux et des API concernées ;
- bibliothèques tierces indépendantes après vérification de leurs licences et capacités ;
- code développé spécifiquement pour ZipWonder.

### Autres règles

- Vérifier les licences applicables sans ouvrir le code source de 7-Zip.
- Les noms, icônes, textes et le design de ZipWonder doivent être originaux ; ne pas imiter la marque ni l'interface de 7-Zip.
- Ne pas publier le binaire de 7-Zip et ne contourner aucune protection.
- En cas de doute juridique, suspendre la réutilisation concernée et consigner la question. Ce brief ne constitue pas un avis juridique.

---

## 5. Sécurité et fiabilité

- Tout test d'archives piégées ou de vulnérabilités se fait uniquement dans une machine virtuelle isolée avec snapshot.
- Les archives de test malveillantes sont fabriquées par le propriétaire du projet pour tester ZipWonder ; ne pas télécharger ni exécuter des archives inconnues.
- Normaliser et contrôler strictement les chemins avant toute écriture.
- Refuser les chemins qui sortent du dossier d'extraction choisi, y compris après résolution des chemins et prise en compte des séparateurs propres à chaque système.
- Définir une politique explicite pour les liens symboliques, liens physiques, chemins absolus, chemins relatifs dangereux, noms dupliqués et fichiers spéciaux.
- Éviter les écritures partielles visibles : utiliser une stratégie temporaire et de validation finale lorsque c'est pertinent ; nettoyer correctement après une annulation ou une erreur.
- Étudier et tester la propagation du Mark-of-the-Web sous Windows, y compris pour les archives imbriquées lorsque cela s'applique.
- Tester les archives tronquées, corrompues, volumineuses, imbriquées et contenant des noms inhabituels.
- Les erreurs doivent être compréhensibles et indiquer une action possible sans exposer inutilement des détails techniques dangereux.

---

## 6. Design et expérience visuelle — priorité absolue du produit

**Le design est une priorité centrale de ZipWonder.** L'utilisateur considère que l'apparence et l'expérience visuelle sont déterminantes. Ne traite donc jamais le design comme une simple couche décorative, ni comme une tâche que l'on ferait rapidement à la fin du développement.

L'objectif n'est pas seulement d'obtenir une interface « moderne » ou « propre ». ZipWonder doit avoir un design réellement intéressant : distinctif, mémorable, harmonieux, agréable à regarder et extrêmement soigné dans son utilisation quotidienne. Le résultat ne doit pas ressembler à une interface générique produite automatiquement par une IA, à une application Qt laissée avec ses widgets par défaut, ni à une copie de 7-Zip, WinRAR ou d'un autre produit.

### Liberté créative et responsabilité de l'agent

- Prends une véritable initiative créative. Ne demande pas à l'utilisateur de définir chaque couleur, chaque bouton ou chaque détail graphique.
- Ne lance pas un long questionnaire de design. L'utilisateur demande avant tout un résultat visuel intéressant ; propose des idées concrètes et montre-les.
- Explore des directions visuelles originales et recommande celle qui donne le produit le plus fort, en expliquant brièvement pourquoi.
- Présente des maquettes ou prototypes visuels réels de la fenêtre principale et des parcours importants, plutôt que de longues descriptions abstraites.
- Tu peux proposer plusieurs concepts au départ, mais limite les choix à quelques propositions réellement différentes et bien exécutées. Ne multiplie pas les variantes superficielles.
- Attends l'approbation de l'utilisateur avant de figer la direction de marque et le design system complet.
- Une fois la direction approuvée, prends en charge les décisions détaillées de cohérence graphique sans demander une validation pour chaque petit composant.
- Challenge une demande si elle nuit à la lisibilité, à l'accessibilité, à la cohérence ou à la qualité du produit ; explique le problème et propose une meilleure solution.

### Ce que le design doit accomplir

Le design doit donner une impression immédiate de qualité et posséder une personnalité reconnaissable. Il doit rester utilisable pour quelqu'un qui veut simplement extraire un fichier, tout en donnant une impression de finition supérieure à celle d'un utilitaire technique ordinaire.

Priorités visuelles :

1. Une composition de fenêtre forte et équilibrée, avec une hiérarchie visuelle évidente.
2. Une typographie soignée, des proportions maîtrisées et des espacements cohérents.
3. Une palette de couleurs distinctive et utilisée avec discipline.
4. Des icônes cohérentes, lisibles et dessinées ou sélectionnées dans un même langage visuel.
5. Des composants personnalisés et raffinés : boutons, barres d'outils, menus, onglets, listes, panneaux, dialogues et notifications.
6. Des détails d'interaction de qualité : survol, focus, sélection, glisser-déposer, transitions, progression et retours d'action.
7. Des thèmes clair et sombre conçus comme deux expériences complètes, pas comme une inversion automatique.
8. Une adaptation soignée aux différentes tailles d'écran, densités et facteurs de mise à l'échelle.

Les effets visuels (dégradés, transparences, flou, ombres, animations ou textures) ne sont pas obligatoires. Utilise-les uniquement lorsqu'ils renforcent l'identité et n'affectent ni la performance ni la lisibilité. Évite les effets gratuits et les tendances visuelles copiées sans réflexion.

### Parcours et écrans à rendre particulièrement beaux

- **Première ouverture :** un accueil qui donne immédiatement une impression positive et explique les actions essentielles.
- **Fenêtre principale :** navigation, contenu d'archive, fichiers, métadonnées et aperçu facultatif ; c'est l'écran le plus important et il doit recevoir une attention particulière.
- **Compression :** sélection de fichiers, choix du format, destination et options avancées clairement organisées.
- **Extraction :** choix de destination, aperçu du contenu, conflits de fichiers et avertissements de sécurité compréhensibles.
- **Progression :** état visuel élégant et informatif, progression, pause et annulation.
- **Résultat :** confirmation de succès ou échec, avec une prochaine action évidente.
- **États secondaires :** listes vides, chargement, erreurs, paramètres, mises à jour, menus contextuels et notifications.

### Cohérence de marque

- Concevoir un logo et une icône d'application originaux pour **ZipWonder**.
- Définir une palette, une typographie, une iconographie, une grille d'espacement, des rayons, bordures et règles d'élévation cohérents.
- Donner aux textes d'interface une voix concise, claire et humaine.
- Maintenir la même personnalité dans l'application, l'icône du système, le README, les captures d'écran et les supports de présentation.
- Ne pas utiliser de fausses maquettes qui laissent croire qu'une fonctionnalité non développée existe déjà.

### Qualité d'exécution et validation

Le design doit être vérifié dans l'application réellement compilée, pas uniquement dans des maquettes. Les captures doivent provenir autant que possible du vrai logiciel.

Avant de considérer un écran comme terminé :

1. Vérifier l'alignement, la hiérarchie, les espacements, les contrastes et la cohérence des composants.
2. Vérifier les états normal, hover, focus, sélection, désactivé, chargement, succès et erreur lorsqu'ils s'appliquent.
3. Tester les thèmes clair et sombre séparément.
4. Vérifier la lisibilité dans les langues française et anglaise, puis l'arabe avec un vrai support RTL.
5. Tester le redimensionnement de fenêtre, la mise à l'échelle et la navigation clavier.
6. Demander à quelques personnes de découvrir l'application et recueillir leur première impression ainsi que les points qui paraissent confus ou peu soignés.

**Critère de refus :** même si toutes les fonctions marchent, le jalon UI ne doit pas être déclaré terminé si ZipWonder paraît banal, amateur, incohérent, surchargé ou visuellement inférieur au niveau de qualité visé.

### Livrables de design

Prévoir un dossier `design/` qui contient progressivement :

- `DESIGN_DIRECTION.md` — direction créative retenue et raisons du choix ;
- `DESIGN_TOKENS.md` — couleurs, typographie, espacements, rayons et règles communes ;
- `COMPONENTS.md` — composants et états visuels ;
- `BRAND_ASSETS/` — logo, icônes et ressources originales ;
- `mockups/` — prototypes et captures de validation.

Ne retarde pas inutilement le projet en produisant une documentation de design volumineuse : ces fichiers doivent guider le développement et rester proportionnés aux besoins réels.

---

## 7. Exigences fonctionnelles de l'application

| Zone | Exigence |
|---|---|
| Fenêtre principale | Navigation claire, contenu de l'archive et panneau d'aperçu optionnel |
| Premier usage | Deux actions majeures : **Compresser** et **Extraire** |
| Préréglages | « Plus petit », « Plus rapide », « Chiffré », « Partager » lorsque le format et les bibliothèques le permettent |
| Recherche | Palette de commandes (`Ctrl+K`) pour retrouver les actions principales |
| Glisser-déposer | Déposer des fichiers pour créer une archive ; déposer une archive pour l'ouvrir |
| Formats | Afficher les formats et opérations réellement disponibles selon les backends installés |
| Progression | Progression, pause et annulation ; vitesse et temps restant seulement si ces valeurs peuvent être estimées correctement |
| Erreurs | Messages clairs : cause compréhensible et prochaine action possible |
| Apparence | Design system original, thèmes clair/sombre, icônes cohérentes, libellés, texte redimensionnable et navigation clavier |
| Langues | Français, anglais et arabe avec RTL complet |
| Mises à jour | Vérification et notification des mises à jour, avec comportement transparent et contrôlable par l'utilisateur |

---

## 8. Intégrations système

### Windows 11

- Étudier l'extension shell COM (`IExplorerCommand`) et l'enregistrement via un package MSIX sparse, si la documentation Microsoft actuelle confirme que cette solution convient.
- Prévoir une solution de repli adaptée aux versions de Windows ciblées et à l'ancien menu contextuel.
- Tester dans une VM Windows propre : fichier, dossier et multi-sélection.
- Lire la documentation Microsoft actuelle avant l'implémentation ; ne pas supposer que les mécanismes ou politiques n'ont pas changé.

### Linux

- Construire la même application Qt6 pour Linux.
- Étudier AppImage et Flatpak.
- Prévoir les intégrations Nautilus, le service menu Dolphin et les actions Nemo.
- Tester sur des environnements GNOME, KDE et Linux Mint, ainsi que sous X11 et Wayland lorsque pertinent.

---

## 9. Tests d'acceptation

| # | Exigence | Condition de réussite |
|---|---|---|
| 1 | Clean-room | L'implémenteur n'a accès ni au code source de 7-Zip, ni aux décompilations, ni aux sorties brutes d'analyse ; il travaille avec la spécification approuvée et les sources autorisées |
| 2 | Formats initiaux | ZIP et TAR peuvent être créés/lus/extraits selon la matrice de capacités annoncée ; les archives invalides sont gérées proprement |
| 3 | Extensibilité et RAR | L'architecture accueille un backend RAR indépendant ; la lecture/liste/extraction RAR fonctionne seulement après validation de sa bibliothèque, de sa licence et des tests. La création RAR reste désactivée sans autorisation explicite. Un nouveau backend ne nécessite pas de réécrire l'interface principale |
| 4 | Menu Windows 11 | Actions visibles et fonctionnelles pour fichier, dossier et multi-sélection dans le menu prévu |
| 5 | GUI Linux | Application lançable depuis l'AppImage ; intégrations de gestionnaires de fichiers testées sur les environnements ciblés |
| 6 | Progression / annulation | L'annulation arrête le travail rapidement, nettoie les éléments temporaires et ne laisse pas d'archive finale corrompue présentée comme valide |
| 7 | Utilisabilité | Trois personnes ne connaissant pas ZipWonder peuvent compresser et extraire un dossier sans aide importante |
| 8 | Perception visuelle | L'interface respecte le design system validé, paraît cohérente et professionnelle, et les nouveaux utilisateurs identifient rapidement les actions principales |
| 9 | Sécurité | Les tests d'archives fabriquées couvrent les chemins sortants, liens, archives imbriquées, données corrompues et marquage de sécurité applicable |
| 10 | Transparence des formats | L'application n'affiche pas une capacité de création, extraction ou chiffrement qu'un backend ne prend pas réellement en charge |

Aucun benchmark de performance réseau ni objectif de supériorité de vitesse face à 7-Zip n'est demandé.

---

## 10. Structure des espaces de travail et du dépôt GitHub

### Espace Analyste — hors du dépôt public/privé ZipWonder

```text
zipwonder-analysis/             # workspace séparé, non poussé vers GitHub ZipWonder
├── SPEC.md                     # spécification de travail, puis version approuvée à transmettre
└── analysis/
    ├── tests/                  # fiches Q1-Q3, scripts et archives de test fabriquées
    ├── observations/           # captures, notes et journaux bruts
    └── tools-output/            # sorties REA/Ghidra éventuelles — jamais transmises à l'Implémenteur
```

### Dépôt d'implémentation ZipWonder

```text
zipwonder/
├── CLAUDE.md                   # instructions persistantes courtes pour Claude Code
├── ZIPWONDER_BRIEF_CLAUDE_CODE_PRO.md  # brief détaillé du produit et de ses règles
├── README.md                   # présentation publique, fonctionnalités réelles et captures
├── PROJECT_STATE.md            # jalon courant, décisions, limites et prochaines actions
├── CHANGELOG.md                # historique des changements livrés
├── SPEC.md                     # uniquement la copie approuvée et nettoyée de la spécification
├── .gitignore
├── .editorconfig
├── .github/
│   ├── workflows/              # CI ajoutée lorsque le projet peut réellement être compilé
│   ├── ISSUE_TEMPLATE/
│   └── PULL_REQUEST_TEMPLATE.md
├── .claude/
│   └── rules/                  # règles ciblées de sécurité, tests et style si nécessaire
├── docs/
│   ├── architecture/
│   ├── decisions/              # ADR : décisions d'architecture
│   ├── security/
│   ├── development/
│   └── licenses/               # inventaire des dépendances et licences
├── design/
│   ├── brand/
│   ├── concepts/
│   ├── prototypes/
│   ├── tokens/
│   └── screenshots/
├── assets/
│   ├── icons/
│   ├── images/
│   └── branding/
├── src/
│   ├── app/
│   ├── core/
│   ├── formats/
│   │   ├── zip/
│   │   ├── tar/
│   │   ├── rar/                # uniquement après vérification de licence/capacités
│   │   └── ...                 # futurs backends après validation
│   ├── compression/
│   ├── security/
│   ├── services/
│   ├── ui/
│   └── platform/
│       ├── windows/
│       └── linux/
├── shell/
│   ├── windows/
│   └── linux/
├── tests/
│   ├── formats/
│   ├── security/
│   ├── ui/
│   └── integration/
├── scripts/
├── packaging/
├── CMakeLists.txt
└── CMakePresets.json
```

**Interdiction :** ne crée pas de dossier `analysis/` dans le dépôt `zipwonder/`. Ne copie aucune sortie brute, capture de reverse engineering, archive malveillante ou donnée de VM dans le dépôt GitHub.

### Modèle de `SPEC.md`

```markdown
# Spécification ZipWonder (rédigée avec mes propres mots)

## Périmètre et méthode
- Origine de l'observation : comportement observable du binaire / documentation publique
- Méthode : boîte noire par défaut ; REA/Ghidra uniquement pour une question précise non tranchée
- Limites de l'observation :

## Comportements observés
| # | Question | Comportement | Preuve | Confiance / limite | Rejoué ? |
|---|----------|--------------|--------|-------------------|---------|
| 1 | | | | | |

## Décisions de conception ZipWonder
| # | Décision | Raison | Source autorisée |
|---|----------|--------|------------------|

## Formats et capacités
| Format | Lister | Extraire | Créer | Chiffrer | Backend/licence vérifiés |
|--------|--------|---------|-------|----------|--------------------------|

## Inconnues
- (ce qui n'a pas pu être prouvé ou doit être vérifié)
```

Ne jamais inclure de code source, pseudocode décompilé, listing d'assemblage ou extrait de 7-Zip dans `SPEC.md`. La spécification décrit des comportements observables avec des mots originaux ; elle ne retranscrit pas la logique interne du programme.

---

## 11. Méthode de travail en Vibe Coding

Aucun calendrier fixe en semaines n'est imposé. La progression dépend des résultats, de la validation et des difficultés réellement rencontrées.

L'agent doit se comporter à la fois comme un ingénieur logiciel expérimenté et comme un professeur :

1. Expliquer simplement l'objectif du jalon et les notions nécessaires avant les changements importants.
2. Présenter le plan technique, les alternatives et les compromis.
3. Challenger les idées de l'utilisateur avec respect : signaler les choix faibles, risqués, inutiles ou disproportionnés et proposer une meilleure option.
4. Expliquer les fichiers, composants et responsabilités créés ; ne pas générer une architecture complexe sans raison.
5. Implémenter par petites étapes cohérentes.
6. Exécuter les tests et montrer les résultats réels ; ne jamais prétendre qu'un test a réussi s'il n'a pas été exécuté.
7. Signaler clairement les limites, hypothèses, dépendances et points non vérifiés.
8. Présenter un bilan compréhensible et attendre l'accord de l'utilisateur avant de démarrer le jalon suivant.

Le vibe coding accélère la production, mais ne remplace ni la validation, ni les tests, ni la compréhension de l'architecture.

---

## 12. Jalons de construction (sans dates fixes)

Aucun calendrier artificiel en semaines. La progression dépend des résultats réellement obtenus et des validations du propriétaire.

| Jalon | Résultat attendu | Validation requise |
|---|---|---|
| M0 — Audit de l'environnement | Audit en lecture seule de Windows, CPU, RAM, disque, Hyper-V, Git, GitHub CLI, Claude Code, Node/npm et REA ; aucun changement système | Validation du rapport M0 |
| M1 — Préparation de la VM | VM Windows 11 Gen 2 isolée, snapshots et provenance du binaire officiel vérifiés | Validation de la configuration VM avant installation/expérimentation |
| M2 — Expériences Q1-Q3 | Menu contextuel, conflits de fichiers et chemins dangereux observés en boîte noire ; tests rejoués et preuves conservées | Validation des fiches et des résultats |
| M3 — Spécification | `SPEC.md` nettoyé, incertitudes et décisions propres à ZipWonder séparées | Approbation explicite de `SPEC.md` et de la séparation clean-room |
| M4 — Design et architecture | Jusqu'à trois directions visuelles, prototypes réels, design system approuvé, architecture Qt6/C++ justifiée | Approbation de la direction visuelle et de l'architecture |
| M5 — Fondations techniques | Projet CMake/Qt6 compilable, conventions, tests, journalisation et CI minimale | Revue du code, compilation et tests exécutés |
| M6 — Moteur initial | ZIP/TAR, abstraction des formats, extraction sûre, progression et annulation | Tests fonctionnels et de sécurité initiaux |
| M7 — Interface produit | Parcours essentiels et écrans réels conformes au design approuvé | Revue visuelle de l'application compilée et tests utilisateurs |
| M8 — Intégration Windows | Menu contextuel, installateur et intégration Windows 11 | Tests dans la VM Windows |
| M9 — Linux et formats supplémentaires | Portage Linux, AppImage/Flatpak, intégrations file manager ; ajout 7z/RAR selon capacités et licences | Validation par OS, format et opération |
| M10 — Livraison | Documentation, captures authentiques, tests de régression, packaging et release | Revue finale et autorisation de publication |

Chaque jalon se termine par un rapport : changements, fichiers, décisions, tests réellement exécutés, limites, commits et état du push. Ne commence pas le jalon suivant sans validation.

---

## 13. Claude Code Pro, REA et Ghidra — workflow officiel

### Rôle de Claude Code

**Claude Code est l'agent principal de ZipWonder.** Il travaille dans le dépôt local, lit les documents du projet, explique les choix, prépare les plans, écrit le code original, exécute les tests, relit les diffs, met à jour la documentation et aide à maintenir Git/GitHub.

L'utilisateur dispose de l'abonnement Claude Pro et souhaite utiliser Claude Code avec l'authentification de son compte Claude. Le plan Pro inclut Claude Code, mais son usage partage les limites du plan avec les autres usages Claude. Le plan Pro ne comprend pas l'utilisation de l'API via Claude Console : ne configure pas de clé API ni de facturation API à moins que l'utilisateur le demande explicitement.

Sources à vérifier au moment de l'utilisation :
- Plan Pro : https://support.claude.com/fr/articles/8325606-qu-est-ce-que-le-plan-pro
- Claude Code avec Pro : https://support.claude.com/fr/articles/11145838-utiliser-claude-code-avec-votre-plan-pro-max-ou-ultra
- Documentation Claude Code : https://code.claude.com/docs/en/overview

### Instructions persistantes : `CLAUDE.md`

Claude Code utilise `CLAUDE.md` comme fichier d'instructions de projet. Le dépôt doit contenir un `CLAUDE.md` court à sa racine. Il doit donner les règles permanentes, la priorité du clean-room, le workflow Git, les limites d'exécution et le chemin vers ce brief détaillé.

Garde `CLAUDE.md` concis (objectif : moins de 200 lignes). Ne copie pas l'intégralité de ce brief dans `CLAUDE.md` : Claude Code doit lire le brief détaillé lorsqu'il démarre une tâche ZipWonder, mais il ne faut pas charger inutilement un long document en permanence.

Utilise `.claude/rules/` pour des règles ciblées (par exemple sécurité, formatage C++, tests) seulement lorsqu'elles deviennent utiles. Ne crée pas des permissions trop larges dans `.claude/settings.json`. N'autorise jamais globalement toutes les commandes Bash/PowerShell, les suppressions ou les opérations système.

Documentation officielle : https://code.claude.com/docs/en/memory

### Vérification initiale de Claude Code

Sur le poste Windows du propriétaire, commencer par des contrôles en lecture seule :

```powershell
claude --version
claude doctor
```

Dans une session Claude Code, vérifier notamment :

```text
/status
/mcp
/plugin
```

La disponibilité exacte des commandes peut évoluer avec la version de Claude Code ; vérifier l'aide intégrée et la documentation actuelle au moment de l'exécution.

Ne prétends jamais que Claude Code est installé, authentifié ou opérationnel avant d'avoir observé le résultat correspondant.

### REA — outil externe d'analyse

Dépôt officiel : https://github.com/morluto/rea

REA est un serveur MCP et un ensemble de workflows d'analyse. Il n'est pas une dépendance de ZipWonder et ne doit pas être intégré au binaire livré.

**Voie recommandée pour Claude Code : utiliser le plugin officiel REA.** Dans l'interface interactive Claude Code, suivre les commandes publiées dans la documentation REA actuelle. La documentation consultée indique :

```text
/plugin marketplace add morluto/rea
/plugin install rea@rea
```

Après installation, redémarrer ou reconnecter Claude Code si demandé, puis vérifier l'état avec `claude plugin list` et `/mcp` dans Claude Code.

**Ne combine pas le plugin avec une deuxième inscription MCP via `npx rea-agents setup --client claude_code`.** Choisir une seule voie pour éviter deux serveurs REA concurrents. Ne pas installer REA depuis un dépôt homonyme ou un package non officiel.

Sources officielles à relire avant l'installation :
- Dépôt : https://github.com/morluto/rea
- Guide d'installation : https://github.com/morluto/rea/blob/main/docs/getting-started/installation.md
- Cibles prises en charge : https://github.com/morluto/rea/blob/main/docs/reference/supported-targets.md

Le plugin REA fournit le MCP et ses instructions de workflow, mais ne met pas nécessairement le CLI `rea` sur le PATH et n'installe pas Ghidra. Il ne vérifie pas à lui seul que le moteur natif est prêt.

La documentation REA consultée indique comme prérequis Node.js 22.x à partir de 22.23.4, 24.x à partir de 24.22.1 ou 26.12.1+, avec npm. **Ces versions doivent être revalidées dans le guide REA actuel avant installation**, car elles peuvent évoluer.

Pour un plugin uniquement, vérifie son état dans Claude Code (`claude plugin list`, puis `/mcp`). Le diagnostic `rea doctor --client claude_code` ne voit pas nécessairement l'état possédé par le plugin ; ne lance pas une réparation `rea setup` simplement parce que ce diagnostic indique `missing` pour un plugin-only setup.

### Ghidra et moteur natif REA

Ghidra est un moteur d'analyse natif installé séparément. La documentation REA consultée indique un support Ghidra 12.x à partir de 12.2, avec un JDK complet 64 bits conforme aux bornes de la version installée ; Ghidra 12.2 déclare JDK 25 ou supérieur. Ces valeurs sont des repères, pas des constantes : relire la documentation REA et Ghidra avant installation.

La documentation REA consultée classe le support Ghidra sous Windows x64 comme expérimental P0. Le support Linux/macOS y est plus établi. Le poste du propriétaire est Windows 11 Pro : Claude Code doit signaler cette limite et ne pas promettre que le provider Windows fonctionnera. Puisque la boîte noire est la méthode par défaut, l'analyse ne doit pas être bloquée par Ghidra si les questions peuvent être résolues sans lui.

Lorsque Ghidra est installé, vérifier les chemins et versions réellement présents. Exemple PowerShell, à adapter uniquement après validation des prérequis :

```powershell
$env:GHIDRA_INSTALL_DIR = "C:\tools\ghidra_<version>_PUBLIC"
$env:JAVA_HOME = "C:\Program Files\Java\jdk-<version>"
```

Les variables doivent être visibles par le processus qui lance le serveur MCP, et pas uniquement par un terminal distinct. Pour diagnostiquer le provider depuis le terminal, utiliser la version `rea-agents` exactement épinglée par le plugin installé, telle qu'indiquée dans son manifeste ou sa documentation :

```powershell
npx -y rea-agents@<version-epinglee> doctor --provider ghidra --json
```

Ne remplace pas `<version-epinglee>` par une version inventée. Sinon, demande au serveur MCP de fournir l'état de disponibilité du provider via `binary_session` et lis `result.tool_availability`. Seul un résultat positif valide l'état du provider.

### Boîte noire d'abord

L'analyse Windows de 7-Zip suit les tests approuvés Q1-Q3 en boîte noire. REA/Ghidra sont réservés aux questions précises non tranchées après ces expériences. Les résultats détaillés restent dans `zipwonder-analysis/` et ne sont jamais transmis à l'implémenteur.

---

## 14. Git et GitHub — workflow obligatoire

Git doit être utilisé tout au long du projet, pas seulement à la fin. Le dépôt d'implémentation ZipWonder est distinct du workspace Analyste.

### Identité et audit initial

Vérifier avant toute initialisation :

```powershell
git --version
git config --get user.name
git config --get user.email
gh --version
gh auth status
```

Ne jamais inventer le nom ou l'adresse Git de l'utilisateur. Si une configuration manque, indiquer comment la configurer et demander la valeur confirmée.

### Dépôt GitHub

Nom proposé : `zipwonder`

Description proposée :

> A design-first, cross-platform archive manager built with C++ and Qt6, focused on beautiful UX, secure extraction and extensible archive format support.

Topics proposés : `cpp`, `qt6`, `archive-manager`, `desktop-application`, `windows`, `linux`, `zip`, `tar`, `rar`, `7z`.

Par défaut, proposer un dépôt **privé**. Ne crée pas, ne publie pas et ne rends pas public le dépôt sans autorisation explicite. Si l'utilisateur veut le créer via GitHub CLI, vérifier l'authentification puis montrer la commande proposée avant exécution.

### Branches et commits

- `main` : branche stable.
- `feat/<sujet>` : fonctionnalité.
- `fix/<sujet>` : correction.
- `docs/<sujet>` : documentation.
- `design/<sujet>` : travail visuel.

Avant tout travail Git important :

```powershell
git status
```

Avant commit : examiner le diff et exécuter :

```powershell
git diff --check
git diff --staged
```

Utiliser des messages Conventional Commits clairs, par exemple :

- `docs: add initial ZipWonder project brief`
- `design: establish approved visual direction`
- `feat(core): add safe ZIP extraction`
- `test(security): cover archive path traversal`
- `fix(shell): correct Windows context menu registration`

Ne jamais écraser le travail utilisateur, utiliser `git reset --hard`, `git clean -fd`, forcer un push ou réécrire l'historique sans autorisation explicite. Ne jamais déclarer un commit ou push réussi sans vérifier le résultat.

### Fichiers interdits au dépôt GitHub

Ne jamais pousser :

- `zipwonder-analysis/` ou ses sous-dossiers ;
- sorties brutes REA/Ghidra ;
- notes et captures confidentielles de reverse engineering ;
- archives de test piégées ;
- images de disques VM, checkpoints ou exports de VM ;
- identifiants, clés, tokens, fichiers `.env` ou secrets ;
- fichiers de build ou temporaires volumineux.

Créer `.gitignore` avant d'ajouter des fichiers générés. Vérifier le contenu du commit avant chaque push.

### Documentation GitHub

Le `README.md` doit expliquer : vision du produit, statut réel, fonctionnalités disponibles, formats et capacités réellement testés, captures authentiques, architecture, stack, build, tests, sécurité, licences, feuille de route et contribution.

Maintenir `CHANGELOG.md`, `PROJECT_STATE.md` et des ADR dans `docs/decisions/`. Les badges CI ne sont ajoutés que lorsqu'un workflow réel existe. Les fonctionnalités planifiées doivent être étiquetées « planned » ou « not implemented ».

---

## 15. Première tâche pour Claude Code — M0, préparation uniquement

Le propriétaire a confirmé les éléments suivants concernant son PC :

- Windows 11 Professionnel ;
- version 23H2 ;
- build communiqué : 22631.6199 ;
- virtualisation matérielle : activée ;
- Hyper-V est le choix préféré, mais ses quatre prérequis, son état d'installation et sa disponibilité réelle restent à vérifier.

Ne redemande pas ces informations déjà fournies. Il reste à vérifier : modèle CPU, RAM totale, espace libre, prérequis Hyper-V, fonctionnalité Hyper-V installée/activée, état des mises à jour Windows, Git, GitHub CLI, authentification GitHub, Claude Code, Node/npm et plugin REA.

### Mission M0 — audit en lecture seule

1. Confirme que tu as lu le brief en résumant ZipWonder, la priorité du design, la règle clean-room, le rôle de Claude Code et celui de REA.
2. Vérifie la version de Claude Code, son diagnostic, sa connexion au compte Claude et son état de plugins. N'affiche ni ne copie de secrets.
3. Vérifie Git, l'identité Git configurée, GitHub CLI et son authentification sans les modifier.
4. Vérifie Node.js/npm et les exigences REA actuelles.
5. Vérifie l'édition/build Windows, les ressources CPU/RAM/espace disque, les quatre prérequis Hyper-V et l'état de la fonctionnalité Hyper-V.
6. Signale que Windows 11 23H2 Pro doit faire l'objet d'une vérification de support/mise à jour. Ne mets pas Windows à jour automatiquement.
7. Vérifie l'installation du plugin officiel REA dans Claude Code. S'il manque, donne les commandes officielles et attends l'approbation avant installation.
8. Ne configure ou n'installe pas Ghidra à ce stade. Vérifie seulement les prérequis et la compatibilité documentée ; rappelle la limite expérimentale Windows x64 de REA.
9. Propose les paramètres Hyper-V de la VM à partir des ressources mesurées, mais ne crée pas la VM et n'active aucune fonctionnalité Windows sans approbation.
10. Propose la création du dépôt `zipwonder` en privé, mais ne le crée pas et ne pousse aucun fichier sans autorisation explicite.
11. Prépare un rapport `M0_ENVIRONMENT_REPORT.md` dans le workspace de préparation approprié, en indiquant chaque contrôle comme `verified`, `not verified`, `missing` ou `blocked`.

### Interdictions durant M0

- Aucune implémentation C++/Qt6.
- Aucun test d'archive Q1-Q3 exécuté.
- Aucun téléchargement de 7-Zip.
- Aucun téléchargement ou installation de Ghidra.
- Aucune création de VM ou modification de Windows.
- Aucun `git init`, commit, push ou création de dépôt GitHub sans approbation.
- Aucune création d'archive de test malveillante à ce stade.

### Expériences Q1-Q3 déjà approuvées en principe, exécution encore en attente

Le plan des questions Q1-Q3 est approuvé avec les corrections ci-dessous. Cela autorise la préparation des fiches et scripts, pas leur exécution immédiate. L'exécution attend que la VM isolée soit prête et une validation explicite du début des expériences.

**Q1 — Menu contextuel Windows 11**

- Utiliser l'installateur officiel Windows x64 de 7-Zip dans la VM pour disposer de l'enregistrement de l'extension shell ; ne pas utiliser le paquet « Extra » console comme substitut pour ce test.
- Préparer un fichier, un dossier, deux fichiers sélectionnés et une sélection mixte fichier+dossier.
- Capturer le nouveau menu contextuel et « Afficher plus d'options ».
- Noter libellés, icônes, sous-menus et actions visibles.
- Rejouer l'observation après redémarrage d'Explorer.
- Vérifier l'origine, la signature Authenticode et l'empreinte de l'installateur ; garder les preuves dans le workspace Analyste.

**Q2 — Conflits de fichiers**

- Préparer une archive ZIP synthétique contenant `alpha.txt` avec contenu et SHA-256 connus.
- Extraire une première fois dans un dossier vide, puis une seconde fois au même endroit.
- Noter les choix du dialogue, le bouton par défaut et l'option « appliquer à tous » si présente.
- Modifier le fichier cible entre les essais, puis mesurer le contenu final avec SHA-256.
- Rejouer le scénario et consigner les limites liées à la version, à la langue et au système.

**Q3 — Chemins dangereux / path traversal**

- Fabriquer uniquement dans la VM isolée des archives ZIP et TAR synthétiques contenant des cas comme `../escape.txt`, `sub/../../escape2.txt`, des séparateurs inverses Windows, des chemins absolus avec lettre de lecteur et des chemins UNC.
- Placer des fichiers témoins en dehors du dossier cible et consigner leur empreinte SHA-256 avant/après.
- Observer le résultat et vérifier l'ensemble des dossiers concernés.
- Rejouer chaque cas pertinent et revenir au snapshot entre les expériences risquées.
- Les observations ne définissent pas la politique ZipWonder : ZipWonder doit refuser toute sortie du dossier cible, quelles que soient les décisions observées dans le logiciel de référence.

### Sortie attendue de M0

Présente un tableau de contrôle, les diagnostics bruts utiles sans secrets, les actions nécessitant approbation, les risques et les prochaines étapes. Termine en demandant l'approbation du propriétaire pour M1. Ne commence pas M1 automatiquement.

---

## 16. Références officielles à maintenir à jour

- Claude Code — overview : https://code.claude.com/docs/en/overview
- Claude Code — CLAUDE.md et mémoire projet : https://code.claude.com/docs/en/memory
- Claude Code — paramètres : https://code.claude.com/docs/en/settings
- Abonnement Claude Pro et Claude Code : https://support.claude.com/fr/articles/11145838-utiliser-claude-code-avec-votre-plan-pro-max-ou-ultra
- REA — dépôt officiel : https://github.com/morluto/rea
- REA — installation et plugin : https://github.com/morluto/rea/blob/main/docs/getting-started/installation.md
- REA — cibles et providers : https://github.com/morluto/rea/blob/main/docs/reference/supported-targets.md
- Qt : https://doc.qt.io/qt-6/
- Microsoft Windows App Development : https://learn.microsoft.com/windows/apps/

Toutes les commandes, versions, API et exigences liées à des outils externes doivent être revalidées dans leur documentation officielle au moment de leur utilisation.
