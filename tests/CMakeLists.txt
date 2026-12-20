# GoogleTest + GoogleMock: use an installed copy (>= 1.14) when present,
# otherwise fetch a pinned release.
find_package(GTest 1.14 CONFIG QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # match the MSVC runtime
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

add_executable(hugeint_tests
    unit/bigint_construction_test.cpp
    unit/bigint_parse_format_test.cpp
    unit/bigint_arithmetic_test.cpp
    unit/bigint_comparison_test.cpp
    property/bigint_property_test.cpp
    regression/golden_vectors_test.cpp
    regression/legacy_bugs_test.cpp)
target_link_libraries(hugeint_tests PRIVATE hugeint::hugeint GTest::gtest_main)
set_target_properties(hugeint_tests PROPERTIES CXX_EXTENSIONS OFF)
target_compile_definitions(hugeint_tests PRIVATE
    HUGEINT_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
hugeint_set_project_warnings(hugeint_tests)

gtest_discover_tests(hugeint_tests DISCOVERY_TIMEOUT 60)

# End-to-end checks of the command-line app.
if(TARGET hugeint-cli)
    add_test(NAME cli.multiply
             COMMAND hugeint-cli 12345678901234567890 * 98765432109876543210)
    set_tests_properties(cli.multiply PROPERTIES
        PASS_REGULAR_EXPRESSION "^1219326311370217952237463801111263526900\n$")
    add_test(NAME cli.rejects_bad_input COMMAND hugeint-cli 12a3 + 1)
    set_tests_properties(cli.rejects_bad_input PROPERTIES WILL_FAIL TRUE)
    add_test(NAME cli.usage_error COMMAND hugeint-cli 1 +)
    set_tests_properties(cli.usage_error PROPERTIES WILL_FAIL TRUE)
endif()
