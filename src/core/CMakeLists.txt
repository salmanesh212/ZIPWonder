# zw_core : types de base sans interface graphique (statut, entrée d'archive, annulation, progression,
# journalisation, version).
configure_file(src/version.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/zw/core/version.h" @ONLY)

qt_add_library(zw_core STATIC
    include/zw/core/archive_entry.h
    include/zw/core/cancellation.h
    include/zw/core/logging.h
    include/zw/core/progress.h
    include/zw/core/status.h
    src/cancellation.cpp
    src/logging.cpp
    src/progress.cpp
    src/version.cpp
)
target_include_directories(zw_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(zw_core PUBLIC Qt6::Core)
zw_apply_compiler_options(zw_core)
