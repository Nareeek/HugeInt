# HugeInt

[![CI](https://github.com/Nareeek/HugeInt/actions/workflows/ci.yml/badge.svg)](https://github.com/Nareeek/HugeInt/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue)

**HugeInt** is an arbitrary-precision integer library for modern C++, and the
numeric core of a larger project: a calculator and math tutor that works with
numbers of any size and explains every step.

```cpp
#include <hugeint/hugeint.hpp>
#include <iostream>

int main() {
    using namespace hugeint::literals;

    auto a = 12345678901234567890_big;
    hugeint::BigInt b{"98765432109876543210"};

    std::cout << a * b << '\n';                 // 1219326311370217952237463801111263526900
    std::cout << std::format("{}\n", a - b);    // -86419753208641975320

    // Untrusted input: no exceptions, explicit errors, size limits.
    auto parsed = hugeint::BigInt::parse("12a3");
    if (!parsed) {
        std::cerr << hugeint::to_string(parsed.error) << '\n';
    }
}
```

## Features (v0.1)

| | |
|---|---|
| Type | `hugeint::BigInt`: signed, arbitrary size, value semantics |
| Arithmetic | `+ - *`, `+= -= *=`, unary `-`, `++ --`, `abs` |
| Comparison | `== != < <= > >=` and `<=>` |
| Text | `parse` (non-throwing, with digit limits), throwing constructor, `to_string`, `<<` / `>>`, `std::format`, `_big` literal |
| Interop | exact construction from any built-in integer; `to<T>()` returns `std::optional<T>` |
| Other | `std::hash` support, `bit_length()`, `sign()` |

Division, modulo, powers, GCD and faster multiplication are next; see the
[roadmap](docs/ROADMAP.md).

## Build

Requirements: CMake 3.25+, a C++20 compiler (GCC 12+, Clang 16+, MSVC 2022,
Apple Clang 15+), and Ninja (recommended).

```bash
cmake --preset release        # or: debug, asan, coverage
cmake --build --preset release
ctest --preset release
```

GoogleTest is used from the system if installed, otherwise downloaded
automatically.

### Command-line tool

```bash
./build/release/apps/cli/hugeint-cli 123456789012345678901234567890 '*' 987654321
echo "2 - 5" | ./build/release/apps/cli/hugeint-cli
```

### Use it from your CMake project

```cmake
find_package(hugeint 0.1 REQUIRED)   # after `cmake --install build/release`
target_link_libraries(my_app PRIVATE hugeint::hugeint)
```

## Quality

- **Tests:** unit tests, property-based tests (algebraic laws on random
  values), differential tests against 1,400+ reference results from Python's
  exact integers, a regression test for every bug found in the original
  implementation, and CLI end-to-end tests.
- **Sanitizers:** AddressSanitizer + UndefinedBehaviorSanitizer on every PR.
- **Fuzzing:** a libFuzzer target runs on every PR.
- **Static analysis:** `-Wall -Wextra -Wpedantic -Wconversion -Werror`,
  clang-tidy, clang-format.
- **CI:** Linux (GCC, Clang), macOS (Apple Clang), Windows (MSVC).

## Project layout

```
include/hugeint/   public headers
src/               library implementation
apps/cli/          hugeint-cli
tests/             unit, property, regression, fuzz, install smoke test
tools/             test-data generators
docs/              roadmap, design decisions, audit of the original code
legacy/            the original 2023 implementation, kept for reference (not built)
```

## Design in one paragraph

A `BigInt` is a sign plus a little-endian vector of 32-bit limbs. Zero is an
empty vector and is never negative, so every value has exactly one
representation and `==` is a plain member comparison. Memory is owned by
`std::vector` (rule of zero), so copies are deep and moves are free. The
library never prints, never exits, and never uses magic values: errors are
`ParseResult` values or exceptions. See [docs/adr](docs/adr) for the reasoning.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). Security issues: see [SECURITY.md](SECURITY.md).
