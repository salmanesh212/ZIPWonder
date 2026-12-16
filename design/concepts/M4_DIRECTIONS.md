# ZipWonder — Directions visuelles proposées (jalon M4)

> Statut : **proposition, en attente de validation du propriétaire.** Rien n'est figé. Après le choix, `design/DESIGN_DIRECTION.md`, `DESIGN_TOKENS.md` et `COMPONENTS.md` seront rédigés pour la direction retenue, avec ses thèmes clair **et** sombre.
>
> Prototypes : toile privée « ZipWonder — M4 directions visuelles » (lien dans le rapport M4).
> Sources des maquettes : `design/prototypes/m4-canvas/project/*.dc.html`
> Captures : `design/mockups/*.png` (rendues avec Edge en 1200×760).
>
> Ce sont des **maquettes**, pas l'application compilée. Les noms de fichiers, tailles et chiffres sont des données d'exemple. Aucune fonction n'est implémentée.

Chaque direction montre les mêmes six moments du parcours, pour qu'on puisse les comparer :

1. accueil (première ouverture) ;
2. fenêtre principale avec une archive ouverte, dont deux entrées dangereuses (décision D4 de la SPEC) ;
3. compression ;
4. extraction : avertissement de chemins dangereux (D2), puis conflit de fichier (D5 à D7) ;
5. progression ;
6. résultat.

## Direction 1 — « Signal » : la précision rassurante (recommandée)

**Idée.** Un instrument de précision calme. Le fond est clair et froid, la structure se lit en trois panneaux, et une seule couleur d'accent, un vert-bleu « sûr » (`#0B7A6B`), signifie toujours « vérifié, sans risque ». La signature de marque est la **fermeture éclair** :
- le logo est un Z traversé de dents ;
- la barre de progression est une fermeture qui se ferme quand on compresse et s'ouvre quand on extrait ;
- un liseré à dents marque les avertissements.

| Élément | Choix |
|---|---|
| Typographie | IBM Plex Sans (interface), IBM Plex Mono (chemins, formats). Licence OFL. **IBM Plex Sans Arabic** existe dans la même famille, ce qui donne un vrai support de l'arabe en RTL avec la même voix. |
| Couleurs | Encre `#14171C`, texte secondaire `#5B6472`, fonds `#F7F8FA` / `#FFFFFF`, accent sûr `#0B7A6B`. Avertissement : ambre (`#5C3B00` sur `#FFF4DB`). Danger : `#B42318`. |
| Composition | Barre de titre avec recherche `Ctrl K` centrée, navigation à gauche, contenu, panneau « Détails » à droite. Les dialogues sont des feuilles modales avec un pied de page qui porte l'action par défaut. |
| Forces | Inspire immédiatement confiance. Très dense en information sans surcharge. Le thème sombre se déduit proprement (le même système d'encre et d'accent). Supporte bien 100 000 entrées et les longs chemins. Le RTL est simple à miroiter. |
| Risques | C'est la direction la plus proche des conventions : sans discipline, elle peut paraître « propre mais banale ». Le motif de fermeture éclair est la parade, il doit être exécuté avec soin (animation, icônes). |

## Direction 2 — « Nocturne » : la scène sombre

**Idée.** L'application est une scène sombre et feutrée. L'accueil est une grande cible circulaire où l'on dépose. L'accent laiton (`#F0A93B`) marque l'action principale. La fenêtre principale montre la **composition** de l'archive (barre images / code / documents), regroupe les éléments dangereux dans un encadré « Mis à l'écart » et place les actions dans une barre flottante. La progression est un anneau.

| Élément | Choix |
|---|---|
| Typographie | Readex Pro (latin **et** arabe dans la même famille, OFL), JetBrains Mono pour les chemins (OFL). |
| Couleurs | Fond `#0D1015`, surfaces `#151A21` / `#1D232C`, texte `#E8ECF2`, texte secondaire `#9AA4B2`, accent laiton `#F0A93B`, information `#8C9CFF`, sûr `#5ED3A6`, danger `#FF9B8C`. |
| Forces | La plus « premium » et la plus émotionnelle. L'accueil est très clair : une cible, deux boutons. Les écrans de sécurité sont très lisibles. |
| Risques | Conçue sombre d'abord : le thème clair est à **réinventer**, pas à inverser (le brief l'exige, mais c'est un vrai travail en plus). La barre flottante et l'anneau sont moins efficaces pour un usage intensif. Les surfaces sombres en couches coûtent plus cher à rendre lisibles sur certains écrans. |

## Direction 3 — « Pli » : les actions en couleur

**Idée.** Une affiche. Chaque action a sa couleur : **Compresser = indigo** `#3B36E0`, **Extraire = orange** `#FF6A2B`. Cette couleur colore tout le parcours (en-tête, progression, résultat). Les gros titres sont typographiques (Bricolage Grotesque, 800). La signature est le **coin plié**. La navigation se fait en colonnes successives (dossier, puis sous-dossier, puis aperçu).

| Élément | Choix |
|---|---|
| Typographie | Bricolage Grotesque (titres), Instrument Sans (texte), JetBrains Mono. Toutes en OFL. **Aucune ne couvre l'arabe** : il faudrait associer une famille arabe distincte (par exemple Noto Kufi Arabic), donc une voix moins unifiée. |
| Couleurs | Encre `#12121A`, fond `#F3F4F8`, indigo `#3B36E0`, orange `#FF6A2B`. Les avertissements passent en rouge-framboise (`#E11D48`, `#9F1239` sur `#FDE8EC`) pour ne pas être confondus avec l'orange « Extraire ». |
| Forces | La plus mémorable et la plus reconnaissable en capture d'écran. Le « quoi faire » est compris en une seconde. |
| Risques | Les aplats saturés fatiguent à l'usage quotidien. Le thème sombre est difficile à réussir avec ces aplats. La navigation en colonnes est moins efficace pour des archives très larges. Il y a une tension entre la couleur d'action et la couleur d'alerte (corrigée dans les maquettes, mais à surveiller partout). |

## Critique et corrections déjà appliquées

J'ai fait une critique structurée de chaque direction : première impression, utilisabilité, hiérarchie, cohérence, accessibilité.

**Contrastes mesurés** (formule WCAG 2.1, calculée par script, pas estimée). Toutes les paires texte/fond clés passent le niveau AA (au moins 4,5:1 pour le texte normal). La paire la plus faible est l'orange `#C2410C` sur blanc, à 5,18:1 : elle a été remplacée de toute façon. Signal : 5,2 à 9,2:1. Nocturne : 6,9 à 9,4:1. Pli : 5,8 à 11,6:1.

**Cibles cliquables** : 36 à 54 px de haut. Les boutons de barre d'outils de 36 px sont acceptables pour une application de bureau à la souris. Pour le tactile, une variante à 44 px sera prévue dans les tokens.

**Problèmes trouvés et corrigés dans cette itération :**

1. Les icônes « Compresser » et « Extraire » de Signal et Nocturne étaient des flèches de téléchargement et d'envoi : le sens était faux. Elles sont remplacées par des flèches qui convergent (compresser) et qui divergent (extraire).
2. Dans Pli, l'orange signifiait à la fois « Extraire » et « Attention ». Les avertissements ont maintenant leur propre rouge-framboise.
3. Dans Signal, la signature de fermeture éclair était trop discrète sur l'accueil. Elle est maintenant visible dans la zone de dépôt (dents, curseur, partie fermée).

**Points qui restent à traiter après le choix** (dans le design system, pas maintenant) :

- l'accueil de Signal laisse une grande zone de dépôt vide : on peut y placer les récents ou une aide contextuelle ;
- les états survol, focus, désactivé, chargement et erreur de chaque composant ;
- le thème opposé de la direction retenue ;
- le RTL arabe (miroir de la mise en page, chiffres, chemins en LTR intégrés) ;
- la palette de commandes `Ctrl K` ouverte ;
- les paramètres, les mises à jour et les états vides.

**Règles respectées dans les trois directions :**

- **D2** : trois choix, *Annuler* a le focus par défaut, et une phrase rappelle que rien n'est écrit hors du dossier ;
- **D4** : badge et chemin brut avant l'extraction ;
- **D5** : *Garder les deux* est le choix focalisé, *Remplacer* demande un clic explicite ;
- **D6** : les deux versions sont affichées côte à côte ;
- **D7** : nouveau nom `budget (2).xlsx` ;
- **D14** : le résultat liste honnêtement les fichiers ignorés et renommés ;
- **test d'acceptation 10** : seuls ZIP et TAR sont proposés, et « Chiffré » n'apparaît que si le module le permet.

## Seconde passe : règles du plugin « impeccable »

Le plugin est installé sans ses scripts ni ses fiches de référence. Seules ses règles générales ont donc été appliquées, et vérifiées à la main par recherche dans le code.

- **Bandes de couleur latérales interdites** : le surlignage des lignes dangereuses de « Signal · Archive » par un trait vertical a été retiré. Il reste la teinte pleine et le badge.
- **Sur-titres en petites majuscules espacées** (le tic visuel le plus typique des interfaces générées par IA) : supprimés dans les 12 maquettes concernées, remplacés par une casse normale.
- **Interlettrage des grands titres ≥ −0,04 em** : le « 62 % » de Pli a été corrigé.
- **`text-wrap: balance`** sur tous les titres, pour des lignes de longueur égale.
- **Cartes imbriquées interdites** : le bloc « À savoir » du résultat Signal est devenu une simple liste.
- **Grilles de cartes identiques interdites** : l'accueil de Signal a été **refait**. Au lieu de deux cartes jumelles, il y a un seul panneau coupé par une **fermeture éclair verticale**. On dépose à gauche (sombre) pour compresser, à droite (clair) pour extraire. La signature de marque devient la cible de dépôt elle-même. Les archives récentes sont maintenant un vrai tableau, avec l'état de vérification de chacune.
- **Thème par défaut, justifié par une scène concrète** (règle du plugin) : « Une personne, au bureau ou chez elle, en plein jour sur l'écran d'un portable, ouvre avec une légère méfiance une archive reçue par courriel. » Cette scène appelle un thème **clair**, calme et lisible par défaut. Le thème sombre reste un second thème complet.
- **À appliquer au moment des tokens** : couleurs en OKLCH (une notation des couleurs où l'on règle séparément luminosité, saturation et teinte), et animation de la fermeture éclair en courbe « ease-out » sans rebond, avec une variante sans mouvement pour les personnes qui le demandent au système (`prefers-reduced-motion`).

## Recommandation

**Signal**, pour trois raisons :

- c'est la seule direction dont les deux thèmes, clair et sombre, se construisent comme deux expériences complètes sans tout réinventer ;
- sa famille typographique couvre réellement l'arabe ;
- elle sert le mieux la promesse centrale du produit, « un archiveur auquel on peut faire confiance », sans sacrifier la densité d'information.

Le risque de banalité est réel. Il se traite par une exécution rigoureuse de la signature « fermeture éclair » (icônes, animation de progression, liserés d'avertissement) et par des moments typographiques plus affirmés sur l'accueil et l'écran de résultat.

Si vous préférez un produit d'abord **mémorable**, Pli est le choix le plus fort visuellement, au prix d'un thème sombre et d'un support arabe plus difficiles. Un mélange est aussi possible : la structure et la retenue de Signal, avec les grands titres typographiques de Pli sur l'accueil et le résultat. Dites-moi si vous le voulez.

## Décision (14 décembre 2026)

**Signal est retenue.** Nocturne et Pli restent sur la toile comme archives, sous la mention « non retenue ». La suite du travail est dans `design/DESIGN_DIRECTION.md`, `design/DESIGN_TOKENS.md`, `design/COMPONENTS.md` et `design/BRAND_ASSETS/`.

Correction apportée après le choix : les bordures de contrôle passent au token `control-border` (`#848D99` en clair, `#66707B` en sombre), car l'ancienne valeur ne donnait que 1,42:1 de contraste.
