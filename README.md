<!-- SUPY project README -->
<div align="center">
  <img src="assets/supy-logo.svg" alt="SUPY Programming Language" width="100%">

  <p><strong>A small, expressive language designed for approachable programming and native performance.</strong></p>

  <p>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/stargazers"><img src="https://img.shields.io/github/stars/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&logo=github&color=2563eb" alt="GitHub stars"></a>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/network/members"><img src="https://img.shields.io/github/forks/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&logo=git&color=0f766e" alt="GitHub forks"></a>
    <a href="https://github.com/youssefali-sudo/SUPY-Programming-Language/issues"><img src="https://img.shields.io/github/issues/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&color=d97706" alt="GitHub issues"></a>
    <a href="LICENSE"><img src="https://img.shields.io/github/license/youssefali-sudo/SUPY-Programming-Language?style=for-the-badge&color=7c3aed" alt="License"></a>
    <img src="https://img.shields.io/badge/status-early%20development-orange?style=for-the-badge" alt="Early development">
    <img src="https://img.shields.io/badge/core-C%2B%2B20-00599C?style=for-the-badge&logo=cplusplus" alt="C++20">
  </p>

  <p><em>Simple syntax. Native performance. Open source.</em></p>
</div>

---

## What is SUPY?

**SUPY** is an experimental general-purpose programming language project. Its goal is to make programming approachable without giving up the ability to build efficient native software.

The project is being designed around:
- **Readable syntax** inspired by the ergonomics of Python.
- **Native compilation** with performance as a first-class goal.
- **A dedicated binary format and virtual machine** for portable bytecode execution.
- **A practical data layer** with SQL integration.
- **A C++ implementation** of the compiler and runtime.

> SUPY is in its initial setup stage. The architecture and examples below describe the intended design; they are not claims that every feature is implemented or production-ready yet.

## A first look at the syntax

The following is a **proposed syntax sample** for the language:

```supy
fn main():
    let name = "SUPY"
    let numbers = [10, 20, 30]

    for number in numbers:
        say(number)

    say("Welcome to " + name)
```

A proposed data declaration:

```supy
table Students:
    id: int primary
    name: text
    age: int
```

And an explicit SQL escape hatch:

```supy
let active_students = sql """
    SELECT name, age
    FROM Students
    WHERE age >= ?
""" with (15,)
```

These examples are design sketches while the language specification is being developed.

## Planned architecture

<img src="assets/supy-architecture.svg" alt="SUPY planned compiler architecture" width="100%">

### Core components

| Component | Planned responsibility | Implementation direction |
|---|---|---|
| SUPYC | Lexer, parser, AST, type checking | C++20 |
| Optimizer | Intermediate representation and optimization passes | C++20 |
| SUPY Bytecode | Versioned, documented binary instruction format | Project-defined |
| SUPY VM | Execute SUPY bytecode | C++20 |
| Native backend | Produce platform-native machine code | LLVM integration under evaluation |
| SUPY Data | SQL syntax and database connectivity | SQLite first, PostgreSQL later |
| Standard library | Strings, collections, math, files, networking | Native SUPY modules |

## Roadmap

- [ ] Publish the language design and syntax specification.
- [ ] Implement the C++20 lexer and parser.
- [ ] Build the AST and diagnostics system.
- [ ] Implement variables, expressions, functions, conditions, and loops.
- [ ] Define the SUPY bytecode specification.
- [ ] Implement the first SUPY Virtual Machine.
- [ ] Add a native compilation backend.
- [ ] Add SQL integration and a first SQLite connector.
- [ ] Build the package manager and developer tooling.
- [ ] Publish reproducible benchmarks and release binaries.

## Build status

There is no released compiler or runtime yet. Build instructions will be added after the first working C++ implementation and automated tests are committed.

## Contributing

SUPY is intended to be an open-source, community-driven project. Early contributions will focus on language design, compiler architecture, documentation, tests, and examples.

1. Open an issue to discuss a substantial change.
2. Keep proposals small and focused.
3. Include tests and documentation with implementation changes.
4. Be respectful and constructive in discussions.

## License

SUPY is distributed under the **Apache License 2.0**. See [LICENSE](LICENSE).

## Project links

- [Source code](https://github.com/youssefali-sudo/SUPY-Programming-Language)
- [Issues and ideas](https://github.com/youssefali-sudo/SUPY-Programming-Language/issues)
- [Discussions](https://github.com/youssefali-sudo/SUPY-Programming-Language/discussions)

---

<div align="center">
  <strong>SUPY — Make powerful programming feel simple.</strong>
  <br>
  <sub>Designed in the open. Built step by step.</sub>
</div>
