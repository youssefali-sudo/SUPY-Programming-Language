# SUPY Student Report

A tiny student-marks report written in SUPY. It demonstrates variables, strings,
integer addition, output, conditionals, and the `len(string)` builtin.

## Run it

From the repository root after building SUPY:

```bash
cmake -S . -B build
cmake --build build --config Release
./build/supyc check examples/student-report/main.supy
./build/supyc build examples/student-report/main.supy
./build/supyc run examples/student-report/main.spb
```

On Windows, run the executable from `build/Release/supyc.exe`.

## Expected output

```text
=== SUPY STUDENT REPORT ===
Student:
SUPY Student
Mathematics:
85
Physics:
78
Chemistry:
92
Total:
255
Result: PASS
Name length:
12
```

## Current limitations

This example intentionally uses only features already implemented in Bootstrap 0.3.
It does not claim to support keyboard input, arrays, division, floating-point
averages, database storage, or function parameters. Those can be added in later
language milestones.
