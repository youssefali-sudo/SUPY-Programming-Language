# SUPY Inventory Check

A small inventory-status report written in SUPY. It demonstrates only features implemented by the current bootstrap compiler:

- integer variables and addition
- output with `say`
- integer comparisons
- `if / else`
- mutable variables and bounded `while` loops

## Run

From the repository root after building `supyc`:

```bash
./build/supyc check examples/inventory-check/main.supy
./build/supyc build examples/inventory-check/main.supy
./build/supyc run examples/inventory-check/main.spb
```

On Windows, use the generated `supyc.exe` under the build configuration directory.

This is a fixed demonstration dataset: user input, collections, file storage, and database access are not part of the current language subset.
