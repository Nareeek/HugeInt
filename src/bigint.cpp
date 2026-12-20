// Part of HugeInt — https://github.com/Nareeek/HugeInt
#include "hugeint/bigint.hpp"

#include <algorithm>
#include <bit>
#include <cassert>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace hugeint {
namespace {

using Limb = BigInt::limb_type;
using DoubleLimb = std::uint64_t;
using Magnitude = std::vector<Limb>;

static_assert(sizeof(DoubleLimb) == 2 * sizeof(Limb), "DoubleLimb must hold a limb product");

/// Largest power of ten that fits in one limb, and its exponent. Decimal text
/// is converted in chunks of this many digits.
constexpr Limb decimal_chunk_base = 1'000'000'000U;
constexpr std::size_t decimal_chunk_digits = 9;

void trim(Magnitude& m) noexcept {
    while (!m.empty() && m.back() == 0) {
        m.pop_back();
    }
}

/// Three-way comparison of two normalized magnitudes.
std::strong_ordering compare_magnitudes(const Magnitude& a, const Magnitude& b) noexcept {
    if (a.size() != b.size()) {
        return a.size() <=> b.size();
    }
    for (std::size_t i = a.size(); i-- > 0;) {
        if (a[i] != b[i]) {
            return a[i] <=> b[i];
        }
    }
    return std::strong_ordering::equal;
}

/// a += b (magnitudes).
void add_magnitude_in_place(Magnitude& a, const Magnitude& b) {
    if (a.size() < b.size()) {
        a.resize(b.size(), 0);
    }
    DoubleLimb carry = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const DoubleLimb rhs = i < b.size() ? b[i] : 0;
        if (i >= b.size() && carry == 0) {
            break;  // nothing left to propagate
        }
        const DoubleLimb sum = DoubleLimb{a[i]} + rhs + carry;
        a[i] = static_cast<Limb>(sum);
        carry = sum >> BigInt::limb_bits;
    }
    if (carry != 0) {
        a.push_back(static_cast<Limb>(carry));
    }
}

/// a -= b (magnitudes). Precondition: |a| >= |b|.
void subtract_magnitude_in_place(Magnitude& a, const Magnitude& b) noexcept {
    assert(compare_magnitudes(a, b) != std::strong_ordering::less);
    Limb borrow = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const Limb rhs = i < b.size() ? b[i] : 0;
        if (i >= b.size() && borrow == 0) {
            break;
        }
        const Limb lhs = a[i];
        const Limb diff = lhs - rhs - borrow;  // unsigned wrap-around is intended
        borrow = (lhs < rhs || (lhs == rhs && borrow != 0)) ? 1U : 0U;
        a[i] = diff;
    }
    trim(a);
}

/// Schoolbook multiplication, O(n*m). Faster algorithms (Karatsuba, Toom-3,
/// NTT) are planned behind size thresholds; see docs/ROADMAP.md.
Magnitude multiply_magnitudes(const Magnitude& a, const Magnitude& b) {
    if (a.empty() || b.empty()) {
        return {};
    }
    Magnitude result(a.size() + b.size(), 0);
    for (std::size_t i = 0; i < a.size(); ++i) {
        DoubleLimb carry = 0;
        const DoubleLimb ai = a[i];
        if (ai == 0) {
            continue;
        }
        for (std::size_t j = 0; j < b.size(); ++j) {
            // ai*b[j] + result + carry <= (2^32-1)^2 + 2*(2^32-1) = 2^64-1: no overflow.
            const DoubleLimb cur = ai * b[j] + result[i + j] + carry;
            result[i + j] = static_cast<Limb>(cur);
            carry = cur >> BigInt::limb_bits;
        }
        result[i + b.size()] = static_cast<Limb>(carry);
    }
    trim(result);
    return result;
}

/// m = m * factor + addend, for single-limb factor and addend.
void multiply_add_small(Magnitude& m, Limb factor, Limb addend) {
    DoubleLimb carry = addend;
    for (Limb& limb : m) {
        const DoubleLimb cur = DoubleLimb{limb} * factor + carry;
        limb = static_cast<Limb>(cur);
        carry = cur >> BigInt::limb_bits;
    }
    if (carry != 0) {
        m.push_back(static_cast<Limb>(carry));
    }
}

/// m /= divisor, returns the remainder. Precondition: divisor != 0.
Limb divide_small_in_place(Magnitude& m, Limb divisor) noexcept {
    assert(divisor != 0);
    DoubleLimb remainder = 0;
    for (std::size_t i = m.size(); i-- > 0;) {
        const DoubleLimb cur = (remainder << BigInt::limb_bits) | m[i];
        m[i] = static_cast<Limb>(cur / divisor);
        remainder = cur % divisor;
    }
    trim(m);
    return static_cast<Limb>(remainder);
}

bool is_digit(char c) noexcept {
    return c >= '0' && c <= '9';
}

}  // namespace

// ----- ParseError -----------------------------------------------------------

std::string_view to_string(ParseError error) noexcept {
    switch (error) {
        case ParseError::none:
            return "no error";
        case ParseError::empty:
            return "input is empty";
        case ParseError::missing_digits:
            return "sign without digits";
        case ParseError::invalid_character:
            return "input contains a character that is not a digit";
        case ParseError::too_long:
            return "input has more digits than allowed";
    }
    return "unknown parse error";
}

// ----- construction ---------------------------------------------------------

BigInt::BigInt(std::string_view decimal) {
    ParseResult result = parse(decimal);
    if (!result.value.has_value()) {
        throw std::invalid_argument("hugeint::BigInt: " + std::string{hugeint::to_string(result.error)});
    }
    *this = std::move(*result.value);
}

ParseResult BigInt::parse(std::string_view text, const ParseOptions& options) {
    if (text.empty()) {
        return {std::nullopt, ParseError::empty};
    }
    bool negative = false;
    if (text.front() == '+' || text.front() == '-') {
        negative = text.front() == '-';
        text.remove_prefix(1);
        if (text.empty()) {
            return {std::nullopt, ParseError::missing_digits};
        }
    }
    if (!std::all_of(text.begin(), text.end(), is_digit)) {
        return {std::nullopt, ParseError::invalid_character};
    }
    // Leading zeros carry no value and do not count toward the limit.
    const std::size_t first_significant = text.find_first_not_of('0');
    if (first_significant == std::string_view::npos) {
        return {BigInt{}, ParseError::none};  // "0", "-000", ...
    }
    text.remove_prefix(first_significant);
    if (text.size() > options.max_digits) {
        return {std::nullopt, ParseError::too_long};
    }

    BigInt value;
    // ~3.32 bits per decimal digit; reserve once to avoid regrowth.
    value.limbs_.reserve(text.size() / 9 + 1);
    // The first chunk takes the leftover digits so the rest are exactly 9 long.
    std::size_t chunk_length = text.size() % decimal_chunk_digits;
    if (chunk_length == 0) {
        chunk_length = decimal_chunk_digits;
    }
    while (!text.empty()) {
        Limb chunk = 0;
        Limb scale = 1;
        for (std::size_t i = 0; i < chunk_length; ++i) {
            chunk = chunk * 10 + static_cast<Limb>(text[i] - '0');
            scale *= 10;
        }
        multiply_add_small(value.limbs_, scale, chunk);
        text.remove_prefix(chunk_length);
        chunk_length = decimal_chunk_digits;
    }
    value.negative_ = negative;
    value.normalize();
    return {std::move(value), ParseError::none};
}

// ----- observers ------------------------------------------------------------

std::size_t BigInt::bit_length() const noexcept {
    if (limbs_.empty()) {
        return 0;
    }
    return (limbs_.size() - 1) * limb_bits + static_cast<std::size_t>(std::bit_width(limbs_.back()));
}

std::string BigInt::to_string() const {
    if (is_zero()) {
        return "0";
    }
    // Peel off 9 decimal digits at a time (least significant first).
    // O(n^2); divide-and-conquer conversion is planned for huge values.
    Magnitude work = limbs_;
    std::vector<Limb> chunks;
    chunks.reserve(work.size() * 32 / 29 + 1);
    while (!work.empty()) {
        chunks.push_back(divide_small_in_place(work, decimal_chunk_base));
    }

    std::string out;
    out.reserve(chunks.size() * decimal_chunk_digits + 1);
    if (negative_) {
        out.push_back('-');
    }
    out += std::to_string(chunks.back());
    for (std::size_t i = chunks.size() - 1; i-- > 0;) {
        const std::string part = std::to_string(chunks[i]);
        out.append(decimal_chunk_digits - part.size(), '0');
        out += part;
    }
    return out;
}

bool BigInt::invariants_hold() const noexcept {
    const bool no_leading_zero_limb = limbs_.empty() || limbs_.back() != 0;
    const bool zero_is_positive = !limbs_.empty() || !negative_;
    return no_leading_zero_limb && zero_is_positive;
}

void BigInt::normalize() noexcept {
    trim(limbs_);
    if (limbs_.empty()) {
        negative_ = false;
    }
}

// ----- arithmetic -----------------------------------------------------------

BigInt BigInt::operator-() const& {
    BigInt result = *this;
    return std::move(result).operator-();
}

BigInt BigInt::operator-() && noexcept {
    if (!is_zero()) {
        negative_ = !negative_;
    }
    return std::move(*this);
}

BigInt& BigInt::operator+=(const BigInt& rhs) {
    if (negative_ == rhs.negative_) {
        add_magnitude_in_place(limbs_, rhs.limbs_);
    } else if (compare_magnitudes(limbs_, rhs.limbs_) != std::strong_ordering::less) {
        subtract_magnitude_in_place(limbs_, rhs.limbs_);
    } else {
        // |this| < |rhs|: result takes rhs's sign and magnitude |rhs| - |this|.
        Magnitude result = rhs.limbs_;
        subtract_magnitude_in_place(result, limbs_);
        limbs_ = std::move(result);
        negative_ = rhs.negative_;
    }
    normalize();
    assert(invariants_hold());
    return *this;
}

BigInt& BigInt::operator-=(const BigInt& rhs) {
    if (this == &rhs) {
        *this = BigInt{};
        return *this;
    }
    // a - b == a + (-b). Flip rhs's sign logically without copying it.
    if (negative_ != rhs.negative_ || rhs.is_zero()) {
        add_magnitude_in_place(limbs_, rhs.limbs_);
    } else if (compare_magnitudes(limbs_, rhs.limbs_) != std::strong_ordering::less) {
        subtract_magnitude_in_place(limbs_, rhs.limbs_);
    } else {
        Magnitude result = rhs.limbs_;
        subtract_magnitude_in_place(result, limbs_);
        limbs_ = std::move(result);
        negative_ = !negative_;
    }
    normalize();
    assert(invariants_hold());
    return *this;
}

BigInt& BigInt::operator*=(const BigInt& rhs) {
    limbs_ = multiply_magnitudes(limbs_, rhs.limbs_);
    negative_ = negative_ != rhs.negative_;
    normalize();
    assert(invariants_hold());
    return *this;
}

// ----- comparison -----------------------------------------------------------

std::strong_ordering operator<=>(const BigInt& lhs, const BigInt& rhs) noexcept {
    if (lhs.negative_ != rhs.negative_) {
        return lhs.negative_ ? std::strong_ordering::less : std::strong_ordering::greater;
    }
    const std::strong_ordering by_magnitude = compare_magnitudes(lhs.limbs_, rhs.limbs_);
    // For negative numbers a larger magnitude means a smaller value.
    return lhs.negative_ ? 0 <=> by_magnitude : by_magnitude;
}

// ----- streams --------------------------------------------------------------

std::ostream& operator<<(std::ostream& os, const BigInt& value) {
    return os << value.to_string();
}

std::istream& operator>>(std::istream& is, BigInt& value) {
    std::string token;
    if (!(is >> token)) {
        return is;
    }
    ParseResult result = BigInt::parse(token);
    if (!result.value.has_value()) {
        is.setstate(std::ios::failbit);
        return is;
    }
    value = std::move(*result.value);
    return is;
}

}  // namespace hugeint

// ----- hashing --------------------------------------------------------------

std::size_t std::hash<hugeint::BigInt>::operator()(const hugeint::BigInt& value) const noexcept {
    // FNV-1a over the limbs, mixed with the sign.
    std::size_t h = value.negative_ ? 0x9e3779b97f4a7c15ULL : 0xcbf29ce484222325ULL;
    for (const hugeint::BigInt::limb_type limb : value.limbs_) {
        h ^= limb;
        h *= 0x100000001b3ULL;
    }
    return h;
}
