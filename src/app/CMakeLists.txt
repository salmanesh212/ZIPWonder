qt_add_executable(zipwonder WIN32 MACOSX_BUNDLE main.cpp)
set_target_properties(zipwonder PROPERTIES OUTPUT_NAME "ZipWonder")
target_link_libraries(zipwonder PRIVATE zw_core zw_ui zw_uiplugin Qt6::Gui Qt6::Quick Qt6::QuickControls2)
zw_apply_compiler_options(zipwonder)

if(WIN32)
    # Icône, informations de version et manifeste (identité du paquet sparse, M8).
    include(ZwShellIds)
    set(ZW_ICON_PATH "${PROJECT_SOURCE_DIR}/assets/icons/zipwonder.ico")
    file(TO_CMAKE_PATH "${ZW_ICON_PATH}" ZW_ICON_PATH)
    configure_file(zipwonder.rc.in "${CMAKE_CURRENT_BINARY_DIR}/zipwonder.rc" @ONLY)
    configure_file(ZipWonder.exe.manifest.in "${CMAKE_CURRENT_BINARY_DIR}/ZipWonder.exe.manifest" @ONLY)
    target_sources(zipwonder PRIVATE
        "${CMAKE_CURRENT_BINARY_DIR}/zipwonder.rc"
        "${CMAKE_CURRENT_BINARY_DIR}/ZipWonder.exe.manifest")
endif()
