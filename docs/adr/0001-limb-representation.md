# ADR 0001: Sign-magnitude with 32-bit limbs

**Status:** accepted · **Date:** 2026-12-20

## Context

The original implementation stored a value as either an `int` or a decimal
`std::string`, used special `int` values as status flags, and did arithmetic
on 3-digit text groups. It was slow and produced wrong results for most
inputs (see `docs/legacy-audit.md`).

## Decision

- Store a `BigInt` as a sign flag plus a `std::vector<std::uint32_t>` of limbs
  in base 2^32, least significant first.
- Use 64-bit intermediates for carries and products, so all limb arithmetic is
  in unsigned types with no undefined behaviour.
- Normalize after every operation: no most-significant zero limbs, and zero is
  never negative.
- Decimal text is only for input/output, converted in chunks of 9 digits.

## Consequences

- One canonical representation per value, so equality is member-wise.
- Standard bignum algorithms (Karatsuba, Toom-Cook, NTT, Knuth division) apply
  directly in later phases.
- 32-bit limbs are portable (MSVC lacks `__int128`). A 64-bit-limb build can be
  added later behind the same interface if benchmarks justify it.
