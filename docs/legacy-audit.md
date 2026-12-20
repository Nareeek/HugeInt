# Audit of the original implementation (2023)

The original code (now in `legacy/`) was audited on 2026-12-20.

## Method

398 random additions and multiplications (1 to 80 digits, mixed signs) were
checked against Python's exact integers. The cases are kept in
`tests/data/legacy_audit_cases.txt`.

| Operation | Wrong results |
|---|---|
| Addition | 105 of 202 (52%) |
| Multiplication | 150 of 196 (77%) |

Multiplying two 3,000-digit numbers took about 20 seconds; the new core takes
about 5 milliseconds.

## Bugs found

| Input | Old result | Correct | Cause |
|---|---|---|---|
| `123456789012 + (-1)` | `12345678911` | `123456789011` | No borrow between 3-digit groups |
| `999999999999 + 1` | `100000000` | `1000000000000` | Carry kept only 2 of 3 digits (`substr(2, 3)`) |
| `2147483647 + 1` | `002147483648` | `2147483648` | Leading zero groups not stripped |
| `12345678901234567890 + (-12345678901234567891)` | `1` | `-1` | Sign of a negative difference lost |
| `12345678901234567890 × 98765432109876543210` | `9876545281…833900` | `1219326311…263526900` | Inherited addition bugs |
| `100000 × (-100000)` | `-1410065408` | `-10000000000` | Signed `int` overflow (undefined behaviour) |
| `-111 × 1` | crash | `-111` | -111 was a hidden status flag |
| `-333 + 5` | `-333` | `-328` | -333 was the failure flag; missing `return` |
| `+5 + 3` | `-333` | `8` | `+` sign rejected, flag leaked as a value |
| `"-" + 1` | `1` | error | A lone `-` was accepted as zero |

Each of these has a test in `tests/regression/legacy_bugs_test.cpp`.
