<!-- SUPY project README -->
<div align="center">
  <img src="assets/supy-logo.svg" alt="SUPY Programming Language" width="100%">
  <p><strong>A compact, expressive programming language engineered in C++.</strong></p>
  <p>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/stargazers"><img src="https://img.shields.io/github/stars/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&logo=github&color=2563eb" alt="Stars"></a>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/network/members"><img src="https://img.shields.io/github/forks/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&logo=git&color=0f766e" alt="Forks"></a>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/actions/workflows/ci.yml"><img src="https://github.com/youssefali-sudo/SUPY-Programming-Language/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
    <a href="LICENSE"><img src="https://img.shields.io/github/license/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&color=7c3aed" alt="Apache 2.0"></a>
    <img src="https://img.shields.io/badge/status-bootstrap%200.1-orange?style=for-the-badge" alt="Bootstrap 0.1">
    <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge&logo=cplusplus" alt="C++20">
  </p>
  <p><em>Simple syntax. Native ambitions. Open source.</em></p>
</div>

---

## What is SUPY?

**SUPY** is an experimental general-purpose programming language implemented in C++20. Its long-term goal is to combine approachable syntax with efficient native software development, a documented binary format, and integrated data tooling.

The project is being developed in public. The current bootstrap is deliberately small; future architecture diagrams and examples are plans, not claims of completed functionality.

## Implemented now — Bootstrap 0.1

The repository currently contains the first executable compiler/VM slice:

- C++20 command-line compiler named `supyc`.
- Lexer and parser for a small statement-based syntax.
- Variables, signed 64-bit integer literals, strings, concatenation, and output.
- SUPY bytecode files using the `.spb` extension.
- A bytecode reader that validates the signature, version, flags, opcode set, operand lengths, instruction count, file limits, trailing data, and HALT instruction.
- A small stack-based virtual machine.
- CMake build and smoke/foundation tests.
- A modular frontend foundation: source spans, diagnostics, span-based tokens, Lexer, AST, Parser, and semantic checks for undeclared/duplicate variables.
- An experimental `supyc check file.supy` command for frontend diagnostics; `build`/`run` still use the bootstrap compiler path.
- GitHub Actions CI configured for Linux, Windows, and macOS.

### Try the current subset

```supy
let name = "SUPY"
let answer = 42
say("Hello from " + name)
say(answer)
```

Build and run:

```bash
cmake -S . -B build
cmake --build build --config Release
./build/supyc check tests/hello.supy
./build/supyc build tests/hello.supy
./build/supyc run tests/hello.spb
```

On Windows, the executable is typically under `build/Release/supyc.exe`.

## Language design direction

The following is a **future syntax proposal**, not supported by the bootstrap compiler yet:

```supy
fn main():
    let numbers = [10, 20, 30]
    for number in numbers:
        say(number)
```

Future data-layer direction:

```supy
table Students:
    id: int primary
    name: text
    age: int
```

The planned SQL integration will use parameterized queries and established database engines. SQL execution is **not implemented** in the current bootstrap.

## Planned architecture

<img src="assets/supy-architecture.svg" alt="SUPY planned compiler architecture" width="100%">

| Component | Direction |
|---|---|
| Compiler front end | C++20 |
| Bytecode and VM | SUPY-defined format and C++ runtime |
| Native backend | LLVM integration under evaluation |
| Type system and optimizer | Designed as independent compiler stages |
| SQL/data layer | SQLite first, PostgreSQL later |
| Standard library | Strings, collections, math, files, networking |

## Engineering specifications

- [2,000-file architecture plan](docs/ARCHITECTURE-2000.md) — subsystem boundaries, file-growth rules and delivery tracks.
- [Type-system design](docs/TYPE-SYSTEM-DESIGN.md) — proposed types, inference and conversion rules.
- [SQL integration design](docs/SQL-DESIGN.md) — parameterized queries, driver boundaries and database security requirements.
- [Bootstrap 0.1 specification](docs/LANGUAGE-0.1.md) — the exact syntax and binary format currently implemented.

## Two-phase roadmap

### Phase 1 — Language core
- [x] First C++20 lexer/parser bootstrap
- [x] First SUPY bytecode writer and reader
- [x] First stack VM
- [x] CMake smoke test and cross-platform CI workflow
- [ ] Full grammar, functions, blocks, and control flow
- [ ] Complete parser-to-bytecode pipeline (the new modular frontend is currently exposed through `check`)
- [ ] Static type system and type inference
- [ ] Memory model and ownership/safety design
- [ ] Native backend and reproducible benchmarks
- [ ] Fuzzing and independent security review

### Phase 2 — Ecosystem
- [ ] Standard library and package manager
- [ ] SQL integration and database connectors
- [ ] HTTP/server and web framework
- [ ] Editor tooling, formatter, language server, debugger
- [ ] Build the official SUPY website using SUPY as capabilities mature
- [ ] Stable release process and binary distribution

## Security status

SUPY is experimental and **not suitable for untrusted programs or production workloads**. The bootstrap VM has no filesystem, process, network, native FFI, package-installation, or SQL capabilities. It is not a sandbox. Input bounds and bytecode validation reduce some risks but do not prove the absence of vulnerabilities.

See [SECURITY.md](SECURITY.md) for reporting and scope. Security testing, fuzzing, resource limits, and external review are required before stable release.

## Contributing

Issues and focused pull requests are welcome. Please include tests and documentation for behavior changes. For security vulnerabilities, follow the private reporting guidance in [SECURITY.md](SECURITY.md).

## License

Apache License 2.0 — see [LICENSE](LICENSE).

---

<div align="center">
  <strong>SUPY — Make powerful programming feel simple.</strong><br>
  <sub>Designed in the open. Built step by step.</sub>
</div>
