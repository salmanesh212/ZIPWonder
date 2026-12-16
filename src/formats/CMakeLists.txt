# zw_formats : abstraction des formats, registre des capacités, ZIP (minizip-ng) et TAR (ZipWonder).
find_package(minizip-ng CONFIG REQUIRED)

qt_add_library(zw_formats STATIC
    include/zw/formats/format.h
    include/zw/formats/registry.h
    src/registry.cpp
    src/tar_format.h
    src/tar_reader.cpp
    src/tar_writer.cpp
    src/zip_format.h
    src/zip_reader.cpp
    src/zip_writer.cpp
)
target_include_directories(zw_formats PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
                                      PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(zw_formats PUBLIC zw_core zw_compression Qt6::Core PRIVATE MINIZIP::minizip-ng)
zw_apply_compiler_options(zw_formats)
