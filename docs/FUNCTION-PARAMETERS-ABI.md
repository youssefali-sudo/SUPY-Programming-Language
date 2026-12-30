# Function Parameters and Call Frames

**Status:** implemented in the function-parameters v2 milestone; CI validation is in progress.  
**Target:** SUPY 0.2.  
**Compatibility:** bytecode format version 2; version 1 remains readable only if a future compatibility layer is explicitly implemented. The v2 decoder rejects v1 binaries with the clear `unsupported bytecode version` diagnostic.

## 1. Source language

Functions accept positional parameters. A parameter is a declared local name and every call must provide exactly the declared number of arguments.

```supy
fn add(left, right) {
    return left + right
}

say(add(19, 23))
```

Nested calls are valid:

```supy
fn double(value) {
    return value + value
}

fn combine(base, extra) {
    return double(base) + extra
}

say(combine(10, 7))
```

Arguments are evaluated from left to right. Calls are expressions and return exactly one value. Zero-argument functions remain valid. Default arguments, named arguments, variadic arguments, closures, and first-class function values are not part of this milestone.

## 2. Syntax and AST requirements

The lexer adds a comma token. The parser must:
- Parse comma-separated identifiers in function declarations.
- Parse comma-separated expressions in calls, including nested calls.
- Reject missing arguments, trailing commas, duplicate separators, and missing closing parentheses with source diagnostics.
- Preserve argument and parameter source spans.
- Keep the existing precedence rules; argument parsing ends at a comma or the matching right parenthesis.

AST nodes store ordered vectors:
- Function statement: `parameters: vector<Parameter>`, each with name and span.
- Call expression: `arguments: vector<unique_ptr<Expression>>`.

A plain vector of names is insufficient for good duplicate-name diagnostics; parameter spans are required.

## 3. Semantic analysis

The analyzer first collects all top-level function declarations, then validates every body and call. This preserves forward calls and mutual recursion.

Required diagnostics:
- Duplicate function declaration.
- Duplicate parameter name in one declaration.
- Undefined function.
- Wrong argument count, with expected and actual counts.
- Parameter use outside its function.
- Duplicate local declarations under the existing lexical-scope rules.
- Return outside a function and missing return on a control-flow path.

Each function receives a fresh root lexical scope containing its parameters. Parameters have an initially unknown type until type inference can establish one. The current language has no explicit parameter type annotation, so the first release uses dynamic argument values with runtime type checks at operators. Do not infer a parameter type from only one call site: that would make behavior dependent on whole-program call order.

Calls infer their result type from the declared function return analysis, not from argument types. Recursive and mutually recursive return inference must reach a fixed point or remain Unknown; it must not depend on unordered-map iteration order.

## 4. Bytecode v2 ABI

The bytecode version is incremented because two existing instruction operands gain meaning.

| Instruction | v1 | v2 |
|---|---|---|
| FUNCTION | function name | function name + arity |
| CALL | function name | function name + argument count |

The arity/count is an unsigned 32-bit integer on disk. The in-memory instruction may continue to use the existing signed 64-bit `number` field, but encode must reject negative or out-of-range values.

The compiler emits arguments left to right, followed by CALL(name, argc). A function entry is laid out as FUNCTION(name, arity), followed immediately by one STORE instruction per parameter in reverse parameter order. Since arguments were pushed left to right, reverse stores bind the last parameter first and the first parameter last, leaving no argument values on the operand stack.

The bytecode verifier must ensure:
- Every function marker has a unique non-empty name and a valid arity.
- Every call refers to a declared function.
- Every call's argument count equals the target arity.
- Function entry binding instructions are present and structurally valid.
- Jump targets remain within the instruction array.
- HALT appears only as the final instruction.
- The instruction and file limits are respected.

The verifier must reject malformed binaries before execution. It must not trust a compiler-produced file merely because it has a valid SUPY signature.

## 5. VM call frames

A single global variable map is not sufficient: recursive calls would overwrite one another's locals. Each invocation therefore owns a frame:

- Function identity.
- Return instruction pointer.
- Frame-local variable map.
- Operand-stack base index.

The VM maintains a frame stack with a conservative maximum depth (initial target: 256). On CALL it validates the target and arity, verifies that enough operands exist, records the caller's stack base, and creates a new frame. On RETURN it requires a result value, removes the callee frame and its temporary stack values, then pushes the result into the caller.

The main program has its own root frame. A function's LOAD and STORE operations resolve only within the active frame. Global variables and closures are not introduced by this change.

All stack operations must be checked. A failed call must not leave partially consumed arguments or a partially created frame. Integer overflow, string size, instruction budget, and bytecode validation limits remain enforced.

## 6. Required tests

### Parser
- One parameter and multiple parameters.
- Zero parameters.
- Nested call expressions as arguments.
- Missing argument and trailing comma.
- Duplicate parameter names.
- Missing closing parenthesis.

### Semantic analyzer
- Correct call arity.
- Too few and too many arguments.
- Undefined function.
- Parameter is visible in its function body.
- Parameter is not visible in main or another function.
- Forward call and mutual recursion.
- Duplicate parameter diagnostic includes the second declaration span.

### VM and bytecode
- Integer and string arguments.
- Nested calls.
- Repeated calls with independent locals.
- Recursive calls without local-variable corruption.
- Return value propagation.
- Wrong arity rejected by decoder/verifier and VM.
- Truncated arity field and oversized arity rejected.
- Call-depth limit.
- Operand stack underflow and frame-boundary violations.

### End-to-end
Compile and run a program with `add(19, 23)`; expected output is `42`. Run a second program with nested calls and repeated invocations. All examples must run through the same CLI path used by users.

## 7. Implementation order

1. Extend tokens and AST.
2. Implement parser and parser regression tests.
3. Implement semantic declaration and arity validation.
4. Define and test bytecode v2 encoding/decoding.
5. Implement compiler argument evaluation and parameter binding.
6. Implement frame-local VM execution and depth limits.
7. Add end-to-end examples and CTest coverage.
8. Update the language reference, architecture notes, and migration notes.

Do not ship a partial feature that parses parameters but silently drops their values, or a VM that stores locals in a global map. A milestone is complete only when parser, semantic analyzer, bytecode, VM, and end-to-end tests agree on the same calling convention.

## Implementation notes

The implementation now covers positional parameter parsing, nested call arguments, duplicate-parameter and argument-count diagnostics, v2 arity fields, reverse-order parameter binding, frame-local variables, return propagation, and a 256-frame call-depth ceiling. The end-to-end example exercises nested calls, repeated calls with independent locals, and recursion. The CI matrix is the release gate for this implementation.
