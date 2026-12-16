# zw_services : opérations complètes (inspecter, extraire, créer, tester) et exécution en arrière-plan.
qt_add_library(zw_services STATIC
    include/zw/services/operations.h
    include/zw/services/job_runner.h
    src/inspect.cpp
    src/extract.cpp
    src/create.cpp
    src/test_archive.cpp
    src/job_runner.cpp
)
target_include_directories(zw_services PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(zw_services PUBLIC zw_core zw_formats zw_security Qt6::Core)
zw_apply_compiler_options(zw_services)
