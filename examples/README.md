# SUPY examples

These examples use only syntax implemented by the current bootstrap compiler. They are executable teaching material, not pseudocode.

| Example | Concepts |
|---|---|
| [inventory-check](inventory-check/main.supy) | Variables, arithmetic, conditions, loops |
| [grade-summary](grade-summary/main.supy) | Functions, return values, comparisons, strings |
| [text-report](text-report/main.supy) | String concatenation and `len()` |
| [countdown](countdown/main.supy) | Mutable state and while loops |
| [stdlib-imports](stdlib-imports/main.supy) | Explicit imports and native standard-library calls |
| [calculator](calculator/main.supy) | Functions, arithmetic precedence, parentheses, division, remainder |

## Run an example

From the repository root:

```sh
cmake -S . -B build
cmake --build build --config Release
./build/supyc check examples/grade-summary/main.supy
./build/supyc build examples/grade-summary/main.supy
./build/supyc run examples/grade-summary/main.spb
```

On Windows, run the executable from the generated build configuration directory (commonly `build/Release/supyc.exe`).

The compiler writes the `.spb` file next to the source file. Run examples from a writable checkout or copy them into a build directory first.
