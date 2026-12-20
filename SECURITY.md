# Security policy

## Reporting a vulnerability

Please report security issues privately through GitHub's
[security advisories](https://github.com/Nareeek/HugeInt/security/advisories/new)
rather than in a public issue.

## Scope and guarantees

- HugeInt is designed to handle untrusted input safely: parsing never crashes
  on malformed text, and `ParseOptions::max_digits` bounds memory use.
- HugeInt is **not** a cryptographic library. Its operations are not
  constant-time and must not be used to handle secret keys.
