# SUPY Bootstrap Specification 0.4

This document describes the implemented bootstrap language subset. The binary container is version 2. Version 2 adds explicit function arity to FUNCTION and CALL operands; version 1 bytecode is rejected by this reader.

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
- `fn name() { ... }` declares a top-level zero-argument function.
- `return expression` returns one value from a function; calls use `name()` inside expressions.

Supported values and expressions:
- UTF-8 strings with escapes `\\`, `\"`, `\n`, `\r`, and `\t`.
- Signed 64-bit decimal integers.
- Boolean literals `true` and `false`.
- Variable references and `len(string)` (UTF-8 byte length).
- Unary `-` for integer expressions; overflow on negating the minimum signed 64-bit value is rejected.
- `not` for boolean expressions.
- `+` for two integers or two strings; `-`, `*`, `/`, and `%` for integer arithmetic. Parenthesized expressions are supported. Multiplication, division, and modulo bind more tightly than addition and subtraction. Integer overflow and division by zero are rejected.
- `==` and `!=` for values of the same type.
- `<`, `<=`, `>`, and `>=` for integer operands only.

Variables declared inside an if/else branch are scoped to that branch. The condition of an if or while statement must have boolean type. The VM enforces an instruction-step limit per program execution to bound runaway loops. Logical `and` / `or` operators are not implemented yet.

## Binary format

A .spb file contains ASCII SUPY, little-endian u16 version 2, u16 flags (must be zero), u32 instruction count, then opcode-tagged operands. String operands use u32 byte length plus UTF-8 bytes; integer operands use 64-bit little-endian two's complement. Boolean operands use one byte (0 or 1); jump operands use a u32 absolute instruction index. FUNCTION and CALL carry a length-prefixed name followed by a u32 arity. The verifier checks that each function has its declared number of parameter-binding STORE instructions and that every call matches the declared arity. Calls preserve arguments on the operand stack, bind parameters in reverse order, and create an isolated frame with a local variable map and return address. RETURN restores the caller's stack base and pushes exactly one result. The dynamic-add opcode preserves integer or string values when a function's return type cannot be inferred statically.

The VM validates the signature, version, flags, opcode set, operand lengths, instruction count, file limits, trailing data, HALT placement, boolean encodings, and every jump target before execution.

## Not implemented yet

Closures, static type declarations, SQL, native compilation, imports, concurrency, filesystem/process/network APIs, and sandboxing are not part of this bootstrap.
