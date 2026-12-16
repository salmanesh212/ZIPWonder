# ADR-0006 — Noms ZIP ou TAR qui visent un flux NTFS caché

- Statut : acceptée le 16 décembre 2026 (décision du propriétaire, question ouverte depuis M6)
- Contexte : sous Windows, un nom de fichier qui contient « : » désigne un **flux de données alternatif**
  NTFS, c'est-à-dire une partie cachée d'un fichier (« rapport.txt:caché » écrit dans un flux invisible de
  « rapport.txt »). Une archive peut s'en servir pour cacher du contenu ou modifier un fichier existant sans
  que cela se voie dans l'Explorateur. Jusqu'ici, ZipWonder remplaçait « : » par « _ » et écrivait un fichier
  ordinaire « rapport.txt_caché », signalé comme renommé. La décision D12 de `SPEC.md` disait pourtant que
  les flux alternatifs ne sont pas créés et sont signalés comme ignorés.
- Décision : sous Windows, toute entrée dont un élément du chemin contient « : » est **ignorée et signalée**,
  comme un lien (verdict `Skipped`, constat `AlternateStream`). Le « C: » d'une lettre de lecteur en tête du
  nom reste traité comme avant (entrée hors dossier, D1/D2). Sous Linux et macOS, « : » est un caractère
  ordinaire et le nom est gardé tel quel.
- Conséquences :
  - conforme à D12 ; aucun flux caché n'est jamais créé par une extraction ;
  - le contenu de ces entrées n'est pas récupérable avec ZipWonder sous Windows (cas rare et suspect) ;
  - la recopie de la marque « venu d'Internet » (D13), qui écrit elle-même le flux `Zone.Identifier`,
    n'est pas concernée : c'est ZipWonder qui l'écrit, pas l'archive ;
  - tests : `tst_planner` (6 cas « flux NTFS ») et `tst_safe_extraction::alternateStreamsAreSkipped`.
