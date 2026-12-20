# ADR 0002: Error handling without sentinels

**Status:** accepted · **Date:** 2026-12-20

## Decision

- `BigInt::parse` never throws; it returns a `ParseResult` holding either a
  value or a `ParseError`. This is the API for user input.
- The `BigInt(std::string_view)` constructor throws `std::invalid_argument`,
  for literals and trusted text.
- Operations that cannot succeed (division by zero, in a later phase) throw a
  typed exception.
- The library never prints, never calls `exit`, and never encodes errors as
  ordinary numbers.

`ParseResult` is used instead of `std::expected` because Clang with
libstdc++ 13 does not yet provide `std::expected`. Switching later is a
small, source-compatible change for callers that use `ok()` and `value`.
