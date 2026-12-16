# ADR-0002 — L'extraction est écrite par ZipWonder, jamais par la bibliothèque

- Statut : acceptée le 14 décembre 2026
- Contexte : les décisions D1, D2, D12, D14 et D15 de la SPEC exigent un contrôle total de chaque écriture sur le disque.
- Décision : les adaptateurs de format fournissent seulement des métadonnées et des octets. L'extraction se fait en deux phases : d'abord `ExtractionPlanner` (plan complet, sans écriture), puis `SafeWriter` (fichier temporaire, refus de traverser les liens et les jonctions, renommage atomique, date d'origine conservée, Mark-of-the-Web propagé).
- Conséquences : plus de code à écrire et à tester en M5 et M6. La sécurité ne dépend plus du comportement d'une bibliothèque tierce.
