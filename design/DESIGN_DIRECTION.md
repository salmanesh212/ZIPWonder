# Direction créative retenue : Signal

> **Validée par le propriétaire le 2026-12-14 (jalon M4).** Les directions Nocturne et Pli sont archivées dans `design/concepts/M4_DIRECTIONS.md` pour mémoire. Elles ne servent plus de référence.

## L'idée en une phrase

**ZipWonder est un instrument de précision calme : tout ce qui est vérifié et sûr porte la même couleur vert-bleu, et tout ce qui touche à l'archive porte la fermeture éclair.**

## La scène qui fixe nos choix

> Une personne, au bureau ou chez elle, en plein jour sur l'écran d'un portable, ouvre avec une légère méfiance une archive reçue par courriel.

Cette scène justifie :
- le **thème clair par défaut**, avec un thème sombre complet, conçu pour lui-même et non obtenu par inversion ;
- une **densité d'information** élevée mais aérée ;
- un vocabulaire **rassurant et concret**.

## Principes

1. **La confiance se montre, elle ne se proclame pas.** On ne dit pas « sécurisé ». On montre ce qui a été vérifié, ce qui est écarté et pourquoi, en phrases simples. Les affirmations de sécurité restent soutenues par des tests (brief §2).
2. **Une couleur, un sens.** Le vert-bleu `accent` veut dire « sûr, vérifié, action d'extraction ». L'ambre veut dire « à vérifier ». Le rouge est réservé au destructif (« Remplacer ») et aux erreurs. Une couleur n'est jamais employée pour décorer.
3. **La fermeture éclair est la signature.** On la retrouve :
   - dans le logo ;
   - dans la couture de l'accueil, qui est aussi la cible de dépôt ;
   - dans la barre de progression, qui se ferme quand on compresse et s'ouvre quand on extrait ;
   - dans le liseré à dents des avertissements.

   Elle reste rare pour garder sa force : pas de dents en décoration ailleurs.
4. **L'action par défaut ne détruit jamais rien.** C'est le cas d'*Annuler* face à des chemins dangereux, et de *Garder les deux* face à un conflit (SPEC D2, D5).
5. **On n'affiche que ce qui existe.** Les formats, les préréglages et les actions viennent des capacités réelles des modules (test d'acceptation 10).
6. **Le clavier est un citoyen de première classe.** `Ctrl K` ouvre la palette de commandes, chaque action a un raccourci affiché, et le focus est toujours visible.

## Voix des textes

- Phrases courtes, à la deuxième personne (« vous »), au présent. Pas de jargon : on écrit « sortir du dossier choisi », pas « path traversal ».
- On nomme les choses par ce qu'elles font : boutons à l'infinitif ou à l'impératif (« Extraire », « Garder les deux »).
- Erreurs : ce qui s'est passé, puis ce que vous pouvez faire. Jamais de code d'erreur seul.
- Pas de points d'exclamation, pas d'humour dans les moments de risque.

## Typographie

- **IBM Plex Sans** pour l'interface, **IBM Plex Mono** pour les chemins, formats et raccourcis.
- **IBM Plex Sans Arabic** pour l'arabe : même dessin, même voix. Les chemins restent en LTR, isolés, à l'intérieur d'un texte RTL.
- Licences : SIL OFL 1.1, à vérifier et à joindre au moment de l'embarquement (voir `docs/licenses/LIBRARY_CANDIDATES.md`).

## Ce qui reste à valider sur l'application réelle (M7)

Le rendu Qt Quick, la mise à l'échelle 100 à 200 %, la navigation au clavier, le lecteur d'écran, l'arabe relu par une personne arabophone, et les premières impressions de trois personnes extérieures (brief §6, test d'acceptation 7).
