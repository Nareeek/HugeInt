// Part of HugeInt — https://github.com/Nareeek/HugeInt
// std::format support: std::format("{}", big) and std::format("{:>40}", big).
#pragma once

#include <format>
#include <string_view>

#include "hugeint/bigint.hpp"

template <>
struct std::formatter<hugeint::BigInt, char> : std::formatter<std::string_view, char> {
    auto format(const hugeint::BigInt& value, std::format_context& ctx) const {
        return std::formatter<std::string_view, char>::format(value.to_string(), ctx);
    }
};
