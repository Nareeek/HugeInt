// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// Property-based tests: algebraic laws checked on many random values. A fixed
// seed keeps runs reproducible; failures print the offending operands.
#include <gtest/gtest.h>

#include <cstdint>
#include <random>
#include <string>

#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

constexpr int iterations = 500;

class RandomBigInts {
public:
    explicit RandomBigInts(std::uint64_t seed) : engine_{seed} {}

    /// A random value with up to `max_digits` decimal digits, either sign.
    BigInt next(int max_digits = 120) {
        std::uniform_int_distribution<int> length_dist{1, max_digits};
        std::uniform_int_distribution<int> digit_dist{0, 9};
        const int length = length_dist(engine_);
        std::string text;
        if (std::bernoulli_distribution{0.4}(engine_)) {
            text += '-';
        }
        for (int i = 0; i < length; ++i) {
            text += static_cast<char>('0' + digit_dist(engine_));
        }
        return BigInt{text};
    }

    std::int64_t next_int64() { return std::uniform_int_distribution<std::int64_t>{}(engine_); }

private:
    std::mt19937_64 engine_;
};

TEST(BigIntProperties, AdditionIsCommutativeAndAssociative) {
    RandomBigInts rng{1};
    for (int i = 0; i < iterations; ++i) {
        const BigInt a = rng.next();
        const BigInt b = rng.next();
        const BigInt c = rng.next();
        ASSERT_EQ(a + b, b + a) << a << ", " << b;
        ASSERT_EQ((a + b) + c, a + (b + c)) << a << ", " << b << ", " << c;
    }
}

TEST(BigIntProperties, SubtractionUndoesAddition) {
    RandomBigInts rng{2};
    for (int i = 0; i < iterations; ++i) {
        const BigInt a = rng.next();
        const BigInt b = rng.next();
        ASSERT_EQ((a + b) - b, a) << a << ", " << b;
        ASSERT_EQ(a - b, -(b - a)) << a << ", " << b;
        ASSERT_TRUE((a - a).is_zero());
    }
}

TEST(BigIntProperties, MultiplicationLaws) {
    RandomBigInts rng{3};
    for (int i = 0; i < iterations; ++i) {
        const BigInt a = rng.next(60);
        const BigInt b = rng.next(60);
        const BigInt c = rng.next(60);
        ASSERT_EQ(a * b, b * a) << a << ", " << b;
        ASSERT_EQ((a * b) * c, a * (b * c)) << a << ", " << b << ", " << c;
        ASSERT_EQ(a * (b + c), a * b + a * c) << a << ", " << b << ", " << c;
        ASSERT_EQ(a * 1, a);
        ASSERT_TRUE((a * 0).is_zero());
        ASSERT_EQ((a * b).sign(), a.sign() * b.sign());
    }
}

TEST(BigIntProperties, TextRoundTrip) {
    RandomBigInts rng{4};
    for (int i = 0; i < iterations; ++i) {
        const BigInt a = rng.next(400);
        ASSERT_EQ(BigInt{a.to_string()}, a);
        ASSERT_TRUE(a.invariants_hold());
    }
}

TEST(BigIntProperties, OrderingIsConsistentWithSubtraction) {
    RandomBigInts rng{5};
    for (int i = 0; i < iterations; ++i) {
        const BigInt a = rng.next(40);
        const BigInt b = rng.next(40);
        const int diff_sign = (a - b).sign();
        ASSERT_EQ(a < b, diff_sign < 0) << a << ", " << b;
        ASSERT_EQ(a == b, diff_sign == 0) << a << ", " << b;
    }
}

#if defined(__SIZEOF_INT128__)
// Differential check against the compiler's 128-bit integers.
__extension__ using Int128 = __int128;            // NOLINT
__extension__ using UInt128 = unsigned __int128;  // NOLINT

TEST(BigIntProperties, MatchesInt128ForSmallOperands) {
    RandomBigInts rng{6};
    auto to_text = [](Int128 v) {
        if (v == 0) {
            return std::string{"0"};
        }
        const bool negative = v < 0;
        UInt128 m = negative ? UInt128{0} - static_cast<UInt128>(v) : static_cast<UInt128>(v);
        std::string s;
        while (m != 0) {
            s.insert(s.begin(), static_cast<char>('0' + static_cast<int>(m % 10)));
            m /= 10;
        }
        return negative ? "-" + s : s;
    };
    for (int i = 0; i < iterations * 4; ++i) {
        const std::int64_t x = rng.next_int64();
        const std::int64_t y = rng.next_int64();
        const Int128 wx = x;
        const Int128 wy = y;
        ASSERT_EQ((BigInt{x} + BigInt{y}).to_string(), to_text(wx + wy)) << x << " + " << y;
        ASSERT_EQ((BigInt{x} - BigInt{y}).to_string(), to_text(wx - wy)) << x << " - " << y;
        ASSERT_EQ((BigInt{x} * BigInt{y}).to_string(), to_text(wx * wy)) << x << " * " << y;
    }
}
#endif

}  // namespace
