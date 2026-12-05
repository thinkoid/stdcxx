# ADR: Target ISO/IEC 14882:2003 and keep the implementation in C++98

**Status:** Decided (2026-09-30)
**Commits:** `61399d72`, `3ef7f10d`, `a139fb29`, `f402f64c`, `c40c5d16`, `56e87c8e`, `e2c42227`

## Context

The revival forked from the 4.2.x tip (`bcdd75c7`, 2012-11-04), a
complete C++03 standard library written in C++98. Early in the revival,
`plan-retirement-guide.md` (`b830f069`) surveyed what raising the
implementation floor to C++17 could simplify. Keeping the tree open to
future standards left fundamental design questions unsettled: whether
copy-on-write `basic_string` had to be replaced, whether incomplete
`tr1/` headers should be finished or removed, and whether legacy
pre-standard extensions gated by `_RWSTD_STRICT_ANSI` should stay.

## Decision

1. **The specification target is ISO/IEC 14882:2003, complete.** The
   revival does not implement C++11 or later library revisions;
   libstdc++, libc++ and Microsoft's library already serve those
   standards.
2. **The implementation language remains C++98.** The tree compiles
   under current compilers at their default dialects (without `-std`
   pinning), characterizing dialect and library differences under
   `etc/config/src/` rather than adopting C++11+ features in library
   sources.
3. **The public interface is the standard's alone.** Pre-standard
   extensions once switched off by `_RWSTD_STRICT_ANSI` /
   `_RWSTD_NO_EXTENSIONS` and the incomplete `include/tr1/` headers are
   removed (`3ef7f10d`, `a139fb29`, `f402f64c`, `56e87c8e`). Retained
   additions, LWG defect resolutions and departures are enumerated in
   [manual.md](../manual.md) and [ref-conformance.md](ref-conformance.md).
4. **Targeted C++11/LWG adoptions are explicit exceptions.** Notably,
   the POSIX-style `time_get::get` / `do_get` format members remain
   (`c40c5d16`), as WG21 N2070/N2211 standardized stdcxx's own
   interface verbatim into C++11 22.4.5.1.

## Consequences

- Copy-on-write `basic_string` and the C++98 codebase remain intact
  rather than being rewritten into a smaller shadow of libstdc++.
- The library serves three standing roles: a steady toolchain probe
  (10M+ assertions against a fixed standard), a vendor-independent
  reference implementation, and a conformance oracle against other
  libraries.
- The 4.2.x binary interface is not preserved; breaking changes do not
  wait on a compatibility branch (see [ref-abi.md](ref-abi.md)).
