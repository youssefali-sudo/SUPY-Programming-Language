# SUPY 2,000-File Architecture Plan

> Status: architecture plan. This document does **not** claim that 2,000 source files already exist.
> The current executable implementation remains the Bootstrap 0.1 described in [LANGUAGE-0.1.md](LANGUAGE-0.1.md).

## Objective

Grow SUPY toward a maintainable codebase of up to 2,000 purposeful files. A file is added only when it owns a stable responsibility, has a clear interface, and can be tested or validated. We will not create empty placeholders, split code into meaningless fragments, or treat file count as a quality metric.

## Repository growth rules

1. Every implementation file must belong to one subsystem and have one primary responsibility.
2. Public interfaces live separately from implementation where that separation improves dependency control.
3. Compiler phases communicate through documented intermediate representations (IR), not hidden global state.
4. Dependencies point inward: front-end components do not depend on back-end code; shared foundations do not depend on application layers.
5. Every parser, bytecode, runtime, database, and package boundary validates untrusted input.
6. Features require positive tests, negative tests, resource-limit tests where relevant, and documentation.
7. No claim of sandboxing, memory safety, SQL safety, or production readiness without the corresponding implementation and independent validation.
8. Prefer cohesive modules over tiny files. The 2,000 figure is a long-term capacity target, not a release requirement.

## Planned subsystem allocation

The figures below are planning ceilings for the mature repository, not a promise that every subsystem must consume its full allocation.

| # | Subsystem | Planned files | Primary responsibility |
|---:|---|---:|---|
| 01 | Core utilities and platform layer | 90 | Results, errors, paths, platform abstraction, logging, limits |
| 02 | Source management and diagnostics | 80 | Source files, spans, line maps, diagnostics, source maps |
| 03 | Lexer and token model | 90 | Unicode policy, tokens, scanning, literals, comments |
| 04 | Parser and syntax tree | 130 | Grammar, parser, AST nodes, recovery, syntax validation |
| 05 | Semantic analysis | 120 | Name resolution, scopes, declarations, semantic checks |
| 06 | Type system | 130 | Primitive, compound, generic, inference, traits and conversions |
| 07 | Intermediate representations | 100 | Typed AST, HIR, MIR, lowering and verification |
| 08 | Optimizer | 110 | Constant folding, data flow, dead code, optimization passes |
| 09 | Bytecode and file format | 100 | Stable format, encoding, decoding, verification, compatibility |
| 10 | Virtual machine | 130 | Interpreter, execution model, stack, calls, runtime checks |
| 11 | Memory and resource management | 100 | Allocation, ownership model, lifetimes, quotas and cleanup |
| 12 | Native code generation | 130 | Target abstraction, code generation, linking and debug info |
| 13 | Standard library | 170 | Collections, strings, math, time, files and other core APIs |
| 14 | SQL and database system | 100 | SQL grammar, typed queries, parameter binding, drivers, migrations |
| 15 | Concurrency and async runtime | 70 | Tasks, scheduling, synchronization and cancellation |
| 16 | Package manager and build system | 90 | Manifests, dependency resolution, lockfiles, reproducible builds |
| 17 | Developer tools | 90 | CLI, formatter, language server, debugger and test runner |
| 18 | Web and networking libraries | 70 | HTTP primitives, server APIs, clients and serialization |
| 19 | Security and verification | 60 | Fuzz harnesses, threat models, audit tooling and policy checks |
| 20 | Documentation and compatibility tooling | 30 | Language reference, examples, migration and compatibility tests |
| | **Total planning ceiling** | **2,000** | |

## Architecture boundaries

### Compiler pipeline

`Source → Tokens → AST → Semantic Model → Typed IR → Optimized IR → Bytecode / Native Code`

Each arrow is an explicit conversion with validation and tests. The bytecode verifier must remain independent of the compiler so malformed files cannot rely on compiler assumptions.

### Runtime boundary

The runtime owns execution limits, stack limits, allocation policy, error propagation and host capability access. Filesystem, process, network and database access must be explicit capabilities rather than ambient permissions.

### SQL boundary

SQL is a first-class data feature, but SQL text must never be assembled by concatenating untrusted values. The API will use prepared statements and bound parameters. Database drivers will be isolated behind a stable interface; SQLite is the first planned backend, PostgreSQL later.

### Native backend boundary

Native compilation is a separate backend over a verified IR. It must not be described as complete until generated programs pass correctness tests on each supported target and have reproducible build checks.

## Delivery sequence

### Track A — Stabilize the bootstrap
- Preserve the current `.supy` to `.spb` workflow.
- Expand lexer/parser negative tests and bytecode corruption tests.
- Add deterministic diagnostics and explicit resource limits.
- Keep CI green on Linux, Windows and macOS.

### Track B — Modular compiler core
- Split the monolithic bootstrap into cohesive headers and implementation units.
- Introduce source locations, diagnostics, AST and a verified bytecode model.
- Add functions, lexical scopes, blocks and control flow with tests.
- Freeze interfaces only after behavior is covered.

### Track C — Types and runtime
- Define type checking and inference rules.
- Specify integer overflow behavior and string encoding.
- Design ownership and resource lifetime rules before adding complex runtime features.
- Add execution fuel and memory quotas before exposing host capabilities.

### Track D — Native and data
- Add a native backend behind the IR interface.
- Implement parameterized SQL APIs and database driver tests.
- Add compatibility tests for bytecode and database schema migrations.

### Track E — Ecosystem
- Standard library, package manager, formatter, language server, debugger and web libraries.
- Publish versioned specifications and reproducible release artifacts.
- Build the official SUPY website with SUPY only after the language can reliably support it.

## Definition of done for every module

A module is considered implemented only when it has:
- a precise responsibility and documented public contract;
- production code, not a placeholder;
- unit or integration tests appropriate to its boundary;
- invalid-input and failure-path coverage;
- resource limits for attacker-controlled or unbounded input;
- no undocumented dependency cycles;
- CI evidence for supported platforms.

## Current truth

The current repository has a small C++20 compiler/VM bootstrap. Functions, control flow, static types, native compilation, SQL, package management and sandboxing are not implemented in Bootstrap 0.1. This plan is the architecture for growing the project without misrepresenting its current capabilities.
