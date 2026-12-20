// Part of HugeInt — https://github.com/Nareeek/HugeInt
#include <gtest/gtest.h>

#include <algorithm>
#include <compare>
#include <unordered_set>
#include <vector>

#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

TEST(BigIntComparison, OrdersAcrossSignsAndSizes) {
    std::vector<BigInt> values = {BigInt{"100000000000000000000"},
                                  BigInt{-1},
                                  BigInt{0},
                                  BigInt{"-100000000000000000000"},
                                  BigInt{1},
                                  BigInt{"-2"},
                                  BigInt{"4294967296"},
                                  BigInt{"4294967295"}};
    std::sort(values.begin(), values.end());
    const std::vector<BigInt> expected = {BigInt{"-100000000000000000000"},
                                          BigInt{-2},
                                          BigInt{-1},
                                          BigInt{0},
                                          BigInt{1},
                                          BigInt{"4294967295"},
                                          BigInt{"4294967296"},
                                          BigInt{"100000000000000000000"}};
    EXPECT_EQ(values, expected);
}

TEST(BigIntComparison, ThreeWay) {
    EXPECT_EQ(BigInt{-3} <=> BigInt{-2}, std::strong_ordering::less);
    EXPECT_EQ(BigInt{-2} <=> BigInt{-3}, std::strong_ordering::greater);
    EXPECT_EQ(BigInt{7} <=> BigInt{7}, std::strong_ordering::equal);
    EXPECT_TRUE(BigInt{"-0"} == BigInt{0});
    EXPECT_TRUE(BigInt{5} > 4);
    EXPECT_TRUE(BigInt{-5} < 0);
}

TEST(BigIntHash, EqualValuesHashEqual) {
    std::unordered_set<BigInt> set;
    set.insert(BigInt{"123456789012345678901234567890"});
    set.insert(BigInt{"123456789012345678901234567890"});
    set.insert(BigInt{"-123456789012345678901234567890"});
    set.insert(BigInt{0});
    set.insert(BigInt{"-0"});
    EXPECT_EQ(set.size(), 3U);
}

}  // namespace
