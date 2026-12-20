# Roadmap

The full plan, with reasoning, lives in the project's planning document. In
short, each phase ends with something usable:

| Phase | Scope | Done when |
|---|---|---|
| **0. Foundation** ✅ | CMake, `BigInt` with `+ - *`, comparison, parsing/printing, tests, sanitizers, CI | CI green on 3 OSes, audit cases pass, 0 sanitizer findings |
| **1. Complete integers** | `/ %`, `pow`, `gcd`/`lcm`, `isqrt`, bit ops, base 2–36 I/O, Karatsuba/Toom, fast decimal conversion, benchmarks, REPL, v0.1.0 release | Million-digit multiply well under a second |
| **2. Beyond integers** | `Rational`, `BigFloat` (precision + rounding modes), `Complex<T>`, elementary functions with error bounds | Matches MPFR to the requested precision |
| **3. Expressions and steps** | Parser → AST → evaluator; step engine that explains each operation | `explain("123456789 × 987")` gives correct, readable steps |
| **4. Reach users** | WebAssembly build, web app, browser extension, desktop widget; kid/adult modes | Public demo |
| **5. Symbolic math** | Polynomials, equations, derivatives, integrals, geometry | Solves a curated problem set with steps |
| **6. Learning + AI** | Skill graph, weak-spot detection, spaced repetition, hint ladder; AI for wording only | Practice adapts to a learner over a week |
