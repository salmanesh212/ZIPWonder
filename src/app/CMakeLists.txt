qt_add_executable(zipwonder WIN32 MACOSX_BUNDLE main.cpp)
set_target_properties(zipwonder PROPERTIES OUTPUT_NAME "ZipWonder")
target_link_libraries(zipwonder PRIVATE zw_core zw_ui zw_uiplugin Qt6::Gui Qt6::Quick Qt6::QuickControls2)
zw_apply_compiler_options(zipwonder)
