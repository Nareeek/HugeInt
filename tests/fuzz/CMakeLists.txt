# libFuzzer targets. Build with the `fuzz` preset (Clang only), then run e.g.
#   ./build/fuzz/tests/fuzz/fuzz_bigint -max_total_time=60
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "HUGEINT_BUILD_FUZZERS requires Clang (libFuzzer)")
endif()

add_executable(fuzz_bigint fuzz_bigint.cpp)
target_link_libraries(fuzz_bigint PRIVATE hugeint::hugeint)
target_compile_options(fuzz_bigint PRIVATE -fsanitize=fuzzer,address,undefined)
target_link_options(fuzz_bigint PRIVATE -fsanitize=fuzzer,address,undefined)
target_compile_options(hugeint PRIVATE -fsanitize=fuzzer-no-link,address,undefined)
