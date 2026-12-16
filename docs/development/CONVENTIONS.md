# Conventions de code

- **Langage** : C++20, sans extensions du compilateur. Le QML pour l'interface, la logique en C++.
- **Espaces de noms** : `zw::core`, `zw::log`, `zw::ui`, puis `zw::formats` et `zw::security` à partir de M6.
- **Fichiers** : en-têtes publics sous `src/<module>/include/zw/<module>/`, en minuscules (`logging.h`).
- **Chaînes** : `QStringLiteral` ou `QString::fromUtf8`. Les conversions implicites sont interdites par
  `QT_NO_CAST_FROM_ASCII`, ce qui évite les erreurs d'encodage.
- **Avertissements** : `/W4 /WX` (MSVC) ou `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`. Toute
  exception est justifiée dans `cmake/ZwCompilerOptions.cmake`. Seule exception actuelle : C4702, déclenché
  par le code que Qt génère.
- **Erreurs** : pas d'exception qui traverse une frontière Qt. Les fonctions qui peuvent échouer renvoient
  un résultat explicite (`bool` + message, puis un type résultat en M6).
- **Journaux** : `qCInfo(zw::log::lcCore) << …`. Jamais de contenu de fichier ni de mot de passe. Les chemins
  complets seulement au niveau « debug ».
- **Couleurs** : uniquement par la palette (`Palette.c["ink"]`). Aucune couleur écrite en dur dans le QML.
- **Tests** : un fichier `tst_<sujet>.cpp` par sujet, avec Qt Test, enregistré par `zw_add_test()` dans
  `tests/CMakeLists.txt`. Un défaut corrigé reçoit un test qui l'aurait détecté.
- **Commits** : Conventional Commits, en anglais (`feat(core): add log rotation`).
