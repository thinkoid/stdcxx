# ADR: Remove the 4.1.x compatibility mutex from the x86-64 Linux string body

**Status:** Decided (initially kept 2026-09-30; removed 2026-10-15)
**Commits:** `27fab4c1` (2006), `db8084e5` (2007), `5629ca96`, `61399d72`, `3b6391db`, `58d5f40b`, `55a50043`

## Context

In 2006, STDCXX-162 (`27fab4c1`) enabled lock-free atomic reference
counting for `basic_string` on x86-64 Linux, removing the embedded
`pthread_mutex_t` from `__rw::__string_ref` (`_RWSTD_NO_STRING_MUTEX`)
and shrinking the string body header on 64-bit Linux from 64 bytes to
24 bytes. In 2007 (`db8084e5`), the 4.2.0 release disabled that change
on x86-64 Linux (`#if _RWSTD_VER_MAJOR < 5`) via
`_RWSTD_NO_STRING_ATOMIC_OPS` in `include/rw/_config.h` to stay binary
compatible with 4.1.x builds unless the user defined
`_RWSTD_USE_STRING_ATOMIC_OPS`.

Every 4.2.x reentrant 64-bit Linux build (`15D`, `12D`) therefore kept
a 40-byte mutex inside every string allocation, routed string reference
counts through `_atomic-mutex.h`, and failed `21.string.stdcxx-162`
with `ABRT`. During the revival, `5629ca96` initially held the clause
until the next ABI-breaking release. Later the same day, `61399d72`
decided that the revival keeps neither source nor binary compatibility
with 4.2.x and that the next version is 5.0.

## Decision

Remove the Linux/x86-64 `_RWSTD_NO_STRING_ATOMIC_OPS` override and its
`_RWSTD_USE_STRING_ATOMIC_OPS` opt-in (`58d5f40b`). In
`include/rw/_strref.h`, `#ifndef _RWSTD_NO_ATOMIC_OPS` defines
`_RWSTD_NO_STRING_MUTEX` unconditionally across all supported
platforms.

## Consequences

- Reentrant x86-64 Linux builds use a 24-byte `__string_ref` body and
  lock-free `__atomic` reference counting, matching 32-bit x86 and
  aarch64.
- `tests/regress/21.string.stdcxx-162` passes (`NOUT`) in `15D` and
  `12D` (`58d5f40b`, `55a50043`).
- Binary compatibility with 4.2.x is broken for any code passing or
  destroying `std::basic_string` across the boundary (see
  [ref-abi.md](ref-abi.md)).
- Removing the per-string mutex does not make concurrent mutation of
  the *same* `basic_string` object safe; that remains a caller
  obligation (see [ref-threading.md](ref-threading.md) chapter 4.1).
- Together with `3b046e29` and `09eafeac` (removing unused `numpunct`
  cache fields and legacy `src/x86{,_64}/atomic.s`), this cleared the
  remaining 4.2.x ABI holdovers.
