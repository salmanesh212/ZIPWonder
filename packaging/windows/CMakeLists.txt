# Paquet MSIX « sparse » et installation de développement (M8, ADR-0007 et ADR-0008).
# Le manifeste est généré dans build/<preset>/package/ ; les scripts de ce dossier le compilent (makeappx),
# le signent (signtool), préparent un dossier d'installation (windeployqt) et l'installent.
include(ZwShellIds)
# Version à quatre nombres exigée par MSIX. Il faut la changer pour réinstaller par-dessus.
set(ZW_PACKAGE_VERSION "${PROJECT_VERSION}.0")
set(ZW_PACKAGE_DIR "${CMAKE_BINARY_DIR}/package")
configure_file(AppxManifest.xml.in "${ZW_PACKAGE_DIR}/AppxManifest.xml" @ONLY)
# Identifiants pour les scripts (hors du dossier du paquet : ils ne font pas partie du paquet).
configure_file(zipwonder-ids.json.in "${CMAKE_BINARY_DIR}/zipwonder-ids.json" @ONLY)
foreach(asset StoreLogo.png Square150x150Logo.png Square44x44Logo.png)
    configure_file("Assets/${asset}" "${ZW_PACKAGE_DIR}/Assets/${asset}" COPYONLY)
endforeach()
