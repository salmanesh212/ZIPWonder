# Signal — Tokens de design

> Un **token** est une valeur de design nommée (une couleur, une taille, une durée) utilisée partout à la place d'une valeur écrite en dur. On change le token, et toute l'interface suit. Dans l'application, ces tokens deviendront un objet QML `Theme`, qui existera en deux variantes : clair et sombre.
>
> Sources : `design/tokens/signal.colors.json` (hex) et `signal.colors.oklch.json`.
> **OKLCH** : une notation où L = luminosité perçue, C = intensité de la couleur et H = teinte en degrés. Elle sert à garder des écarts de clarté réguliers entre clair et sombre.

## 1. Couleurs

| Token | Clair | Sombre |
|---|---|---|
| `bg` (fond de fenêtre) | `#F7F8FA` · oklch(97.9% 0.003 265) | `#0F1215` · oklch(18.0% 0.008 248) |
| `surface` (panneaux, dialogues) | `#FFFFFF` · oklch(100% 0 —) | `#171B20` · oklch(22.0% 0.012 254) |
| `surface-sunken` (navigation, champs) | `#F0F2F5` · oklch(96.0% 0.005 258) | `#12161A` · oklch(19.8% 0.010 248) |
| `overlay-scrim` (fond derrière un dialogue) | `#D9DDE3` | `#07090B` |
| `line` (séparateurs) | `#E3E6EB` · oklch(92.4% 0.008 261) | `#262C33` · oklch(29.0% 0.015 252) |
| `line-strong` (séparateurs marqués, **décoratif seulement**) | `#D5D9E0` | `#333A43` |
| `control-border` (bord des champs et boutons secondaires) | `#848D99` · oklch(64.0% 0.021 256) | `#66707B` · oklch(54.1% 0.021 251) |
| `ink` (texte principal) | `#14171C` · oklch(20.4% 0.011 261) | `#E8ECF1` · oklch(94.1% 0.008 254) |
| `ink-2` (texte de corps secondaire) | `#3D4552` | `#C3CAD3` |
| `muted` (légendes, métadonnées) | `#5B6472` · oklch(50.1% 0.025 259) | `#99A3AF` · oklch(71.1% 0.021 253) |
| `primary` / `on-primary` (bouton principal neutre) | `#14171C` / `#FFFFFF` | `#E8ECF1` / `#0F1215` |
| `accent` (sûr, vérifié, extraire) | `#0B7A6B` · oklch(52.0% 0.092 180) | `#3CCFB6` · oklch(77.2% 0.127 179) |
| `accent-hover` / `accent-press` | `#096A5D` / `#075A4F` | `#5DDAC4` / `#2BB39E` |
| `on-accent` (texte sur accent) | `#FFFFFF` | `#06231E` |
| `accent-tint` / `accent-ink` (pastille « Sûre ») | `#E3F3F0` / `#075A4F` | `#11302B` / `#7FE3D0` |
| `warn-tint` / `warn-ink` / `warn-line` / `warn-icon` | `#FFF4DB` / `#5C3B00` / `#F3D38A` / `#B26B00` | `#2B2213` / `#FFD58A` / `#5A4520` / `#F5B94A` |
| `danger` / `danger-tint` | `#B42318` / `#FDECEA` | `#FF8A7A` / `#2E1714` |
| `focus` (anneau de focus) | `#0B7A6B` | `#3CCFB6` |

**Contrastes mesurés** (script WCAG 2.1, 2026-12-14) :
- Tous les textes passent 4,5:1 dans les deux thèmes. En clair, le plus faible est `accent` sur `surface` à 5,24:1. En sombre, c'est `muted` sur `surface` à 6,76:1.
- Les bords de contrôles (`control-border`) passent 3:1 (critère 1.4.11). C'est une correction de ce jalon : l'ancienne valeur `line-strong` n'atteignait que 1,42:1.

**Règles d'usage :**
- l'accent occupe **au plus 10 %** d'un écran ;
- l'ambre et le rouge ne sont jamais décoratifs ;
- en sombre, les surfaces s'éclaircissent avec l'élévation au lieu de porter des ombres fortes.

## 2. Typographie

| Rôle | Police | Taille / interligne | Graisse | Usage |
|---|---|---|---|---|
| `display` | Plex Sans | 34 / 40 | 600, interlettrage −0,02 em | Moitiés de la couture d'accueil |
| `title-1` | Plex Sans | 32 / 38 | 600, −0,02 em | Titre d'écran (« Que voulez-vous faire ? ») |
| `title-2` | Plex Sans | 20 / 26 | 600 | Titre de dialogue |
| `title-3` | Plex Sans | 17 / 24 | 600 | Titre de panneau, nom d'élément |
| `body` | Plex Sans | 14 / 21 | 400 | Texte courant (75 caractères maximum par ligne) |
| `body-strong` | Plex Sans | 14 / 21 | 500 | Libellés de bouton, options |
| `small` | Plex Sans | 13 / 19 | 400 | Lignes de tableau, métadonnées |
| `caption` | Plex Sans | 12 / 16 | 400 ou 600 | Légendes, en-têtes de colonnes, pastilles |
| `mono` | Plex Mono | 12–13 / 18 | 400 | Chemins, formats, raccourcis |
| `numeric-xl` | Plex Sans | 40 / 40 | 600, chiffres tabulaires | Pourcentage de progression |

- Les titres utilisent `text-wrap: balance`. Pas de MAJUSCULES espacées.
- L'arabe utilise Plex Sans Arabic aux mêmes tailles, avec un interligne augmenté de +10 %.
- La taille de texte suit le réglage du système. La mise en page tient jusqu'à 200 %.

## 3. Espacements, rayons, bordures

- **Grille de 4 px.** Échelle : `4 · 8 · 12 · 16 · 20 · 24 · 32 · 40 · 48 · 64`.
- Marges d'écran : 48–64 px. Marges intérieures d'un dialogue : 24 px. Écart entre les champs d'un formulaire : 18 px.
- **Rayons** : `xs 4` (pastilles, touches) · `sm 6` · `md 8` (boutons, champs) · `lg 12` (panneaux) · `xl 14` (dialogues, couture d'accueil) · `pill 999`.
- **Bordures** : 1 px. Le focus est un contour de 2 px `focus` décalé de 2 px, jamais retiré.

## 4. Hauteurs des contrôles

| Taille | Hauteur | Usage |
|---|---|---|
| `compact` | 32 px | Barre de recherche, contrôles de barre d'outils denses |
| `default` | 36–38 px | Boutons de barre d'outils et de dialogue |
| `large` | 42–44 px | Actions principales de l'accueil, mode tactile |

Une ligne de tableau mesure 36 px (44 px en mode confortable).

## 5. Élévation

| Niveau | Clair | Sombre |
|---|---|---|
| `e0` posé | aucune ombre, bord `line` | bord `line` |
| `e1` carte | `0 1px 2px rgb(20 23 28 / 5%)` | surface +1 cran, bord `line` |
| `e2` menu, palette | `0 8px 24px rgb(20 23 28 / 14%)` | `0 8px 24px rgb(0 0 0 / 45%)` + bord `line-strong` |
| `e3` dialogue | `0 24px 60px rgb(20 23 28 / 22%)` | `0 24px 60px rgb(0 0 0 / 55%)` + bord `line-strong` |

## 6. Mouvement

| Token | Valeur | Usage |
|---|---|---|
| `fast` | 120 ms | Survol, appui |
| `base` | 200 ms | Ouverture de menu, changement d'onglet |
| `slow` | 320 ms | Dialogue, panneau latéral |
| `ease-out` | cubic-bezier(0.25, 1, 0.5, 1) (ease-out-quart) | Tout ce qui entre |
| `ease-in-out` | cubic-bezier(0.65, 0, 0.35, 1) | Déplacements |

- **Pas de rebond, pas d'élasticité.**
- La fermeture éclair avance avec la progression réelle, jamais plus vite qu'elle.
- **Mouvement réduit** : si le système le demande, on remplace les déplacements par des fondus de 120 ms. La fermeture éclair saute directement à sa position.

## 7. Ordre d'empilement (z-index)

`content 0` < `sticky 10` < `dropdown 20` < `scrim 30` < `dialog 40` < `toast 50` < `tooltip 60`.
