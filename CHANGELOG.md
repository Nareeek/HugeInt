# Changelog

All notable changes are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- `hugeint::BigInt`: arbitrary-precision signed integer with `+ - *`,
  comparison, parsing with limits, `std::format` and stream support.
- `hugeint-cli` command-line calculator.
- CMake build with presets, install rules and a `find_package` config.
- Test suite: unit, property-based, differential (Python reference),
  regression, CLI end-to-end; libFuzzer target.
- GitHub Actions: Linux/macOS/Windows matrix, sanitizers, coverage,
  clang-format/clang-tidy, fuzzing, install smoke test; tagged releases.

### Changed
- The original implementation moved to `legacy/` and is no longer built. It
  produced wrong results for most inputs; see `docs/legacy-audit.md`.
