// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// libFuzzer entry point. Splits the input at the first '|' into two operands,
// parses both, and checks invariants and algebraic identities. Any crash,
// sanitizer report or failed check is a bug.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

#include "hugeint/bigint.hpp"

namespace {

void check(bool condition) {
    if (!condition) {
        std::abort();
    }
}

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view input{reinterpret_cast<const char*>(data), size};
    const std::size_t split = input.find('|');
    const std::string_view left = input.substr(0, split);
    const std::string_view right =
        split == std::string_view::npos ? std::string_view{} : input.substr(split + 1);

    const hugeint::ParseOptions limits{.max_digits = 4096};
    const auto a = hugeint::BigInt::parse(left, limits);
    const auto b = hugeint::BigInt::parse(right, limits);
    if (!a || !b) {
        return 0;
    }
    const hugeint::BigInt& x = *a.value;
    const hugeint::BigInt& y = *b.value;

    check(x.invariants_hold() && y.invariants_hold());
    check(hugeint::BigInt{x.to_string()} == x);
    const hugeint::BigInt sum = x + y;
    const hugeint::BigInt product = x * y;
    check(sum.invariants_hold() && product.invariants_hold());
    check(sum - y == x);
    check(x - y == -(y - x));
    check(product == y * x);
    check(product.sign() == x.sign() * y.sign());
    return 0;
}
