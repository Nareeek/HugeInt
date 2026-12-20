// Part of HugeInt — https://github.com/Nareeek/HugeInt
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>

#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

TEST(BigIntConstruction, DefaultIsZero) {
    const BigInt zero;
    EXPECT_TRUE(zero.is_zero());
    EXPECT_FALSE(zero.is_negative());
    EXPECT_EQ(zero.sign(), 0);
    EXPECT_EQ(zero.limb_count(), 0U);
    EXPECT_EQ(zero.to_string(), "0");
    EXPECT_TRUE(zero.invariants_hold());
}

TEST(BigIntConstruction, FromSmallIntegers) {
    EXPECT_EQ(BigInt{0}.to_string(), "0");
    EXPECT_EQ(BigInt{1}.to_string(), "1");
    EXPECT_EQ(BigInt{-1}.to_string(), "-1");
    EXPECT_EQ(BigInt{42U}.to_string(), "42");
    EXPECT_EQ(BigInt{static_cast<signed char>(-128)}.to_string(), "-128");
    EXPECT_EQ(BigInt{static_cast<unsigned short>(65535)}.to_string(), "65535");
}

// The old implementation used -111, -222, -333 and -444 as hidden status
// flags, so these ordinary values were mis-handled. They must be ordinary now.
TEST(BigIntConstruction, FormerSentinelValuesAreOrdinaryNumbers) {
    for (const int value : {-111, -222, -333, -444}) {
        const BigInt big{value};
        EXPECT_EQ(big.to_string(), std::to_string(value));
        EXPECT_EQ(big.to<int>(), value);
    }
}

TEST(BigIntConstruction, FromExtremeIntegersIsExact) {
    constexpr auto i64_min = std::numeric_limits<std::int64_t>::min();
    constexpr auto i64_max = std::numeric_limits<std::int64_t>::max();
    constexpr auto u64_max = std::numeric_limits<std::uint64_t>::max();
    EXPECT_EQ(BigInt{i64_min}.to_string(), "-9223372036854775808");
    EXPECT_EQ(BigInt{i64_max}.to_string(), "9223372036854775807");
    EXPECT_EQ(BigInt{u64_max}.to_string(), "18446744073709551615");
    EXPECT_EQ(BigInt{std::numeric_limits<int>::min()}.to_string(), "-2147483648");
}

TEST(BigIntConstruction, BoolIsNotAcceptedImplicitly) {
    static_assert(!std::is_constructible_v<BigInt, bool>);
    static_assert(std::is_constructible_v<BigInt, long long>);
    static_assert(std::is_nothrow_move_constructible_v<BigInt>);
    static_assert(std::is_nothrow_move_assignable_v<BigInt>);
    SUCCEED();
}

TEST(BigIntConstruction, CopyIsDeepAndMoveLeavesValidState) {
    BigInt original{"123456789012345678901234567890"};
    BigInt copy = original;
    copy += 1;
    EXPECT_EQ(original.to_string(), "123456789012345678901234567890");
    EXPECT_EQ(copy.to_string(), "123456789012345678901234567891");

    BigInt moved = std::move(original);
    EXPECT_EQ(moved.to_string(), "123456789012345678901234567890");
}

TEST(BigIntConversion, ToBuiltInWhenItFits) {
    EXPECT_EQ(BigInt{"127"}.to<std::int8_t>(), std::int8_t{127});
    EXPECT_EQ(BigInt{"128"}.to<std::int8_t>(), std::nullopt);
    EXPECT_EQ(BigInt{"-128"}.to<std::int8_t>(), std::int8_t{-128});
    EXPECT_EQ(BigInt{"-129"}.to<std::int8_t>(), std::nullopt);
    EXPECT_EQ(BigInt{"-1"}.to<unsigned>(), std::nullopt);
    EXPECT_EQ(BigInt{"4294967295"}.to<std::uint32_t>(), 4294967295U);
    EXPECT_EQ(BigInt{"4294967296"}.to<std::uint32_t>(), std::nullopt);
    EXPECT_EQ(BigInt{"-9223372036854775808"}.to<std::int64_t>(), std::numeric_limits<std::int64_t>::min());
    EXPECT_EQ(BigInt{"9223372036854775808"}.to<std::int64_t>(), std::nullopt);
    EXPECT_EQ(BigInt{"18446744073709551615"}.to<std::uint64_t>(), std::numeric_limits<std::uint64_t>::max());
    EXPECT_EQ(BigInt{"18446744073709551616"}.to<std::uint64_t>(), std::nullopt);
    EXPECT_EQ(BigInt{}.to<int>(), 0);
}

TEST(BigIntObservers, BitLength) {
    EXPECT_EQ(BigInt{0}.bit_length(), 0U);
    EXPECT_EQ(BigInt{1}.bit_length(), 1U);
    EXPECT_EQ(BigInt{-255}.bit_length(), 8U);
    EXPECT_EQ(BigInt{"4294967296"}.bit_length(), 33U);
}

}  // namespace
