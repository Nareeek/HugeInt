// Part of HugeInt — https://github.com/Nareeek/HugeInt
#include <gtest/gtest.h>

#include <format>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "hugeint/hugeint.hpp"

namespace {

using hugeint::BigInt;
using hugeint::ParseError;

struct ParseCase {
    const char* input;
    const char* expected;  // canonical text, or nullptr when parsing must fail
    ParseError error;
};

// Readable test names in ctest/gtest output, e.g. "input='12a3'".
void PrintTo(const ParseCase& c, std::ostream* os) {
    *os << "input='" << c.input << "'";
}

class BigIntParse : public ::testing::TestWithParam<ParseCase> {};

TEST_P(BigIntParse, ProducesCanonicalValueOrError) {
    const ParseCase& c = GetParam();
    const hugeint::ParseResult result = BigInt::parse(c.input);
    EXPECT_EQ(result.error, c.error) << "input: '" << c.input << "'";
    if (c.expected != nullptr) {
        ASSERT_TRUE(result.ok());
        ASSERT_TRUE(result.value.has_value());
        EXPECT_EQ(result.value->to_string(), c.expected);
        EXPECT_TRUE(result.value->invariants_hold());
    } else {
        EXPECT_FALSE(result.value.has_value());
    }
}

INSTANTIATE_TEST_SUITE_P(
    Valid, BigIntParse,
    ::testing::Values(ParseCase{"0", "0", ParseError::none}, ParseCase{"-0", "0", ParseError::none},
                      ParseCase{"+0", "0", ParseError::none}, ParseCase{"000", "0", ParseError::none},
                      ParseCase{"007", "7", ParseError::none}, ParseCase{"+5", "5", ParseError::none},
                      ParseCase{"-000123", "-123", ParseError::none},
                      ParseCase{"999999999", "999999999", ParseError::none},
                      ParseCase{"1000000000", "1000000000", ParseError::none},
                      ParseCase{"4294967296", "4294967296", ParseError::none},
                      ParseCase{"-123456789012345678901234567890", "-123456789012345678901234567890",
                                ParseError::none}));

INSTANTIATE_TEST_SUITE_P(Invalid, BigIntParse,
                         ::testing::Values(ParseCase{"", nullptr, ParseError::empty},
                                           ParseCase{"-", nullptr, ParseError::missing_digits},
                                           ParseCase{"+", nullptr, ParseError::missing_digits},
                                           ParseCase{"12a3", nullptr, ParseError::invalid_character},
                                           ParseCase{" 12", nullptr, ParseError::invalid_character},
                                           ParseCase{"12 ", nullptr, ParseError::invalid_character},
                                           ParseCase{"--1", nullptr, ParseError::invalid_character},
                                           ParseCase{"1-", nullptr, ParseError::invalid_character},
                                           ParseCase{"1.5", nullptr, ParseError::invalid_character},
                                           ParseCase{"0x10", nullptr, ParseError::invalid_character},
                                           ParseCase{"1e10", nullptr, ParseError::invalid_character}));

TEST(BigIntParseLimits, RejectsTooManyDigits) {
    const hugeint::ParseOptions options{.max_digits = 5};
    EXPECT_TRUE(BigInt::parse("12345", options).ok());
    EXPECT_EQ(BigInt::parse("123456", options).error, ParseError::too_long);
    // Leading zeros do not count toward the limit.
    EXPECT_TRUE(BigInt::parse("0000012345", options).ok());
}

TEST(BigIntParse, ThrowingConstructorReportsReason) {
    EXPECT_THROW(BigInt{"12a"}, std::invalid_argument);
    EXPECT_THROW(BigInt{""}, std::invalid_argument);
    EXPECT_NO_THROW(BigInt{"-42"});
}

TEST(BigIntParse, RoundTripsLongValues) {
    std::string digits = "9";
    for (int i = 0; i < 2000; ++i) {
        digits += static_cast<char>('0' + (i * 7) % 10);
    }
    EXPECT_EQ(BigInt{digits}.to_string(), digits);
    EXPECT_EQ(BigInt{"-" + digits}.to_string(), "-" + digits);
}

TEST(BigIntFormat, ChunkBoundariesKeepInnerZeros) {
    // Values whose base-1e9 chunks contain leading zeros.
    EXPECT_EQ(BigInt{"1000000000000000001"}.to_string(), "1000000000000000001");
    EXPECT_EQ(BigInt{"1000000000"}.to_string(), "1000000000");
    EXPECT_EQ(BigInt{"-5000000000000000000000"}.to_string(), "-5000000000000000000000");
}

TEST(BigIntStreams, WritesPlainDecimal) {
    std::ostringstream os;
    os << BigInt{"-12345678901234567890"} << ' ' << BigInt{};
    EXPECT_EQ(os.str(), "-12345678901234567890 0");
}

TEST(BigIntStreams, ReadsTokensAndFlagsBadInput) {
    std::istringstream in{"123 -456 oops 7"};
    BigInt a;
    BigInt b;
    BigInt c{99};
    in >> a >> b;
    EXPECT_EQ(a, BigInt{123});
    EXPECT_EQ(b, BigInt{-456});
    in >> c;
    EXPECT_TRUE(in.fail());
    EXPECT_EQ(c, BigInt{99}) << "value must be unchanged on failure";
}

TEST(BigIntFormat, StdFormat) {
    EXPECT_EQ(std::format("{}", BigInt{"-42"}), "-42");
    EXPECT_EQ(std::format("[{:>6}]", BigInt{123}), "[   123]");
}

TEST(BigIntLiterals, UserDefinedLiteral) {
    using namespace hugeint::literals;
    const BigInt x = 123456789012345678901234567890_big;
    EXPECT_EQ(x.to_string(), "123456789012345678901234567890");
}

TEST(ParseErrorText, EveryErrorHasDescription) {
    for (const ParseError e : {ParseError::none, ParseError::empty, ParseError::missing_digits,
                               ParseError::invalid_character, ParseError::too_long}) {
        EXPECT_FALSE(hugeint::to_string(e).empty());
    }
}

}  // namespace
