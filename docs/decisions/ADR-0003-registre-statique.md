# ADR-0003 — Registre statique des formats et capacités

- Statut : acceptée le 14 décembre 2026
- Décision : les formats et leurs capacités (lister, extraire, tester, créer, chiffrer…) sont déclarés dans le programme à la compilation. Aucun module externe n'est chargé à l'exécution.
- Conséquences : chaque capacité déclarée doit être prouvée par un test automatique (test d'acceptation 10). Passer à des greffons reste possible plus tard, par une nouvelle ADR.
