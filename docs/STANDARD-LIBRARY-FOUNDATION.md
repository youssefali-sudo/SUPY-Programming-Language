# SUPY C++ Standard-Library Foundation

This milestone adds thirty-five small, dependency-light C++20 modules under `include/supy/stdlib/`. Include the complete set with:

```cpp
#include "supy/stdlib.hpp"
```

| Module | Initial API | Important boundary |
|---|---|---|
| strings | trim, split, join, replace_all | Operates on bytes; Unicode normalization is not provided. |
| math | checked_add, checked_sub, checked_mul, checked_div, checked_mod, checked_abs, checked_pow, clamp, gcd | Integer overflow and zero division are checked; `INT64_MIN % -1` returns zero without invoking undefined behavior. |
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
| sql | Query, PreparedQuery, typed Value, placeholders | Builds validated SELECT identifiers and parameterized equality filters; no database driver or execution is included. |
| html | escape, element | Escapes text content and emits basic non-raw-text elements; not an arbitrary-markup sanitizer. |
| css | valid_property, safe_value, declaration | Deliberately narrow CSS declaration helper; not a full CSS parser or sanitizer. |
| javascript | string_literal, const_string | Encodes JS string literals and validates basic constant binding names; does not parse JavaScript. |
| url | encode_component, decode_component | Percent-encodes/decodes components; does not validate URL schemes or hosts. |
| color | from_hex, Rgba | Parses #RRGGBB and #RRGGBBAA values. |
| units | temperature, distance, angle conversions | Checked for non-finite input; returns optional values. |
| algorithms | sorted_copy, sorted_unique, count_if | Generic range helpers that return copies where applicable. |
| matrix | Matrix, multiply, determinant | Fixed-size matrix basics; bounds-checked indexing. |
| ini | parse, get | Small INI subset; duplicate keys and malformed lines are rejected. |
| cli | parse, Arguments | Parses positional values and --key value / --key=value options. |
| base64 | encode, decode | Strict RFC 4648 standard alphabet; rejects malformed padding and leaves output unchanged on failure. |
| crc32 | checksum | CRC-32/ISO-HDLC for corruption detection, not cryptographic integrity. |
| endian | to_big_u16/u32, from_big_u16/u32 | Explicit big-endian integer conversion. |
| duration | seconds, minutes, to_seconds | Checked millisecond duration conversions. |
| RingBuffer | push, pop, front, clear | Fixed-capacity FIFO; push fails rather than overwriting unread entries. |

## Integration status

These modules are currently C++ APIs for future compiler/runtime bindings. They are **not yet exposed as `.supy` imports**, and SQL does not connect to a database. The language import system, native module registry, and database drivers are separate milestones.

## Tests

`tests/stdlib.cpp` exercises every module through the public umbrella header. CMake registers it as `supy_stdlib_tests`. The project must pass the normal CI matrix before these modules are considered release-ready.
