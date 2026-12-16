# zw_ui : module QML « ZipWonder.Ui » (style, palette, écrans).
qt_add_library(zw_ui STATIC)

# Tous les fichiers QML sont servis à la racine du module (alias), pour que les composants de
# style et les écrans se voient entre eux et que le singleton Theme soit déclaré dans le qmldir.
set(zw_qml_style
    qml/style/Theme.qml qml/style/Icon.qml qml/style/FocusRing.qml qml/style/BusyDots.qml
    qml/style/ZwButton.qml qml/style/IconButton.qml qml/style/ZwTextField.qml qml/style/Badge.qml
    qml/style/KeyHint.qml qml/style/ZwDialog.qml qml/style/OptionCard.qml qml/style/Segmented.qml
    qml/style/ZwCheckBox.qml qml/style/ZipperBar.qml qml/style/AlertBanner.qml qml/style/Toast.qml)
set(zw_qml_screens
    qml/Main.qml qml/HomeScreen.qml qml/ArchiveScreen.qml qml/DetailsPanel.qml
    qml/ExtractDialog.qml qml/UnsafeDialog.qml qml/ConflictDialog.qml qml/ProgressDialog.qml
    qml/ResultDialog.qml qml/CreateDialog.qml qml/CommandPalette.qml qml/SettingsPopup.qml)
foreach(f IN LISTS zw_qml_style zw_qml_screens)
    get_filename_component(alias "${f}" NAME)
    set_source_files_properties("${f}" PROPERTIES QT_RESOURCE_ALIAS "${alias}")
endforeach()
set_source_files_properties(qml/style/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(zw_ui
    URI ZipWonder.Ui
    VERSION 1.0
    SOURCES
        palette.h palette.cpp
        language.h language.cpp
        ui_support.h ui_support.cpp
        archive_document.h archive_document.cpp
        operation.h operation.cpp
        create_draft.h create_draft.cpp
        launch_request.h launch_request.cpp
    QML_FILES
        ${zw_qml_style}
        ${zw_qml_screens}
)

# Source unique des couleurs : le fichier de tokens du design, embarqué tel quel.
qt_add_resources(zw_ui "zw_tokens"
    PREFIX "/zipwonder/tokens"
    BASE "${PROJECT_SOURCE_DIR}/design/tokens"
    FILES "${PROJECT_SOURCE_DIR}/design/tokens/signal.colors.json")
qt_add_resources(zw_ui "zw_brand"
    PREFIX "/zipwonder/brand"
    BASE "${PROJECT_SOURCE_DIR}/design/BRAND_ASSETS"
    FILES "${PROJECT_SOURCE_DIR}/design/BRAND_ASSETS/zipwonder-mark.svg"
          "${PROJECT_SOURCE_DIR}/design/BRAND_ASSETS/zipwonder-mark-on-dark.svg")

# Polices IBM Plex (SIL OFL 1.1, licence dans fonts/OFL.txt).
qt_add_resources(zw_ui "zw_fonts"
    PREFIX "/zipwonder/fonts"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/fonts"
    FILES
        fonts/IBMPlexSans-Regular.ttf fonts/IBMPlexSans-Medium.ttf fonts/IBMPlexSans-SemiBold.ttf
        fonts/IBMPlexMono-Regular.ttf fonts/IBMPlexMono-Medium.ttf
        fonts/IBMPlexSansArabic-Regular.ttf fonts/IBMPlexSansArabic-Medium.ttf
        fonts/IBMPlexSansArabic-SemiBold.ttf
        fonts/OFL.txt)

target_include_directories(zw_ui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(zw_ui PUBLIC Qt6::Gui Qt6::Qml Qt6::Quick zw_core zw_services)
zw_apply_compiler_options(zw_ui)

# Traductions : le français est la langue source. L'anglais et l'arabe sont traduits ;
# zipwonder_fr.ts ne contient que les formes du pluriel françaises.
# Mise à jour des fichiers .ts : cmake --build --preset <preset> --target update_translations
qt_add_translations(TARGETS zw_ui
    TS_FILES i18n/zipwonder_en.ts i18n/zipwonder_ar.ts
    PLURALS_TS_FILE i18n/zipwonder_fr.ts
    SOURCE_LANGUAGE fr
    RESOURCE_PREFIX /i18n
    LUPDATE_OPTIONS -no-obsolete -locations none)
