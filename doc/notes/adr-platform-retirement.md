# ADR: Retire historical platforms and narrow the matrix to GCC and Clang on Linux

**Status:** Decided (2026-09-15; completed 2026-12-03)
**Commits:** `dd1128a5`..`3232faa6`, `545e80a3`, `2ad45a84`..`e342c0f4`, `8c020748`, `a976e3b9`, `7bb3b1e5`, `3b046e29`, `7e10c8a2`, `b773246b`

## Context

The 2005–2012 codebase carried configuration files, assembly sources,
mutex backends and `#ifdef` branches for nine Unix vendor compilers
(HP aCC, IBM VisualAge/XL, SunPro, Compaq/DEC `cxx`, SGI MIPSpro,
Siemens CDS++, Comeau, Intel `icc`/`ecc`, EDG `eccp`), Windows/MSVC
(including MASM and project generators), Darwin, the BSDs, Solaris,
AIX, Tru64, HP-UX, OS/2, and non-x86 architectures (PA-RISC, SPARC,
Alpha, IA-64, MIPS, PowerPC). [plan-platform-state.md](plan-platform-state.md)
inventoried 37 dedicated files (3,817 lines) and 140 mixed-file
references that could neither be built nor tested on current hardware,
obstructing repairs such as the locale threading work.

## Decision

1. **Support GCC and Clang on Linux (`x86-64`, `i686`/`x86`, and
   `aarch64`) only.** Retire all vendor Unix compilers, Windows/MSVC,
   Darwin, the BSDs, and historical Unix/architecture assembly and
   mutex backends (`dd1128a5`..`3232faa6`, `2ad45a84`..`e342c0f4`).
   POSIX threads (`include/rw/_mutex-pthread.h`) is the sole thread
   backend.
2. **Keep toolchain characterizations.** Every probe under
   `etc/config/src/` remains: it tests properties of the compiler and
   C library in front of it rather than a hardcoded platform table.
   Lock-free atomics are selected by width characterizations over the
   `__atomic` built-ins (`a976e3b9`, `7bb3b1e5`), giving `aarch64`
   native atomics without architecture `#ifdef` lists.
3. **Drop compiler version tests.** GCC 2, 3 and 4 version checks were
   removed (`7e10c8a2`..`9bad91a6`); the oldest supported compiler is
   whatever the certification builds.
4. **Do not carry unmaintained front-end ports.** EDG `eccp` was
   briefly restored (`93d8b4e9`, 2026-10-17) as a conformance check
   and permanently removed (`b773246b`, 2026-12-03) because archive
   prelinking and `#550-D` workarounds added dead machinery outside
   the supported matrix.

## Consequences

- `etc/config/gcc.config` is the sole compiler configuration file.
- Platform retirement was verified inert on `11S`, `11s` and `15D`
  (`config.h` and preprocessed translation units unchanged up to line
  numbers).
- Comment-marked workarounds for retired compilers are trimmed
  opportunistically when visiting adjacent code; macro-gated
  characterizations stay untouched.
- Supporting another OS or compiler later means re-introducing its
  configuration file and characterizing its differences, not restoring
  hardcoded identity ladders.
