# Tests automatiques (Qt Test), lancés par CTest : ctest --preset msvc-debug
set(ZW_QT_BIN_DIR "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}")

function(zw_add_test name)
    cmake_parse_arguments(T "GUI" "" "SOURCES;LIBS" ${ARGN})
    qt_add_executable(${name} ${T_SOURCES})
    target_link_libraries(${name} PRIVATE Qt6::Test ${T_LIBS})
    zw_apply_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set(env "")
    if(WIN32)
        # Les DLL de Qt doivent être trouvées sans copier Qt dans le dossier de build.
        list(APPEND env "PATH=path_list_prepend:${ZW_QT_BIN_DIR}")
    endif()
    if(T_GUI)
        # Aucune fenêtre réelle : rendu hors écran, utilisable en CI.
        list(APPEND env "QT_QPA_PLATFORM=set:offscreen")
    endif()
    if(env)
        set_tests_properties(${name} PROPERTIES ENVIRONMENT_MODIFICATION "${env}")
    endif()
endfunction()

zw_add_test(tst_logging SOURCES core/tst_logging.cpp LIBS zw_core)
zw_add_test(tst_palette GUI SOURCES ui/tst_palette.cpp LIBS zw_ui Qt6::Gui)
zw_add_test(tst_qml_smoke GUI SOURCES ui/tst_qml_smoke.cpp
            LIBS zw_ui zw_uiplugin Qt6::Quick Qt6::QuickControls2)
# M7 : contrôleurs de l'interface (document, opérations, création, formats, mise en forme).
zw_add_test(tst_ui_controllers GUI SOURCES ui/tst_ui_controllers.cpp support/archive_builder.h
            LIBS zw_ui zw_formats Qt6::Quick)
# M8 : ligne de commande et actions venues de l'Explorateur, dans la vraie fenêtre.
zw_add_test(tst_shell_launch GUI SOURCES ui/tst_shell_launch.cpp support/archive_builder.h
            LIBS zw_ui zw_uiplugin zw_formats Qt6::Quick Qt6::QuickControls2)
# Outil de captures d'écran de l'application réelle (pas un test CTest) :
#   zw_screens.exe design/screenshots/m7
qt_add_executable(zw_screens ui/zw_screens.cpp support/archive_builder.h)
target_link_libraries(zw_screens PRIVATE zw_ui zw_uiplugin zw_formats Qt6::Quick Qt6::QuickControls2 Qt6::Test)
zw_apply_compiler_options(zw_screens)

# M6 : moteur d'archives et sécurité de l'extraction.
zw_add_test(tst_compression SOURCES formats/tst_compression.cpp support/archive_builder.h
            LIBS zw_compression zw_formats)
zw_add_test(tst_registry SOURCES formats/tst_registry.cpp support/archive_builder.h LIBS zw_formats)
zw_add_test(tst_tar SOURCES formats/tst_tar.cpp support/archive_builder.h LIBS zw_formats)
zw_add_test(tst_zip SOURCES formats/tst_zip.cpp support/archive_builder.h LIBS zw_formats)
# decodeZipName est interne à zw_formats : le test lit son en-tête privé.
target_include_directories(tst_zip PRIVATE "${PROJECT_SOURCE_DIR}/src/formats/src")
zw_add_test(tst_planner SOURCES security/tst_planner.cpp LIBS zw_security)
zw_add_test(tst_safe_extraction SOURCES services/tst_safe_extraction.cpp support/archive_builder.h
            LIBS zw_services)
zw_add_test(tst_job_runner SOURCES services/tst_job_runner.cpp LIBS zw_services)
zw_add_test(tst_robustness SOURCES formats/tst_robustness.cpp support/archive_builder.h LIBS zw_services)
set_tests_properties(tst_robustness PROPERTIES TIMEOUT 600)
