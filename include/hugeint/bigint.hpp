// Part of HugeInt — https://github.com/Nareeek/HugeInt
//
// hugeint::BigInt — an arbitrary-precision signed integer.
//
// Design notes
// ------------
// * Representation: sign + magnitude. The magnitude is a little-endian vector
//   of 32-bit "limbs" (base 2^32). Arithmetic never touches decimal text; text
//   is only used for input and output.
// * Invariants (checked in debug builds by `invariants_hold()`):
//     1. `limbs_` has no trailing (most-significant) zero limbs.
//     2. Zero is represented by an empty `limbs_` and is never negative.
// * Memory: `std::vector` owns the storage (RAII, rule of zero). Copies are
//   deep, moves are O(1) and noexcept.
// * Errors: invalid text is reported through `BigInt::parse` (no exceptions)
//   or as `std::invalid_argument` from the throwing constructor. The library
//   never prints, never calls `exit`, and never uses in-band sentinel values.
#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace hugeint {

/// Why a piece of text could not be parsed as an integer.
enum class ParseError : std::uint8_t {
    none = 0,           ///< Parsing succeeded.
    empty,              ///< The input was empty.
    missing_digits,     ///< A sign with no digits after it, e.g. "-".
    invalid_character,  ///< Something other than an optional sign and digits.
    too_long,           ///< More digits than `ParseOptions::max_digits`.
};

/// Human-readable description of a `ParseError`.
[[nodiscard]] std::string_view to_string(ParseError error) noexcept;

/// Limits applied while parsing untrusted text.
struct ParseOptions {
    /// Upper bound on the number of digits accepted. Protects services that
    /// parse user input from memory/CPU exhaustion. Default: 10 million.
    std::size_t max_digits = 10'000'000;
};

/// Built-in integer types a BigInt can be built from (bool is excluded on
/// purpose: `BigInt{true}` is almost always a bug).
template <typename T>
concept StandardInteger = std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

class BigInt;

/// Result of `BigInt::parse`: either a value or the reason there is none.
struct ParseResult;

class BigInt {
public:
    using limb_type = std::uint32_t;
    static constexpr int limb_bits = std::numeric_limits<limb_type>::digits;

    // ----- construction ---------------------------------------------------

    /// Zero.
    BigInt() noexcept = default;

    /// From any built-in integer, exactly (no overflow, including INT64_MIN).
    /// Implicit on purpose so that `big + 1` and `big == 0` read naturally.
    template <StandardInteger T>
    BigInt(T value) {  // NOLINT(google-explicit-constructor,hicpp-explicit-conversions)
        using U = std::make_unsigned_t<T>;
        U magnitude = static_cast<U>(value);
        if constexpr (std::is_signed_v<T>) {
            if (value < 0) {
                negative_ = true;
                // Two's-complement negation in the unsigned domain is well
                // defined even for the most negative value.
                magnitude = static_cast<U>(U{0} - magnitude);
            }
        }
        while (magnitude != 0) {
            limbs_.push_back(static_cast<limb_type>(magnitude));
            if constexpr (std::numeric_limits<U>::digits > limb_bits) {
                magnitude >>= limb_bits;
            } else {
                magnitude = 0;
            }
        }
    }

    /// From decimal text: optional '+' or '-', then one or more digits.
    /// Throws `std::invalid_argument` on malformed input. Prefer `parse` when
    /// the text comes from a user.
    explicit BigInt(std::string_view decimal);

    /// Non-throwing parse of decimal text. See `ParseOptions` for limits.
    [[nodiscard]] static ParseResult parse(std::string_view text, const ParseOptions& options = {});

    // ----- observers ------------------------------------------------------

    [[nodiscard]] bool is_zero() const noexcept { return limbs_.empty(); }
    [[nodiscard]] bool is_negative() const noexcept { return negative_; }
    /// -1, 0 or +1.
    [[nodiscard]] int sign() const noexcept {
        if (is_zero()) {
            return 0;
        }
        return negative_ ? -1 : 1;
    }
    /// Number of 32-bit limbs in the magnitude (0 for zero).
    [[nodiscard]] std::size_t limb_count() const noexcept { return limbs_.size(); }
    /// Number of bits needed for the magnitude (0 for zero).
    [[nodiscard]] std::size_t bit_length() const noexcept;

    /// Decimal representation, e.g. "-12345". No prefixes, no separators.
    [[nodiscard]] std::string to_string() const;

    /// The value as `T` if it fits, otherwise `std::nullopt`.
    template <StandardInteger T>
    [[nodiscard]] std::optional<T> to() const noexcept;

    /// For debugging and tests: true when the class invariants hold.
    [[nodiscard]] bool invariants_hold() const noexcept;

    // ----- arithmetic -----------------------------------------------------

    [[nodiscard]] BigInt operator-() const&;
    [[nodiscard]] BigInt operator-() && noexcept;
    [[nodiscard]] BigInt operator+() const& { return *this; }

    BigInt& operator+=(const BigInt& rhs);
    BigInt& operator-=(const BigInt& rhs);
    BigInt& operator*=(const BigInt& rhs);

    BigInt& operator++() { return *this += 1; }
    BigInt& operator--() { return *this -= 1; }
    BigInt operator++(int) {
        BigInt old = *this;
        ++*this;
        return old;
    }
    BigInt operator--(int) {
        BigInt old = *this;
        --*this;
        return old;
    }

    [[nodiscard]] friend BigInt operator+(BigInt lhs, const BigInt& rhs) { return lhs += rhs; }
    [[nodiscard]] friend BigInt operator-(BigInt lhs, const BigInt& rhs) { return lhs -= rhs; }
    [[nodiscard]] friend BigInt operator*(const BigInt& lhs, const BigInt& rhs) {
        BigInt result = lhs;
        result *= rhs;
        return result;
    }

    /// Absolute value.
    [[nodiscard]] friend BigInt abs(BigInt value) noexcept {
        value.negative_ = false;
        return value;
    }

    // ----- comparison -----------------------------------------------------

    [[nodiscard]] friend bool operator==(const BigInt&, const BigInt&) noexcept = default;
    friend std::strong_ordering operator<=>(const BigInt& lhs, const BigInt& rhs) noexcept;

    // ----- streams --------------------------------------------------------

    friend std::ostream& operator<<(std::ostream& os, const BigInt& value);
    /// Reads one whitespace-delimited token. On malformed input sets failbit
    /// and leaves `value` unchanged.
    friend std::istream& operator>>(std::istream& is, BigInt& value);

    friend struct std::hash<BigInt>;

private:
    using Magnitude = std::vector<limb_type>;

    void normalize() noexcept;

    std::vector<limb_type> limbs_;  // little-endian magnitude
    bool negative_ = false;         // never true when zero
};

struct ParseResult {
    std::optional<BigInt> value;
    ParseError error = ParseError::none;

    [[nodiscard]] bool ok() const noexcept { return error == ParseError::none; }
    explicit operator bool() const noexcept { return ok(); }
};

// ----- template implementations -------------------------------------------

template <StandardInteger T>
std::optional<T> BigInt::to() const noexcept {
    using U = std::make_unsigned_t<T>;
    constexpr int u_bits = std::numeric_limits<U>::digits;
    if (limbs_.size() * limb_bits > static_cast<std::size_t>(u_bits) + limb_bits) {
        return std::nullopt;
    }
    U magnitude = 0;
    for (std::size_t i = limbs_.size(); i-- > 0;) {
        if constexpr (u_bits > limb_bits) {
            if ((magnitude >> (u_bits - limb_bits)) != 0) {
                return std::nullopt;
            }
            magnitude = static_cast<U>((magnitude << limb_bits) | limbs_[i]);
        } else {
            if (magnitude != 0 || limbs_[i] > std::numeric_limits<U>::max()) {
                return std::nullopt;
            }
            magnitude = static_cast<U>(limbs_[i]);
        }
    }
    if constexpr (std::is_signed_v<T>) {
        constexpr U max_positive = static_cast<U>(std::numeric_limits<T>::max());
        if (!negative_) {
            if (magnitude > max_positive) {
                return std::nullopt;
            }
            return static_cast<T>(magnitude);
        }
        if (magnitude > max_positive + U{1}) {
            return std::nullopt;
        }
        // Negate in the unsigned domain, then convert (well defined in C++20).
        return static_cast<T>(static_cast<U>(U{0} - magnitude));
    } else {
        if (negative_) {
            return std::nullopt;
        }
        return magnitude;
    }
}

namespace literals {
/// `auto x = 123456789012345678901234567890_big;`
[[nodiscard]] inline BigInt operator""_big(const char* digits) {
    return BigInt{std::string_view{digits}};
}
}  // namespace literals

}  // namespace hugeint

template <>
struct std::hash<hugeint::BigInt> {
    [[nodiscard]] std::size_t operator()(const hugeint::BigInt& value) const noexcept;
};
