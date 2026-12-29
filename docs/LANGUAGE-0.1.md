# SUPY Bootstrap Specification 0.1

This is the small executable subset implemented by the first compiler milestone.

## Syntax
```supy
let name = "SUPY"
let answer = 42
say("Hello from " + name)
say(answer)
```

Statements are newline-terminated. `#` begins a comment. `let name = expression` stores a variable. `say(expression)` and `print(expression)` output one value and a newline.

Expressions support quoted strings, signed 64-bit decimal integers, variable references, and left-associative `+` concatenation. String escapes: `\\`, `\"`, `\n`, `\r`, `\t`.

## Binary format
A .spb file contains ASCII SUPY, little-endian u16 version 1, u16 flags (must be zero), u32 instruction count, then opcode-tagged operands. String operands use u32 byte length plus UTF-8 bytes; integer operands use 64-bit little-endian two's complement.

The VM rejects unknown opcodes, unsupported versions/flags, invalid counts, oversized input, malformed lengths, truncation, trailing data, and missing HALT.

## Not implemented yet
Functions, blocks, control flow, static types, SQL, native compilation, imports, concurrency, and sandboxing are not part of this bootstrap.
