# SUPY C++ Standard-Library Foundation

This milestone adds twenty small, dependency-light C++20 modules under `include/supy/stdlib/`. Include the complete set with:

```cpp
#include "supy/stdlib.hpp"
```

| Module | Initial API | Important boundary |
|---|---|---|
| strings | trim, split, join, replace_all | Operates on bytes; Unicode normalization is not provided. |
| math | checked_add, clamp, gcd | Integer overflow is checked for addition. |
| statistics | mean, median | Empty input returns an empty optional. |
| collections | contains, unique_stable | Stable uniqueness favors simplicity over large-input speed. |
| option | Option, value_or_throw | Alias over C++ `std::optional`. |
| result | Result<T>, ok, err | Error payload is a string; exceptions signal invalid accessor use. |
| bytes | to_hex, from_hex | Invalid hex leaves the output unchanged. |
| encoding | valid_utf8 | Validates UTF-8 scalar encoding, not normalization. |
| format | to_string, concat | Uses C++ stream formatting. |
| validation | identifier, ascii_digits | ASCII-only predicates. |
| hash | fnv1a64 | Non-cryptographic; never use for passwords or security tokens. |
| numeric | parse_i64 | Strict full-string signed 64-bit parsing. |
| path | normalize | Lexical normalization only; does not access the filesystem or resolve symlinks. |
| csv | parse_row | Parses one CSV row; not a complete streaming CSV reader. |
| json | escape | Escapes JSON string contents; does not parse or serialize JSON documents. |
| buffer | ByteBuffer | Checked little-endian 32-bit reads/writes. |
| regex | full_match, replace | Uses the C++ standard library regex dialect. |
| time | unix_millis | Reads the system wall clock; not monotonic timing. |
| uuid | v4 | Caller supplies the RNG; security depends on that generator. |
| sql | placeholders, valid_identifier | Produces placeholders only; values must be bound by a real database driver. |

## Integration status

A first source-level import/native-binding milestone now exposes these functions:

```supy
use strings
use math
use numeric
use encoding
use validation

say(strings.trim("  SUPY  "))
say(math.gcd(48, 18))
say(numeric.parse_i64("2048"))
say(encoding.valid_utf8("SUPY"))
say(validation.identifier("valid_name"))
```

The currently bound functions are `strings.trim`, `strings.replace_all`, `math.gcd`, `numeric.parse_i64`, `encoding.valid_utf8`, `validation.identifier`, `validation.ascii_digits`, `time.unix_millis`, and `hash.fnv1a64`. Imports are explicit and top-level. The other C++ library APIs remain C++-only until their own safe runtime bindings and tests are implemented. SQL still provides placeholders/identifier validation only; it does not connect to a database.

## Tests

`tests/stdlib.cpp` exercises every module through the public umbrella header. CMake registers it as `supy_stdlib_tests`. The project must pass the normal CI matrix before these modules are considered release-ready.
