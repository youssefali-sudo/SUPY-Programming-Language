# SUPY Bootstrap Specification 0.3

This document describes the implemented bootstrap language subset. The binary container is version 2 and records function arities and call argument counts.

## Syntax

Statements end at a newline or semicolon. `#` begins a comment.

```supy
let name = "SUPY"
let score = 42
say("Hello from " + name)
say(len(name))
say(answer())

fn answer() {
    return 42
}

if score > 40 {
    say(true)
} else {
    say(false)
}
```

Supported statements:
- `let name = expression`
- `say(expression)` and `print(expression)`
- `if condition { ... }` with optional `else { ... }`; nested blocks are supported.
- `while condition { ... }`; the body repeats while the boolean condition is true.
- `name = expression` updates a previously declared variable without changing its type.
- `fn name(param1, param2) { ... }` declares a top-level function with positional parameters.
- `return expression` returns one value from a function; calls use `name(arg1, arg2)` inside expressions.

Supported values and expressions:
- UTF-8 strings with escapes `\\`, `\"`, `\n`, `\r`, and `\t`.
- Signed 64-bit decimal integers.
- Boolean literals `true` and `false`.
- Variable references and `len(string)` (UTF-8 byte length).
- `+` for two integers or two strings; `-`, `*`, `/`, and `%` for signed 64-bit integer arithmetic.
- Parenthesized expressions and conventional arithmetic precedence (`*`, `/`, `%` before `+` and `-`). Unary `-` negates an integer.
- Integer overflow, division by zero, and the `INT64_MIN / -1` edge case are rejected at runtime.
- `==` for values of the same type.
- `<` and `>` for integer operands only.

Variables declared inside an if/else branch are scoped to that branch. The condition of an if or while statement must have boolean type. The VM enforces an instruction-step limit per program execution to bound runaway loops. The current grammar intentionally has no `<=`, `>=`, `!=`, `and`, or `or` operators.

## Binary format

A .spb file contains ASCII SUPY, little-endian u16 version 2, u16 flags (must be zero), u32 instruction count, then opcode-tagged operands. String operands use u32 byte length plus UTF-8 bytes; integer operands use 64-bit little-endian two's complement. Boolean operands use one byte (0 or 1); jump operands use a u32 absolute instruction index. Function markers and calls carry length-prefixed function names and u32 arities; calls transfer control to the matching function body, bind positional arguments in an isolated call frame, and return restores the caller instruction pointer while preserving the returned value. The dynamic-add opcode preserves integer or string values when a function's return type cannot be inferred statically.

The VM validates the signature, version, flags, opcode set, operand lengths, instruction count, file limits, trailing data, HALT placement, boolean encodings, and every jump target before execution.

## Not implemented yet

Closures, static type declarations, SQL execution, native compilation, concurrency, filesystem/process/network APIs, and sandboxing are not part of this bootstrap. A limited explicit import system exposes selected standard-library functions.
