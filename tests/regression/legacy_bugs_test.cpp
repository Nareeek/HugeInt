// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// One test per bug found in the original (2023) implementation, documented in
// docs/legacy-audit.md. They keep those bugs from ever coming back.
#include <gtest/gtest.h>

#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

TEST(LegacyBugs, SubtractionBorrowsAcrossDigitGroups) {
    EXPECT_EQ(BigInt{"123456789012"} + BigInt{-1}, BigInt{"123456789011"});
}

TEST(LegacyBugs, CarryKeepsAllZeros) {
    EXPECT_EQ(BigInt{"999999999999"} + 1, BigInt{"1000000000000"});
}

TEST(LegacyBugs, NoLeadingZerosInOutput) {
    EXPECT_EQ((BigInt{2147483647} + 1).to_string(), "2147483648");
    EXPECT_EQ((BigInt{-2147483647 - 1} - 1).to_string(), "-2147483649");
}

TEST(LegacyBugs, NegativeDifferenceKeepsSign) {
    EXPECT_EQ(BigInt{"12345678901234567890"} + BigInt{"-12345678901234567891"}, BigInt{-1});
}

TEST(LegacyBugs, LargeProductIsExact) {
    EXPECT_EQ(BigInt{"12345678901234567890"} * BigInt{"98765432109876543210"},
              BigInt{"1219326311370217952237463801111263526900"});
}

TEST(LegacyBugs, MixedSignProductDoesNotOverflow) {
    EXPECT_EQ(BigInt{100000} * BigInt{-100000}, BigInt{"-10000000000"});
}

TEST(LegacyBugs, FormerSentinelValuesComputeNormally) {
    EXPECT_EQ(BigInt{-111} * 1, BigInt{-111});
    EXPECT_EQ(BigInt{-333} + 5, BigInt{-328});
}

TEST(LegacyBugs, ExplicitPlusSignIsAccepted) {
    EXPECT_EQ(BigInt{"+5"} + 3, BigInt{8});
}

TEST(LegacyBugs, LoneSignIsRejectedNotZero) {
    EXPECT_FALSE(BigInt::parse("-").ok());
    EXPECT_THROW(BigInt{"-"}, std::invalid_argument);
}

}  // namespace
