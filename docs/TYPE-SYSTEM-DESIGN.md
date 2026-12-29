# SUPY Type System Design

 > Status: partial implementation. The modular frontend infers `str`-like and signed `i64` values for literals and variables, checks `+` operand compatibility, and reports mixed-type addition. This is not yet the complete type system described below.

## Implemented subset (SUPY 0.1 modular frontend)\n\n- String literals infer `String`; signed 64-bit integer literals infer `Integer`.\n- `let` declarations inherit the initializer type.\n- Name references resolve to the declared variable type.\n- `String + String` emits string concatenation; `Integer + Integer` emits checked signed 64-bit addition.\n- Mixed-type `+` is rejected with diagnostic `E3003`.\n- Runtime integer overflow is rejected by the VM.\n\nThe implementation currently has no user-written type annotations, functions, scopes, generics, records, collections, floating-point values, or conversion operators.\n\n## Goals

- Catch invalid programs before execution.
- Keep common declarations concise while making public APIs explicit.
- Make conversions visible and predictable.
- Give the VM and native backend the same type semantics.
- Avoid undefined or platform-dependent behavior.

## Initial type families

| Family | Proposed types | Notes |
|---|---|---|
| Unit | `unit` | No meaningful value |
| Boolean | `bool` | Only `true` and `false` |
| Integers | `i8 i16 i32 i64 u8 u16 u32 u64` | Explicit width and signedness |
| Floating point | `f32 f64` | IEEE-754 behavior documented |
| Text | `str` | UTF-8; indexing semantics specified separately |
| Bytes | `bytes` | Opaque byte sequence |
| Collections | `List<T> Map<K,V> Set<T>` | Generic containers |
| Optional | `Option<T>` | Explicit absence |
| Result | `Result<T,E>` | Explicit recoverable failure |
| Functions | `fn(A, B) -> R` | Function signatures |
| Records | `struct Name` | Named fields |
| Enumerations | `enum Name` | Closed variant sets |

## Inference policy

Local variables may infer a type from their initializer when the type is unambiguous. Public function parameters, exported declarations and externally visible data layouts should support explicit annotations. Inference must never silently change a value's type based on later use.

## Conversion policy

- No implicit narrowing conversions.
- Signed/unsigned conversions require a checked operation or explicit cast.
- Integer overflow behavior is defined by the language specification, not compiler flags.
- String-to-number conversion is an explicit fallible operation.
- Numeric promotion rules must be symmetric and documented.

## Semantic analysis stages

1. Build lexical scopes.
2. Resolve names and imports.
3. Collect declarations and function signatures.
4. Infer local types.
5. Check operators, calls, returns and assignments.
6. Validate generic constraints.
7. Produce a typed IR or structured diagnostics.

## Required diagnostics

Every type error should include a source span, expected type, actual type, and a concise explanation. Diagnostics must not expose internal memory addresses or unstable implementation details.

## Security and correctness requirements

- Bound recursion and work in type inference.
- Detect cyclic type aliases and recursive definitions.
- Reject invalid or duplicate declarations deterministically.
- Avoid compiler crashes on malformed syntax or deeply nested input.
- Test every conversion boundary and integer edge case.

## Release gate

This design is not implemented. It becomes an implementation contract only after grammar, type rules, examples, positive tests and negative tests are reviewed together.
