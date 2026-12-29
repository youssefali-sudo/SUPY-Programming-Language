# SUPY testing strategy

## Test layers

### Unit tests
Test source spans, diagnostic formatting, token classification, lexer edge cases, AST shape, semantic errors, bytecode encoding/decoding and VM operations independently.

### Compiler integration tests
For each accepted source fixture:
1. Run `supyc check`.
2. Compile to `.spb`.
3. Execute the bytecode.
4. Compare stdout and exit status against an exact expected result.

For rejected source fixtures, assert a non-zero exit status and a stable diagnostic code. Avoid matching unstable absolute paths or line-ending details unless the test is specifically about source locations.

### Bytecode robustness tests
Exercise truncated headers, unsupported versions and flags, unknown opcodes, oversized strings, invalid booleans, invalid jump destinations, missing or early HALT, duplicate function markers, undefined calls and trailing bytes. Decoder tests should never rely on undefined behavior or unbounded allocation.

### Runtime safety tests
Cover integer overflow, stack underflow, invalid value types, undefined variables, undefined functions, runaway loops, excessive call depth, oversized concatenation and malformed control flow. A future verifier should reject invalid stack shapes before the VM starts.

## Cross-platform CI

Run the same CMake configure/build/CTest sequence on Linux, Windows and macOS. Use a clean build directory and test both Debug and Release where practical. Add compiler sanitizers on supported Linux jobs without making sanitizer availability a prerequisite for the basic portability matrix.

## Release gate

A release candidate must have:
- A documented language and bytecode specification.
- Passing unit and integration tests on all supported CI platforms.
- No known high-severity memory-safety or input-validation defects.
- A clear security statement and a process for reporting vulnerabilities.
- Reproducible build instructions and versioned artifacts.

Passing tests are evidence of tested behavior, not proof that the implementation is bug-free.
