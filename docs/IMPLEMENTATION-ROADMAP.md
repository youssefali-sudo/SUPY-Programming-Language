# SUPY implementation roadmap

This roadmap separates implemented behavior from engineering work that remains. A checked item means code exists in the repository; it does not imply production readiness.

## Compiler pipeline

1. **Source management** — source buffers, spans, locations and diagnostics. Implemented bootstrap foundation.
2. **Lexing** — identifiers, integer and string literals, punctuation, comments and newline tokens. Implemented subset.
3. **Parsing** — AST construction for declarations, expressions, branches, loops, functions and returns. Implemented subset; parameter lists and richer precedence remain.
4. **Semantic analysis** — name resolution, declaration checks, branch scopes, basic type inference and function validation. Implemented baseline; function signatures and flow-sensitive analysis need refinement.
5. **Lowering** — AST to stack bytecode. Implemented baseline.
6. **Bytecode validation** — format/version/operand/jump validation before execution. Implemented baseline; control-flow verification and stack-shape verification remain.
7. **Runtime** — bounded instruction execution, values, calls and checked arithmetic. Implemented experimental VM; per-call local frames and resource accounting remain.

## Delivery tracks

### Track A — language usability
- [x] Integer, string and boolean literals.
- [x] Variables, assignment and basic lexical blocks.
- [x] Arithmetic addition, string concatenation and comparisons.
- [x] if/else and while.
- [x] Zero-argument functions and return values.
- [ ] Function parameters and arity diagnostics.
- [ ] Explicit function return types and complete type checking.
- [ ] Operator precedence, unary operators and richer boolean logic.
- [x] C++ standard-library foundation (30 header-only modules); native `.supy` imports remain future work.

### Track B — runtime integrity
- [x] Bytecode size, string size and instruction-count bounds.
- [x] Checked signed integer addition.
- [x] VM instruction-step limit.
- [ ] Bounded call depth independent of instruction count.
- [ ] Stack-depth and heap/string allocation budgets.
- [ ] Bytecode control-flow and stack-effect verifier.
- [ ] Fuzzing harnesses for lexer, parser and bytecode decoder.
- [ ] Sanitizer builds and cross-platform regression corpus.

### Track C — developer experience
- [x] CLI check/build/run commands.
- [x] CMake and CTest integration.
- [x] Executable examples.
- [ ] Stable diagnostic codes and golden diagnostic tests.
- [ ] Formatter and language server.
- [ ] Debug symbols, source maps and debugger.
- [ ] Package manifest and reproducible dependency resolution.

### Track D — data and systems
- [x] C++ prepared-query value model, validated identifiers, typed bindings, equality filters and capped LIMIT builder.
- [ ] SQL grammar and typed query AST for `.supy` source.
- [ ] SQLite prepared-statement driver and bound parameters only.
- [ ] PostgreSQL driver behind a separate interface.
- [ ] Filesystem and network APIs with explicit capability boundaries.
- [ ] Native backend evaluation and reproducible benchmarks.

### Track E — frontend interoperability
- [x] C++ HTML text escaping and safe text-element helper.
- [x] C++ CSS declaration validation for basic static values.
- [x] JavaScript string-literal encoding and constant-string emission.
- [ ] SUPY source-level HTML/CSS/JavaScript modules and compiler integration.
- [ ] DOM bindings, browser runtime, source maps and frontend build tooling.

## Design constraints

- Keep the lexer, parser, semantic analyzer, bytecode format and VM as independently testable modules.
- New bytecode opcodes require format compatibility notes and malformed-input tests.
- Never interpolate user data into SQL text; use prepared statements and bindings.
- Do not describe the experimental VM as a security sandbox.
- Add tests and documentation in the same change as every user-visible language feature.
- Prefer a smaller verified implementation over large placeholder directories or generated filler.
