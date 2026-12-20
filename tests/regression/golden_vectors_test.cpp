// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// Differential tests: results must match reference values computed with
// Python's exact integers (see tools/generate_golden_vectors.py).
#include <gtest/gtest.h>

#include <string>

#include "../support/test_vectors.hpp"
#include "hugeint/bigint.hpp"

namespace {

using hugeint::BigInt;

BigInt apply(const std::string& op, const BigInt& lhs, const BigInt& rhs) {
    if (op == "+") {
        return lhs + rhs;
    }
    if (op == "-") {
        return lhs - rhs;
    }
    if (op == "*") {
        return lhs * rhs;
    }
    throw std::invalid_argument("unknown operator in test data: " + op);
}

void check_file(const std::string& file_name, std::size_t minimum_cases) {
    const auto cases = hugeint::test::load_binary_cases(file_name);
    ASSERT_GE(cases.size(), minimum_cases) << file_name << " looks truncated";
    for (const auto& c : cases) {
        const BigInt result = apply(c.op, BigInt{c.lhs}, BigInt{c.rhs});
        ASSERT_EQ(result.to_string(), c.expected)
            << file_name << ":" << c.line << ": " << c.lhs << ' ' << c.op << ' ' << c.rhs;
        ASSERT_TRUE(result.invariants_hold());
    }
}

TEST(GoldenVectors, MatchPythonReference) {
    check_file("golden_vectors.txt", 1000);
}

TEST(GoldenVectors, LegacyAuditCasesAllPass) {
    check_file("legacy_audit_cases.txt", 398);
}

}  // namespace
