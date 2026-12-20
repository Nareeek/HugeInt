// Part of HugeInt — https://github.com/Nareeek/HugeInt
#include <gtest/gtest.h>

#include <string>

#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

BigInt big(const char* text) {
    return BigInt{std::string_view{text}};
}

TEST(BigIntAddition, CarriesAcrossLimbs) {
    EXPECT_EQ(big("4294967295") + 1, big("4294967296"));
    EXPECT_EQ(big("18446744073709551615") + 1, big("18446744073709551616"));
    EXPECT_EQ(big("999999999999") + 1, big("1000000000000"));
}

TEST(BigIntAddition, MixedSigns) {
    EXPECT_EQ(BigInt{5} + BigInt{-3}, BigInt{2});
    EXPECT_EQ(BigInt{3} + BigInt{-5}, BigInt{-2});
    EXPECT_EQ(BigInt{-5} + BigInt{5}, BigInt{0});
    EXPECT_FALSE((BigInt{-5} + BigInt{5}).is_negative()) << "no negative zero";
    EXPECT_EQ(big("123456789012") + BigInt{-1}, big("123456789011"));
}

TEST(BigIntSubtraction, BorrowsAcrossLimbs) {
    EXPECT_EQ(big("4294967296") - 1, big("4294967295"));
    EXPECT_EQ(big("18446744073709551616") - 1, big("18446744073709551615"));
    EXPECT_EQ(big("1000000000000000000000") - 1, big("999999999999999999999"));
}

TEST(BigIntSubtraction, ResultSignFollowsMagnitude) {
    EXPECT_EQ(BigInt{0} - 1, BigInt{-1});
    EXPECT_EQ(BigInt{-1} - BigInt{-1}, BigInt{0});
    EXPECT_EQ(BigInt{-3} - BigInt{-5}, BigInt{2});
    EXPECT_EQ(BigInt{-5} - BigInt{3}, BigInt{-8});
    EXPECT_EQ(big("12345678901234567890") - big("12345678901234567891"), BigInt{-1});
}

TEST(BigIntMultiplication, Signs) {
    EXPECT_EQ(BigInt{6} * BigInt{7}, BigInt{42});
    EXPECT_EQ(BigInt{-6} * BigInt{7}, BigInt{-42});
    EXPECT_EQ(BigInt{-6} * BigInt{-7}, BigInt{42});
    EXPECT_EQ(BigInt{-6} * BigInt{0}, BigInt{0});
    EXPECT_FALSE((BigInt{-6} * BigInt{0}).is_negative()) << "no negative zero";
}

TEST(BigIntMultiplication, LargeKnownProducts) {
    EXPECT_EQ(big("12345678901234567890") * big("98765432109876543210"),
              big("1219326311370217952237463801111263526900"));
    EXPECT_EQ(big("18446744073709551615") * big("18446744073709551615"),
              big("340282366920938463426481119284349108225"));
    EXPECT_EQ(BigInt{100000} * BigInt{-100000}, big("-10000000000"));
}

TEST(BigIntMultiplication, PowersOfTen) {
    BigInt value{1};
    std::string expected = "1";
    for (int i = 0; i < 300; ++i) {
        value *= 10;
        expected += '0';
        ASSERT_EQ(value.to_string(), expected);
    }
}

TEST(BigIntArithmetic, SelfAssignmentForms) {
    BigInt x{"123456789012345678901234567890"};
    x += x;
    EXPECT_EQ(x, big("246913578024691357802469135780"));
    x -= x;
    EXPECT_EQ(x, BigInt{0});
    BigInt y{"-99999999999999999999"};
    y *= y;
    EXPECT_EQ(y, big("9999999999999999999800000000000000000001"));
}

TEST(BigIntArithmetic, UnaryAndIncrement) {
    BigInt x{"-5"};
    EXPECT_EQ(-x, BigInt{5});
    EXPECT_EQ(-BigInt{0}, BigInt{0});
    EXPECT_FALSE((-BigInt{0}).is_negative());
    EXPECT_EQ(abs(x), BigInt{5});
    EXPECT_EQ(x++, BigInt{-5});
    EXPECT_EQ(x, BigInt{-4});
    EXPECT_EQ(--x, BigInt{-5});
    BigInt y{-1};
    ++y;
    EXPECT_TRUE(y.is_zero());
    EXPECT_FALSE(y.is_negative());
}

TEST(BigIntArithmetic, MixesWithBuiltInIntegers) {
    const BigInt x{"10000000000000000000"};
    EXPECT_EQ(x + 1, big("10000000000000000001"));
    EXPECT_EQ(x * -2, big("-20000000000000000000"));
    EXPECT_EQ(x - 10000000000000000000ULL, BigInt{0});
}

}  // namespace
