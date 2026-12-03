# stdcxx

Revival of the Apache C++ Standard Library targeting complete ISO/IEC
14882:2003 conformance on GCC, Clang, and the EDG front end on Linux. Twenty
years of curated changes; everything in the tree has a purpose.

## Core principles

- **Nothing here is easy pickings**: presume unusual code is deliberate design
  until git history says otherwise. Check `git log -S<symbol>`, `git log --
  <file>`, and the original `README` before changing anything. (`ChangeLog` is
  empty; git commits carry the entries back to 2005.)
- **Characterize, never pin**: detect compiler or libc features with a probe in
  `etc/config/src/` and gate on its `_RWSTD_NO_*` macro in `config.h`. Never
  bend the compiler with `-std`, `-D`, or `__has_include` in the tree.
- **`config.h` is a function of the compiler and `makefile.in` only**: the
  configuration step ignores command-line `CPPOPTS`/`CXXOPTS` by design; flags
  configuration must see belong in `CONFIG`.
- **Target language is C++98**: null pointers are the literal `0` (not `NULL`
  or `nullptr`). Zero characters are typed literals (`'\0'`, `L'\0'`; `charT()`
  in templates).

## Building and verification

- **Out-of-tree, serial phases, `-j` within each phase** (never bare `make -j`
  at the top level):
  ```sh
  make BUILDDIR=<dir> BUILDTYPE=15D config
  make -C <dir> -j16 lib
  make -C <dir> -j16 rwtest
  make -C <dir> -j16 tests
  make -C <dir> tests && make -C <dir>/tests run
  ```
  Clang builds pass `CONFIG=gcc.config CXX=clang` to `config`.
- **In-session verification**: verify with the one configuration most likely to
  fail (usually `15D` under GCC), diffing tables against `doc/notes/baseline/`.
  Pure mechanical changes need only a sanity build. Multi-config certification
  and long sanitizer runs are overnight jobs, not interactive checks.
- **Traps**: `lib` builds do not track header dependencies — remove `ti_*.o`
  before `make lib`. `make run` does not rebuild. Reconfigure stale build dirs
  before trusting them. Print compiler warning counts on every test build.

## Tree hygiene, layout, and queue

- **Directive layout (`include/rw/_defs.h` is law)**: `#` in column 0, two
  spaces per enclosing conditional between `#` and directive name; include
  guards add no level. Enclosures hug their content; one blank line between
  sibling units; no indentation directly inside `namespace` or linkage blocks.
  Measure the tree's convention before applying a layout rule across files.
- **When visited (not as sweeps)**:
  - Trim comment-marked workarounds for retired compilers (HP aCC, VisualAge,
    Sun C++, MSVC, Compaq C++) when touching adjacent code; leave macro-gated
    characterizations alone.
  - When a bug touches a fat function, land the fix and its tests first, then
    propose a separate behavior-preserving split if clean seams exist.
- **Comments on departures/additions**: keep the standard paragraph citation
  (`// 27.5.2.1, p1; ...`); never replace it with a doc name or `TODO` heading.
- **Queue (`TODO`)**: org-mode (`-*- mode: org -*-`), chapters ordered by area,
  priority top-first. Entries carry fact, Fix, Check; `WAITING` marks external
  blockers. Wrap identifiers in `=...=` (`~...~` if containing `=`). Update
  `TODO` in the same commit that addresses an entry.
- **Public tree cleanliness**: no personal names, hostnames, private notes, or
  "who asked/decided" prose in commits, comments, `TODO`, or `doc/notes/`.
- **Commits**: `master`, fast-forward only. Area prefixes: `config:`, `lib:`,
  `tests:`, `util:`, `examples:`, `doc:`, `build:`.
