# Signal — Composants et états

> Depuis M7, chaque composant est un fichier QML de `src/ui/qml/style/` (module `ZipWonder.Ui`). La planche « Signal · Composants et états » de la toile (et `design/mockups/S-Composants.png`) montre ceux qui sont marqués ✓. Les autres seront dessinés pendant M7, directement dans l'application.
>
> **États communs** à tout élément interactif : normal · survol · focus clavier · appuyé · désactivé. Selon le composant, s'y ajoutent : chargement · sélectionné · erreur.

| Composant | Variantes | États spécifiques | Accessibilité | Planche |
|---|---|---|---|---|
| **Bouton** | `primary` (encre), `accent` (vert-bleu), `secondary` (bord `control-border`), `quiet` (texte seul), `danger` (texte rouge, bord neutre) | chargement : texte remplacé par un indicateur, largeur conservée | rôle Button, `Accessible.name`, focus visible, Entrée et Espace | ✓ |
| **Champ texte** | simple, avec suffixe (`.zip`), avec bouton (« Changer ») | erreur : bord `danger` + message sous le champ, jamais la couleur seule | libellé associé, message d'erreur annoncé | ✓ |
| **Sélecteur segmenté** | 2 à 4 options (format) | sélectionné : surface blanche + ombre `e1` | rôle RadioGroup, flèches gauche et droite | ✓ |
| **Carte de préréglage** | Plus petit, Plus rapide, Chiffré, Partager | sélectionné : bord 2 px `accent` + `accent-tint`. Masqué (pas désactivé) si la capacité manque | rôle RadioButton | ✓ |
| **Case à cocher** | — | cochée, indéterminée | Espace | ✓ |
| **Pastille (badge)** | Sûre (`accent-tint`), À vérifier (`warn-tint`), neutre | — | le texte porte le sens, pas la couleur | ✓ |
| **Barre « fermeture éclair »** | compresser (se ferme), extraire (s'ouvre) | en pause (curseur en contour, libellé « En pause »), erreur (curseur `danger`, partie restante grisée), terminé | rôle ProgressBar, valeur annoncée toutes les 10 % | ✓ |
| **Bandeau d'alerte** | avertissement (liseré à dents ambre), information | avec action (« Voir ») | rôle Alert pour un avertissement nouveau | ✓ |
| **Notification (toast)** | succès, erreur | disparaît après 6 s sauf au survol ou au focus. Un toast d'erreur reste affiché | annoncée poliment | ✓ |
| **Palette de commandes** (`Ctrl K`) | groupes : Actions, Dans l'archive, Paramètres | résultat actif, aucun résultat | rôle Dialog + ListBox, flèches, Entrée, Échap | maquette dédiée |
| **Tableau d'archive** | colonnes Nom, Taille, Compressé, Modifié | ligne sélectionnée, ligne dangereuse (fond `warn-tint` + pastille), chargement (lignes squelettes) | rôle Table, en-têtes triables annoncés | maquette Archive |
| **Arborescence** | dossiers de l'archive, groupe « À vérifier » | déplié, sélectionné | rôle Tree, flèches | maquette Archive |
| **Panneau Détails** | élément sain, élément dangereux | vide (« Sélectionnez un élément ») | région nommée | maquette Archive |
| **Dialogue** | standard, alerte (liseré à dents) | focus initial sur l'action non destructive | piège à focus, Échap = Annuler | maquette Extraction |
| **Couture d'accueil** | — | survol d'un dépôt : la moitié visée s'éclaircit et la fermeture glisse vers elle | deux zones de dépôt nommées, plus deux boutons | maquette Accueil |
| **Réglages** | thème, langue, taille du texte, mouvements réduits | — | sélecteurs segmentés au clavier | M7 (`SettingsPopup.qml`) |
| **Raccourci affiché** (`KeyHint`) | normal, inversé (sur panneau encre) | — | décoratif, le raccourci est aussi dans le nom accessible | M7 |
| Menu contextuel interne, infobulle, onglets, Mises à jour | — | — | — | plus tard (M8) |

### Écarts de M7 par rapport à cette planche
- Toast : disparaît après 4,2 s (et non 6 s) ; il n'existe pas encore de toast d'erreur persistant — les erreurs
  passent par le dialogue de résultat.
- Sélecteur segmenté du format : la description du format choisi s'affiche sous le sélecteur (elle ne tenait pas dans le segment).
- Le tableau d'archive n'affiche pas de lignes squelettes : un indicateur de chargement occupe l'écran pendant l'analyse.
- La carte « Chiffré » est masquée : le chiffrement n'est pas pris en charge.

## Règles

- **Pas de bande de couleur latérale** sur une ligne ou une alerte : on utilise un fond teinté, une pastille ou une icône.
- **Pas de carte dans une carte.**
- Les contrôles désactivés restent lisibles (opacité 45 %, jamais sous 3:1 pour le libellé) et ont une infobulle qui dit **pourquoi**.
- Une capacité absente **masque** l'action au lieu de la désactiver (exemple : « Chiffré » pour TAR). Une action temporairement impossible est **désactivée avec une raison** (exemple : « Extraire » pendant l'analyse).
- Icônes : trait de 2 px, grille de 24, coins arrondis, dessinées pour ZipWonder. Pas d'emoji.
