# ADR: Build Clang through `gcc.config` rather than a separate config file

**Status:** Decided (2026-09-15)
**Commits:** `dd1128a5`, `b9623286`, `dea48474`, `bc52ad1a`, `9d2ad895`, `61e3bd09`, `b7e9e921`

## Context

Adding Clang to the supported matrix raised a choice between creating a
dedicated `etc/config/clang.config` (with compiler-identity branches in
headers) and driving Clang through the existing `etc/config/gcc.config`.
Clang defines `__GNUC__=4`, `__GNUC_MINOR__=2`, `__GNUG__=4` and
accepts the flag surface `gcc.config` emits (`-pedantic`, `-nostdinc++`,
`-fPIC`, `-fvisibility=hidden`, `-fvisibility-inlines-hidden`,
`-pthread`, `-m32`/`-m64`, `-Wl,-R`, `-dumpversion`, `-M`).

## Decision

1. **Select Clang via `CONFIG=gcc.config CXX=clang` at `config` time**
   rather than adding `clang.config`.
2. **Do not branch on `__clang__`.** Differences between Clang and GCC
   are resolved by existing probes under `etc/config/src/` and by
   fixing non-conforming code Clang catches.

## Consequences

- Zero `__clang__` conditionals exist in `include/`, `src/`, `etc/`,
  `util/`, or `tests/`.
- When Clang was first configured (`997c0944`, [analysis-clang.md](analysis-clang.md)),
  its `config.h` matched GCC except for header paths, float literal
  spellings, and two legitimate behavioral characterizations:
  `_RWSTD_NO_EXTERN_TEMPLATE_BEFORE_DEFINITION` (Clang instantiates
  only already-defined members at an explicit instantiation directive)
  and `_RWSTD_NO_OFFSETOF` (Clang rejects qualified member designators
  in `offsetof`).
- The only code changes required were fixing narrowing casts in two
  layout probes (`b9623286`), deferring `ti_insert_*.cpp` explicit
  instantiations until `basic_ostream` is complete (`dea48474`), and
  correcting five test sources (`bc52ad1a`).
- Removing legacy GCC 2/3/4 version checks (`7e10c8a2`) also allowed
  Clang (which reports `__GNUC__=4, __GNUC_MINOR__=2`) to use
  `__builtin_memchr` without any Clang-specific code.
- **Known dependency:** `etc/config/gcc.config` links `-lsupc++` (GCC's
  C++ language support runtime). Building on a Clang host without GCC's
  `libsupc++` would require characterizing the runtime library choice
  (`libc++abi` vs `libsupc++`).
