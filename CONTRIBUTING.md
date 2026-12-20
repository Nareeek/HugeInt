# Contributing to HugeInt

## Workflow

1. Create a branch from `main` (`feature/...`, `fix/...`).
2. Make the change with tests. Every bug fix gets a regression test.
3. Run locally:
   ```bash
   cmake --preset debug && cmake --build --preset debug && ctest --preset debug
   cmake --preset asan  && cmake --build --preset asan  && ctest --preset asan
   git ls-files '*.cpp' '*.hpp' ':!:legacy/**' | xargs clang-format -i
   ```
4. Open a pull request. CI must be green before merging.

## Code style

- C++20, formatted by `.clang-format`, checked by `.clang-tidy`.
- Names: `CamelCase` types, `snake_case` functions and variables, `trailing_`
  underscore for private members, `lower_case` namespaces.
- The library never prints, never calls `exit`, and never uses magic values
  to signal errors.
- Public API changes need a line in `CHANGELOG.md`.

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org/):
`feat: add BigInt division`, `fix: borrow across limbs`, `test: ...`, `docs: ...`.

## Test data

`tests/data/golden_vectors.txt` is generated; regenerate it with
`python3 tools/generate_golden_vectors.py > tests/data/golden_vectors.txt`.
