# ADR-0004 — Formats de la v1 et règle clean-room (Q-L1, option A)

- Statut : acceptée le 14 décembre 2026
- Contexte : certains codecs LZMA (XZ Utils, partie 7z de libarchive) sont probablement dérivés du LZMA SDK, publié par l'auteur de 7-Zip. Le brief interdit tout code de 7-Zip. Cette origine n'a pas été vérifiée, et l'Implémenteur ne peut pas la vérifier.
- Décision : la v1 n'active que ZIP, TAR, gzip (zlib) et bzip2. Libarchive est compilé sans 7z, xz, LZMA ni lzip. 7z et xz restent désactivés jusqu'à ce que le propriétaire ou l'Analyste ait vérifié leur origine, avant tout jalon 7z ou xz.
- Conséquences : en v1, ZipWonder ne lit ni les `.7z`, ni les `.tar.xz`, ni les ZIP compressés en LZMA. Le registre les signale comme « format non pris en charge », avec un message clair.

## Révision M6 (14 décembre 2026) — libarchive remplacé

- Constat en préparant M6 : la recette de compilation de libarchive ne permet pas de retirer son lecteur 7z,
  ni le décodeur PPMd qu'il contient (présenté publiquement comme dérivé du travail de l'auteur de 7-Zip).
  « Compiler libarchive sans 7z » n'était donc pas possible tel quel.
- Décision du propriétaire : **minizip-ng** (licence zlib) pour ZIP, compilé avec zlib et bzip2 seulement
  (sans LZMA, XZ, Zstandard, PPMd ni chiffrement), et un **lecteur/écrivain TAR écrit par ZipWonder** d'après
  la norme publique POSIX.1 (ustar et pax) et la convention GNU publique des noms longs.
- Le reste de la décision est inchangé : 7z, xz, LZMA restent désactivés. Un ZIP dont une entrée utilise
  LZMA, XZ, Zstandard ou PPMd est listé, mais son contenu est refusé avec le message « méthode de
  compression non prise en charge » (test `tst_zip`).
