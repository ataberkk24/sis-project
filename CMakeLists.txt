cmake_minimum_required(VERSION 3.16)

project(sis
    VERSION 1.0.0
    DESCRIPTION "Student Information System (C++ CLI + PostgreSQL)"
    LANGUAGES CXX)

# Modern C++ (the specification requires C++11 or higher)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# libpqxx (PostgreSQL C++ client) is located through pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# Ubuntu's shared libpqxx 7.10 frees a global string twice when a program
# exits ("double free detected"), even for a three-line program. Linking
# the static library avoids it. libpqxx 7.8 (Docker image, CI) is fine.
if(PQXX_VERSION VERSION_GREATER_EQUAL 7.10 AND PQXX_VERSION VERSION_LESS 7.11)
    set(SIS_PQXX_STATIC_DEFAULT ON)
else()
    set(SIS_PQXX_STATIC_DEFAULT OFF)
endif()
option(SIS_PQXX_STATIC "Link libpqxx statically" ${SIS_PQXX_STATIC_DEFAULT})

add_library(sis_pqxx INTERFACE)
if(SIS_PQXX_STATIC)
    find_library(PQXX_STATIC_LIBRARY NAMES libpqxx.a HINTS ${PQXX_LIBRARY_DIRS})
    if(NOT PQXX_STATIC_LIBRARY)
        message(FATAL_ERROR "SIS_PQXX_STATIC is ON but libpqxx.a was not found")
    endif()
    pkg_check_modules(PQ REQUIRED IMPORTED_TARGET libpq)
    target_include_directories(sis_pqxx INTERFACE ${PQXX_INCLUDE_DIRS})
    target_link_libraries(sis_pqxx INTERFACE ${PQXX_STATIC_LIBRARY} PkgConfig::PQ)
    message(STATUS "libpqxx ${PQXX_VERSION}: linking statically (${PQXX_STATIC_LIBRARY})")
else()
    target_link_libraries(sis_pqxx INTERFACE PkgConfig::PQXX)
    message(STATUS "libpqxx ${PQXX_VERSION}: linking the shared library")
endif()

set(SIS_WARNINGS -Wall -Wextra -Wpedantic)

# Core library: everything except main(). The CLI and the tests link it.
add_library(sis_core STATIC
    src/Cli.cpp
    src/Logger.cpp
    src/PostgresStudentRepository.cpp
    src/Validator.cpp
)
target_include_directories(sis_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(sis_core PRIVATE ${SIS_WARNINGS})
target_link_libraries(sis_core PUBLIC sis_pqxx)

# Command-line application
add_executable(sis-app
    src/main.cpp
)
target_compile_definitions(sis-app PRIVATE SIS_VERSION="${PROJECT_VERSION}")
target_compile_options(sis-app PRIVATE ${SIS_WARNINGS})
target_link_libraries(sis-app PRIVATE sis_core)

install(TARGETS sis-app RUNTIME DESTINATION bin)

# Tests (GoogleTest + CTest). The Docker image builds with SIS_BUILD_TESTS=OFF.
option(SIS_BUILD_TESTS "Build unit and integration tests" ON)
if(SIS_BUILD_TESTS)
    find_package(GTest QUIET)
    if(GTest_FOUND)
        enable_testing()
        add_subdirectory(tests)
    else()
        message(WARNING "GoogleTest not found - tests are not built (apt install libgtest-dev)")
    endif()
endif()
