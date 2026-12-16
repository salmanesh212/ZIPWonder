# Outils de développement (pas livrés). Compilés seulement avec -DZW_BUILD_TOOLS=ON.
find_package(Qt6 REQUIRED COMPONENTS Svg)
# Icône Windows : zw_make_icon design/BRAND_ASSETS/zipwonder-mark-16.svg design/BRAND_ASSETS/zipwonder-mark.svg assets/icons/zipwonder.ico
qt_add_executable(zw_make_icon make_icon/main.cpp)
target_link_libraries(zw_make_icon PRIVATE Qt6::Gui Qt6::Svg)
zw_apply_compiler_options(zw_make_icon)
