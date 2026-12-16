# zw_security : planification de l'extraction (aucune écriture) et écriture sûre sur le disque.
qt_add_library(zw_security STATIC
    include/zw/security/extraction_plan.h
    include/zw/security/safe_writer.h
    src/extraction_plan.cpp
    src/safe_writer_common.cpp
    src/safe_writer_win.cpp
    src/safe_writer_posix.cpp
)
target_include_directories(zw_security PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(zw_security PUBLIC zw_core Qt6::Core)
zw_apply_compiler_options(zw_security)
