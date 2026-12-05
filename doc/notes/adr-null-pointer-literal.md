# ADR: Use the literal `0` for null pointers and typed literals for zero characters

**Status:** Decided (2026-09-13; confirmed 2026-09-30 and 2026-12-02)
**Commits:** `2a873e16`, `39effe17`, `61399d72`, `7d57e054`

## Context

The revival targets C++98 as its implementation language while
compiling under modern compilers whose default dialects are C++17 or
C++20. Legacy C++98 code occasionally used `false` as a null pointer
constant (removed in C++11, breaking `tests/src/braceexp.cpp` in
`39effe17`), while modern C++ uses `nullptr` and C code uses `NULL`.

## Decision

1. **Null pointers are written as the integer literal `0`** — never
   `nullptr`, `NULL`, or `false`.
2. **Zero characters are written as typed literals**: `'\0'` for
   `char`, `L'\0'` for `wchar_t`, and `charT()` in templates.

## Consequences

- `nullptr` does not appear in code, preserving C++98 source
  compatibility across the tree.
- Avoiding `NULL` prevents header coupling (no `<cstddef>` inclusion
  just to spell a null pointer), avoids macro expansion differences
  across C libraries (`0`, `0L`, `__null`), and matches the 2005–2012
  tree style. Inside `include/`, `src/`, `util/` and `etc/config/src/`,
  `NULL` appears only where the standard C wrapper headers define it
  (`#define NULL 0`).
- Typed zero characters keep character zeroes distinct from null
  pointers and integer zeroes in overloaded and templated code.
