# Menu contextuel de l'Explorateur de Windows 11 (M8, ARCHITECTURE_M4.md §6).
# Une petite DLL COM, sans Qt, chargée par l'Explorateur. Elle ne fait que lancer ZipWonder.exe.
include(ZwShellIds)
configure_file(src/zw_shell_ids.h.in "${CMAKE_CURRENT_BINARY_DIR}/zw_shell_ids.h" @ONLY)

# Logique pure (choix des entrées, textes, ligne de commande), testée par tests/shell/tst_shell_logic.
add_library(zw_shell_logic STATIC src/shell_logic.h src/shell_logic.cpp)
target_include_directories(zw_shell_logic PUBLIC src)
zw_apply_compiler_options(zw_shell_logic)

# La DLL compile elle-même la logique : elle embarque le runtime C++ (/MT), alors que zw_shell_logic, liée
# aux tests, garde le runtime partagé (/MD) comme le reste du projet.
add_library(zw_shell SHARED src/explorer_command.cpp src/shell_logic.cpp src/zw_shell.def)
set_target_properties(zw_shell PROPERTIES
    OUTPUT_NAME "ZipWonderShell"
    # À côté de ZipWonder.exe : la DLL le cherche dans son propre dossier.
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    # Chargée par l'Explorateur sur n'importe quel PC : elle ne doit dépendre que de Windows, pas du
    # runtime Visual C++ (MSVCP140.dll…), qui n'est pas forcément installé.
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_include_directories(zw_shell PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" src)
target_compile_definitions(zw_shell PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(zw_shell PRIVATE shlwapi ole32 shell32 advapi32 runtimeobject)
zw_apply_compiler_options(zw_shell)
# C4324 (structure complétée pour l'alignement) est émis dans wrl/module.h du SDK Windows, pas dans notre
# code : on le coupe, seul, pour cette DLL.
target_compile_options(zw_shell PRIVATE /wd4324)
