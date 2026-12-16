# ZipWonder — projet racine.
cmake_minimum_required(VERSION 3.24)

project(ZipWonder
    VERSION 0.1.0
    DESCRIPTION "Design-first, cross-platform archive manager"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ZW_BUILD_TESTS "Compiler les tests" ON)
option(ZW_WARNINGS_AS_ERRORS "Traiter les avertissements comme des erreurs" ON)
option(ZW_ENABLE_ASAN "Activer AddressSanitizer" OFF)
option(ZW_BUILD_TOOLS "Compiler les outils de développement (icône…)" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ZwCompilerOptions)

# Modules Qt utilisés : tous sous LGPLv3 (ADR-0005).
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 LinguistTools)
qt_standard_project_setup(REQUIRES 6.8)
qt_policy(SET QTP0004 NEW)
# Les modules QML compilés sont rangés sous build/<preset>/qml/<URI>, comme l'attendent les outils Qt.
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

add_subdirectory(src)
if(WIN32)
    add_subdirectory(shell/windows)
    add_subdirectory(packaging/windows)
endif()
if(ZW_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(ZW_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(tests)
endif()
