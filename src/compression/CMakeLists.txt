# zw_compression : filtres de flux gzip (zlib) et bzip2 (libbz2), sous forme de QIODevice.
find_package(ZLIB REQUIRED)
find_package(BZip2 REQUIRED)

qt_add_library(zw_compression STATIC
    include/zw/compression/compression_device.h
    src/compression_device.cpp
)
target_include_directories(zw_compression PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(zw_compression PUBLIC zw_core Qt6::Core PRIVATE ZLIB::ZLIB BZip2::BZip2)
zw_apply_compiler_options(zw_compression)
