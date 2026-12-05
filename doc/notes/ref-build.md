# The build system

## 0. tl;dr

stdcxx builds out of tree using GNU Make, a single compiler
configuration file ([gcc.config](../../etc/config/gcc.config)), and a
serial configuration pass that writes `include/config.h` from small
C++ and shell probes under `etc/config/src/`. Nothing else is
required: no autoconf, no CMake.

Four rules govern every build:

1. **`BUILDTYPE` selects the matrix point.** A number selects debug,
   optimization and threads; a letter selects static vs shared linkage
   and 32-bit vs 64-bit addressing.
2. **`config.h` is a function of the compiler and `makefile.in`
   only.** Command-line `CPPOPTS` and `CXXOPTS` reach post-config
   build stages, never `config`. Flags configuration must see belong
   in `CONFIG` (or `CXX=` on the `config` line).
3. **Characterize, never pin.** Every platform or dialect difference
   is detected by a probe in `etc/config/src/` and gated on its
   `_RWSTD_NO_*` macro in `config.h` and
   [_config.h](../../include/rw/_config.h).
4. **Phases are serial; parallelism lives inside each phase.** Never
   run bare `make -j` at the top level.

The original [README](../../README) describes the 2008 build system.
This reference describes the current tree.

## 1. Out-of-tree layout and `makefile.in`

Running `make BUILDDIR=<dir> BUILDTYPE=<type> config` in the source
root creates `<dir>`, symlinks the stage makefiles from `etc/config/`,
symlinks `run` to `<dir>/bin/exec`, and generates `<dir>/makefile.in`
([GNUmakefile](../../GNUmakefile)).

`makefile.in` records every resolved build parameter: `TOPDIR`,
`BUILDDIR`, `CONFIG`, `CXX`, `CCVER`, `BUILDTYPE`, `BUILDMODE`,
`LIBVER`, `CPPFLAGS`, `CXXFLAGS`, `PICFLAGS`, `VISFLAGS`, `WARNFLAGS`,
`LDFLAGS`, `LDLIBS`, `LDSOFLAGS`, `LIBM`, `RPATH`, and `RUNFLAGS`. A
build directory therefore describes itself without remembering the
command line that created it.

Clang uses the same configuration file with `CXX=clang`:

```sh
make BUILDDIR=<dir> BUILDTYPE=15D CONFIG=gcc.config CXX=clang config
```

See [adr-clang-configuration.md](adr-clang-configuration.md) and
[analysis-clang.md](analysis-clang.md) for why there is no separate
`clang.config`.

## 2. `BUILDTYPE` and flag mapping

[GNUmakefile](../../GNUmakefile) decodes `BUILDTYPE` into a
comma-separated `BUILDMODE` list (`BUILDTYPE` and `BUILDMODE` are
mutually exclusive).

### 2.1 Digits and letters

| prefix | `BUILDMODE` tokens | meaning |
|---|---|---|
| `8` | `optimized` | single-threaded, optimized |
| `11` | `debug` | single-threaded, debug |
| `12` | `pthreads,optimized` | POSIX threads, optimized |
| `15` | `debug,pthreads` | POSIX threads, debug |

| suffix | `BUILDMODE` tokens | meaning |
|---|---|---|
| `s` | `narrow` | static archive (`.a`), 32-bit |
| `S` | `wide` | static archive (`.a`), 64-bit |
| `d` | `shared,narrow` | shared library (`.so`), 32-bit |
| `D` | `shared,wide` | shared library (`.so`), 64-bit |

All 16 combinations (`{8,11,12,15}{s,S,d,D}`) are valid. Omitting both
`BUILDTYPE` and `BUILDMODE` leaves both unset and produces an
unoptimized, non-debug, single-threaded, native-width archive
(`libstd.a`).

### 2.2 How tokens map to compiler and linker flags

Base flags from [gcc.config](../../etc/config/gcc.config) apply to
every build: `CXXFLAGS = -pedantic -nostdinc++`, `CPPFLAGS =
-I$(TOPDIR)/include/ansi`, `WARNFLAGS = -W -Wall -Wcast-qual -Winline
-Wshadow -Wwrite-strings -Wno-long-long -Wcast-align`, `LDLIBS =
-lsupc++`, `LIBM = -lm`. Each `BUILDMODE` token adjusts them:

| token | flags added or cleared | effect |
|---|---|---|
| `debug` | `CXXFLAGS += -g`, `CPPFLAGS += -D_RWSTDDEBUG` | enables `_RWSTD_ASSERT` and checked debug iterators (`__rw_debug_iter`); mutually exclusive with `optimized` |
| `optimized` | `CXXFLAGS += -O2` | disables debug assertions and switches checked iterators (`basic_string::iterator`, etc.) to raw pointers via `_RWSTD_NO_DEBUG_ITER` |
| `shared` | `LIBSUFFIX = .so`; in `GNUmakefile.lib`: `CXXFLAGS += -fPIC -fvisibility=hidden -fvisibility-inlines-hidden`, `LDFLAGS += -shared`; `RPATH = -Wl,-R` | builds `libstd<BUILDTYPE>.so.<LIBVER>` with hidden default visibility and embeds runpaths in test/utility/example binaries |
| *(archive)* | `LIBSUFFIX = .a`; clears `PICFLAGS`, `VISFLAGS`, `LDSOFLAGS`, `RPATH` | builds `libstd<BUILDTYPE>.a` |
| `pthreads` | `CPPFLAGS += -pthread`, `LDFLAGS += -pthread` | compiler defines `_REENTRANT`; [_config.h](../../include/rw/_config.h) defines `_RWSTD_REENTRANT` and `_RWSTD_POSIX_THREADS` |
| `wide` / `narrow` | probes `sizeof(long) == 8` with `$(CXX)` | on a 64-bit host, `narrow` adds `-m32` to `CXXFLAGS`, `LDFLAGS` and `LDSOFLAGS` (`wide` is empty); on a 32-bit host, `wide` adds `-m64` (`narrow` is empty) |

The certification matrix pins eight configurations under
`doc/notes/baseline/`: `11s`, `11S`, `12D`, and `15D` for GCC and for
Clang (`-clang`), plus shared-library export lists for `15D` and
`15D-clang` (see [ref-test-baseline.md](ref-test-baseline.md)).

## 3. Why `config.h` ignores `CPPOPTS` and `CXXOPTS`

[GNUmakefile.cfg](../../etc/config/GNUmakefile.cfg) includes
`../makefile.in` and deliberately does **not** include
[makefile.common](../../etc/config/makefile.common). It never reads
`CPPOPTS` or `CXXOPTS`. It also strips `-I$(TOPDIR)/include/ansi` from
`CPPFLAGS` (and `libc_headers.sh` strips all `-I` flags) so probes
test the compiler and host C library directly rather than the
library's own wrapper headers.

Post-config stage makefiles (`GNUmakefile.lib`, `GNUmakefile.rwt`,
`GNUmakefile.bin`, `GNUmakefile.tst`, `GNUmakefile.exm`) include
`makefile.common`, which appends command-line `CPPOPTS`, `CXXOPTS`,
`LDOPTS`, `AROPTS` and `RUNOPTS` to the saved flags.

This separation is deliberate:

- `config.h` must remain reproducible from `makefile.in` and the
  compiler alone.
- Ephemeral instrumentation overlays — such as passing
  `CXXOPTS=-fsanitize=thread LDOPTS=-fsanitize=thread` to `lib`,
  `rwtest` and `tests` ([ref-tsan.md](ref-tsan.md)) — inherit the
  exact `config.h` of the base configuration without perturbing
  probes.
- Any flag that changes language dialect, ABI or library detection
  must live in `CONFIG` (or `CXX=`) so `makefile.in` records it and
  both configuration and build stages agree.

## 4. Writing and gating a characterization

The configuration stage runs in `<dir>/include` under
[GNUmakefile.cfg](../../etc/config/GNUmakefile.cfg), marked
`.NOTPARALLEL:`. It first runs `sane` (verifying compiler, linker,
word sizes and endianness), then processes every `*.sh` driver
(`libc_headers.sh`), and finally every `*.cpp` probe under
`etc/config/src/`. The current inventory and macro table are in
[ref-characterizations.md](ref-characterizations.md).

### 4.1 Probe kinds

1. **Compile-only probe** (no `main(` in the source, e.g.,
   [VISIBILITY_ATTRIBUTE.cpp](../../etc/config/src/VISIBILITY_ATTRIBUTE.cpp)):
   `GNUmakefile.cfg` builds `NAME.o`. If compilation succeeds, it
   writes `// #define _RWSTD_NO_NAME` to `config.h`; if compilation
   fails, it writes `#define _RWSTD_NO_NAME`.
2. **Link-and-run probe** (defines `main(`, e.g.,
   [SIZE_T.cpp](../../etc/config/src/SIZE_T.cpp),
   [LIMITS.cpp](../../etc/config/src/LIMITS.cpp)): compiles, links
   (deleting the intermediate `.o` so a link failure cannot look like
   a compile-only success), and executes `./NAME`. Exit status `0`
   comments out `_RWSTD_NO_NAME`; any build failure or non-zero exit
   defines it.
3. **Output-emitting probe**: any text a link-and-run probe writes to
   `stdout` is appended verbatim to `config.h` immediately after its
   status macro (used for type definitions, limits, struct layouts and
   floating-point constants).
4. **Negative probe (`NO_*.cpp`)** (e.g.,
   [NO_INT_TRAPS.cpp](../../etc/config/src/NO_INT_TRAPS.cpp)):
   inverts the pass/fail polarity and emits `_RWSTD_NO_XXX` without a
   second `NO_`. When `NO_INT_TRAPS` exits `0` (division by zero did
   not trap), `_RWSTD_NO_INT_TRAPS` is defined; when it traps and
   exits non-zero, the macro is commented out.
5. **Multi-TU probes and `LDOPTS`**: a probe that requires a helper
   object or `.lib.cpp` library declares a comment line matching
   `// LDOPTS = <args>` (for example,
   [EXTERN_TEMPLATE.cpp](../../etc/config/src/EXTERN_TEMPLATE.cpp)
   uses `// LDOPTS = extern_template_imp.o` and triggers compiling the
   helper via `#ifndef _RWSTD_NO_extern_template_imp`).
6. **Shell driver (`*.sh`)**: receives `config.h` and `config.log`
   paths with `vars.sh` exported from `makefile.in`.
   [libc_headers.sh](../../etc/config/src/libc_headers.sh) resolves
   host C header paths (`_RWSTD_ANSI_C_<HDR>_H`).

### 4.2 On-demand dependencies and the comment header

The first comment line of a probe (`// ...`) becomes its status line
in the configuration log. Before compiling any `%.o: %.cpp`,
`GNUmakefile.cfg` scans the probe for `#ifdef _RWSTD_*` and
`#ifndef _RWSTD_*` directives, strips `_RWSTD_NO_` / `_RWSTD_`, and
recursively runs any prerequisite probe whose result is not yet in
`config.h`. Alphabetical order is therefore not execution order, and
the walk must stay serial.

### 4.3 How results gate library code

Every library header includes `<rw/_defs.h>`, which includes
[include/rw/_config.h](../../include/rw/_config.h), which includes the
generated `<config.h>`. `_config.h` (and `_config-gcc.h`) then derives
or overrides higher-level settings — for instance turning `_REENTRANT`
into `_RWSTD_REENTRANT` and `_RWSTD_POSIX_THREADS`, or normalizing C
header paths — and `_defs.h` turns capability macros into library
constructs (such as `_RWSTD_NO_VISIBILITY_ATTRIBUTE` gating
`_RWSTD_EXPORT`). Library code tests `#ifdef _RWSTD_NO_*` or
`#ifndef _RWSTD_NO_*` rather than compiler version macros.

## 5. The serial phases

Build each phase to completion before starting the next, passing `-j`
only inside phases after `config`:

```sh
make BUILDDIR=<dir> BUILDTYPE=15D config
make -C <dir> -j16 lib
make -C <dir> -j16 rwtest
make -C <dir> -j16 util
make -C <dir> -j16 tests
make -C <dir> -j16 examples
make -C <dir>/tests run
```

| phase | directory | produces |
|---|---|---|
| `config` | `<dir>/include` | `config.h`, `config.log` (serial, `.NOTPARALLEL:`) |
| `lib` | `<dir>/lib` | `libstd<BUILDTYPE>.a` or `.so.<LIBVER>` + `.so` symlink |
| `rwtest` | `<dir>/rwtest` | `librwtest<BUILDTYPE>.a` (always static) |
| `util` | `<dir>/bin` | `exec`, `localedef`, `locale`, `gencat` (and `make locales` for compiled databases) |
| `tests` | `<dir>/tests` | test executables (failures in one test do not abort the target) |
| `examples` | `<dir>/examples` | manual/tutorial executables and `rwstdmessages.cat` |
| `run` | `<dir>/tests` or `<dir>/examples` | runs targets via `./run` (`bin/exec`) with sanitized locale env and rlimits |

### Why top-level `make -j` fails

In [GNUmakefile](../../GNUmakefile), `all: config lib examples util
rwtest tests ...` declares no ordering dependencies between phases.
With top-level `-j`, later phases start before `config.h` exists, and
fallback rules in `GNUmakefile.{tst,exm,bin}` simultaneously spawn
competing recursive `make` processes into `lib` and `rwtest`,
colliding on object files, `.depend/*.d`, and library links.

## 6. Practical traps

- **`lib` header dependencies and `ti_*.o`.** `makedep` in
  [makefile.rules](../../etc/config/makefile.rules) generates each
  `.depend/*.d` file once (`if [ ! -f $@ ]`) and never refreshes it
  when `#include` graphs change unless you run `make dependclean`.
  Moreover, `makefile.rules` includes all `.d` files only when
  `MAKECMDGOALS` is empty; invoking an explicit goal in `lib/` skips
  object dependencies. After editing headers, remove `<dir>/lib/ti_*.o`
  (or the affected `.o` files) before running `make -C <dir> lib`.
- **`make run` does not rebuild.** The `run` / `runall` rule depends
  only on `$(BINDIR)/exec`, not on test binaries or libraries. Rebuild
  before running (`make -C <dir> tests && make -C <dir>/tests run`).
- **Stale build directories.** `<dir>/makefile.in` is regenerated only
  when `gcc.config` is newer, and `config.h` is not automatically
  re-probed after compiler or glibc upgrades. Reconfigure a fresh
  build directory before trusting results.
- **Passing `RUNFLAGS=` on the command line.** Command-line
  `RUNFLAGS=...` overrides the `RUNFLAGS += --compat ... --ulimit=...`
  appended by [GNUmakefile.tst](../../etc/config/GNUmakefile.tst),
  breaking harness parsing and address-space limits. Pass `RUNOPTS=...`
  instead.
