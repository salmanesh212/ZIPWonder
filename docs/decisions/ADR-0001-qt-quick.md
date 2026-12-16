# ADR-0001 — Interface en Qt Quick (QML)

- Statut : acceptée le 14 décembre 2026
- Contexte : le brief place le design au même niveau que les fonctions, et la direction Signal exige un style sur mesure (fermeture éclair, thèmes clair et sombre complets, arabe de droite à gauche).
- Décision : l'interface est écrite en Qt Quick, avec un style ZipWonder entièrement personnalisé. La logique et les modèles de données restent en C++.
- Conséquences : chaque composant doit déclarer son rôle et son nom accessibles, et être testé au clavier et au lecteur d'écran. Les grandes listes (plus de 100 000 entrées) devront être mesurées dès M5.
