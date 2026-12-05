# Running the test suite under ThreadSanitizer

## 0. tl;dr

To spot-check the library under ThreadSanitizer, keep **two** `15D`
build directories: a plain build that supplies the utilities (`exec`,
`localedef`, `locale`), and an instrumented build whose `lib`,
`rwtest`, and `tests` stages pass `CXXOPTS=-fsanitize=thread
LDOPTS=-fsanitize=thread` after a plain `config`. Pass
`BINDIR=<plain>/bin` when running locale tests, and never set
`LD_LIBRARY_PATH` to the instrumented library directory (doing so
would force plain `localedef` to load the instrumented library).

Always check assertion counts alongside exit status: a locale test
whose `localedef` call fails can skip its multithreaded work and
still exit `0`.

## 1. The build recipe

Run from the source root (adapted from
[analysis-locale-mt-race.md](analysis-locale-mt-race.md) chapter 1).
`config` ignores `CXXOPTS`/`CPPOPTS`, so both directories produce the
same `config.h`:

```sh
srcdir=$PWD
plain=$HOME/build/stdcxx-build/15D-plain
tsan=$HOME/build/stdcxx-build/15D-tsan

# 1. Plain utilities
make BUILDDIR="$plain" BUILDTYPE=15D config
make -C "$plain" -j16 lib
make -C "$plain" -j16 util

# 2. Instrumented library, driver, and tests
make BUILDDIR="$tsan" BUILDTYPE=15D config
make -C "$tsan" -j16 lib    CXXOPTS=-fsanitize=thread LDOPTS=-fsanitize=thread
make -C "$tsan" -j16 rwtest CXXOPTS=-fsanitize=thread LDOPTS=-fsanitize=thread
make -C "$tsan" -j16 tests  CXXOPTS=-fsanitize=thread LDOPTS=-fsanitize=thread
```

For targeted checks of specific multithreaded tests, build just those
targets inside `"$tsan/tests"` and run them directly with `BINDIR`
and `TOPDIR`:

```sh
cd "$tsan/tests"
BINDIR="$plain/bin" TOPDIR="$srcdir" \
    TSAN_OPTIONS="log_path=tsan halt_on_error=0" ./22.locale.numpunct.mt
BINDIR="$plain/bin" TOPDIR="$srcdir" \
    TSAN_OPTIONS="log_path=tsan halt_on_error=0" ./22.locale.use_facet.mt
BINDIR="$plain/bin" TOPDIR="$srcdir" \
    TSAN_OPTIONS="log_path=tsan halt_on_error=0" ./22.locale.codecvt.mt
```

Key constraints:

- **Leave `util` out of the sanitizer build.** An instrumented
  `localedef` is slow enough to trip timeouts (such as the 60-second
  limit in `22.locale.codecvt`) and risks causing locale tests to skip
  their test body silently.
- **Do not export `LD_LIBRARY_PATH="$tsan/lib"`.** Test executables
  locate the instrumented `libstd15D.so` through their own `RPATH`;
  overriding `LD_LIBRARY_PATH` contaminates the plain utilities
  invoked from `BINDIR`.
- **Verify assertion totals, not just exit status.** At default sizes,
  `22.locale.use_facet.mt` executes 200 assertions and
  `22.locale.codecvt.mt` executes 48
  ([analysis-locale-mt-sizing.md](analysis-locale-mt-sizing.md)). Zero
  assertions on a locale test means `localedef` failed and the race
  was never exercised.

## 2. Running the suite through the harness and reading the table

To run the full test suite under `exec`, point `BINDIR` at the plain
build so locale tests invoke plain `localedef`:

```sh
BINDIR="$plain/bin" make -C "$tsan/tests" runall
```

When reading the resulting table against
`doc/notes/baseline/15D.txt` ([ref-test-baseline.md](ref-test-baseline.md)),
four categories of sanitizer-specific differences appear:

### 2.1 Address-space limit warning (`NOUT` → `FORMAT`)

`GNUmakefile.tst` passes `--ulimit=as:$(ASLIMIT)` to `exec`.
ThreadSanitizer cannot initialize its shadow memory under an
address-space cap, so its runtime removes the limit, re-executes the
program, and prints two warning lines to `stderr` (which `exec`
merges into `<target>.out`). Silent regression tests that ordinarily
produce empty output (`NOUT`) therefore produce non-empty output
without a driver summary, so the harness classifies them as `FORMAT`.

### 2.2 `longjmp` exits with status `66` on glibc 2.44

Four programs jump out of signal handlers or test `setjmp`/`longjmp`:

- `0.inputiter`
- `0.outputiter`
- `18.setjmp`
- `18.csetjmp`

Under both GCC 16's `libtsan` and Clang 23's runtime against glibc
2.44, every `longjmp` and `siglongjmp` aborts inside the sanitizer's
interceptor with `can't find longjmp buf` and exit code `66` (TSan's
default `exitcode`). glibc 2.44 (`a5ec880f80`) moved the x86-64
pointer guard out of `%fs:0x30` into the relro variable
`__pointer_chk_guard` (and `78f1f0e39c` added a pointer rotation on
aarch64), which the sanitizer runtimes do not yet read (tracked
upstream as LLVM issue 228263; `PARKED` in `TODO`).

The address-space limit plays no part: exit `66` occurs without it on
both x86-64 and aarch64. `0.inputiter` and `0.outputiter` show an
empty tail because they close `stderr` before triggering assertions,
so TSan's report writes fail with `EBADF`; `18.setjmp` and
`18.csetjmp` print the diagnostic.

### 2.3 Oversized allocations under TSan's allocator

Two tests cannot pass under ThreadSanitizer:

- `18.exception`
- `20.temp.buffer`

Both intentionally request an enormous allocation expecting
`std::bad_alloc`. ThreadSanitizer's `operator new` intercepts the
request and terminates with an out-of-memory error regardless of
`allocator_may_return_null`.

### 2.4 Expected lock-order inversion in `27.objects`

`27.objects` reports one lock-order inversion between `std::cout`'s
stream-buffer mutex and its `ios_base` mutex:

1. An ordinary insertion acquires `cout`'s buffer mutex (via its
   `sentry`) and, on the first call to `fill ()`, acquires `cout`'s
   `ios_base` mutex.
2. `tie ()` acquires `cout`'s `ios_base` mutex
   ([src/ios.cpp](../../src/ios.cpp)) and allocates `_C_usr_data`
   while holding it; `27.objects` installs a replacement
   `operator new` that inserts into `cout`, acquiring the buffer
   mutex under the `ios_base` mutex.

This cycle can deadlock only when a user-supplied `operator new`
writes to the same standard stream that another thread is
simultaneously tying. Classified **won't fix** (2026-10-13): the
report is expected.

## 3. Historical whole-suite measurement

The first full-suite ThreadSanitizer run (2026-10-13, aarch64,
complete `15D` with `CXXOPTS=-fsanitize=thread
LDOPTS=-fsanitize=thread` applied to every post-`config` stage
including `util`, run via `make runall` inside its own `tests`):

- **Wall time:** 419 seconds across 274 programs.
- **Non-zero exits:** 12 total — the four `longjmp` tests (exit
  `66`), the two huge-allocation tests (`18.exception`,
  `20.temp.buffer`), `22.locale.codecvt` timing out at 60 seconds
  behind instrumented `localedef` (avoided by the `BINDIR` recipe in
  chapter 1), plus `27.objects`'s expected lock-order report.
- The rest of the table matched the plain `15D` pin once `NOUT` →
  `FORMAT` from the address-space re-exec warning was accounted for.
