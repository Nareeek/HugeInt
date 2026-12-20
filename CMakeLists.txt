cmake_minimum_required(VERSION 3.25)

project(HugeInt
    VERSION 0.1.0
    DESCRIPTION "Arbitrary-precision arithmetic in modern C++"
    HOMEPAGE_URL "https://github.com/Nareeek/HugeInt"
    LANGUAGES CXX)

# ---- options ----------------------------------------------------------------
set(HUGEINT_IS_TOP_LEVEL ${PROJECT_IS_TOP_LEVEL})
option(HUGEINT_BUILD_TESTS   "Build the test suite"            ${HUGEINT_IS_TOP_LEVEL})
option(HUGEINT_BUILD_APPS    "Build the command-line app"      ${HUGEINT_IS_TOP_LEVEL})
option(HUGEINT_BUILD_FUZZERS "Build libFuzzer targets (Clang)" OFF)
option(HUGEINT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(HUGEINT_ENABLE_SANITIZERS "Build with AddressSanitizer + UBSan" OFF)
option(HUGEINT_ENABLE_COVERAGE "Instrument for code coverage (GCC/Clang)" OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

include(cmake/ProjectOptions.cmake)

# ---- library ----------------------------------------------------------------
configure_file(cmake/version.hpp.in ${PROJECT_BINARY_DIR}/generated/hugeint/version.hpp @ONLY)

add_library(hugeint
    src/bigint.cpp)
add_library(hugeint::hugeint ALIAS hugeint)

target_compile_features(hugeint PUBLIC cxx_std_20)
set_target_properties(hugeint PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(hugeint
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
hugeint_set_project_warnings(hugeint)
hugeint_enable_instrumentation(hugeint)

# ---- apps / tests / fuzzers -------------------------------------------------
if(HUGEINT_BUILD_APPS)
    add_subdirectory(apps/cli)
endif()

if(HUGEINT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(HUGEINT_BUILD_FUZZERS)
    add_subdirectory(tests/fuzz)
endif()

# ---- install / package ------------------------------------------------------
include(CMakePackageConfigHelpers)

install(TARGETS hugeint EXPORT hugeintTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/hugeint DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${PROJECT_BINARY_DIR}/generated/hugeint/version.hpp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hugeint)
install(EXPORT hugeintTargets
    NAMESPACE hugeint::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/hugeint)
configure_package_config_file(cmake/hugeintConfig.cmake.in
    ${PROJECT_BINARY_DIR}/hugeintConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/hugeint)
write_basic_package_version_file(${PROJECT_BINARY_DIR}/hugeintConfigVersion.cmake
    COMPATIBILITY SameMajorVersion)
install(FILES
    ${PROJECT_BINARY_DIR}/hugeintConfig.cmake
    ${PROJECT_BINARY_DIR}/hugeintConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/hugeint)
