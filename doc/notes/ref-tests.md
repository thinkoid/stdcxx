# The test suite, driver, and harness

## 0. tl;dr

Every clause test links against the static test driver
`librwtest<BUILDTYPE>.a` (`tests/include/rw_*.h`, `tests/src/*.cpp`)
and enters through `rw_test`. Inside `rw_test`, diagnostics such as
`rw_assert` count total and active (failing) checks, support
command-line line/type/severity filtering, and end with a summary
table.

Most string and container tests use the `TEST` table idiom: compact
arrays of `StringTestCase` or `ContainerTestCase` rows whose strings
use `rw_expand` notation (`"a@4096"`, `"<U0>"`) and whose `bthrow`
column selects either expected standard exceptions or an automatic
`bad_alloc` injection loop. One table drives the Cartesian product of
character types, traits, allocators, and iterator categories.

The harness (`util/exec`, symlinked as `./run` in each build
subdirectory) runs each executable under rlimits and a timeout, parses
its summary table, and prints one status row per program.
[ref-test-baseline.md](ref-test-baseline.md) interprets the pinned
tables under `doc/notes/baseline/`.

## 1. The test driver (`rw_test` and `rw_assert`)

### 1.1 Entry point and lifecycle

Tests declare `main` as a thin call to `rw_test`
([rw_driver.h](../../tests/include/rw_driver.h),
[driver.cpp](../../tests/src/driver.cpp)):

```cpp
int main (int argc, char *argv[])
{
    return rw_test (argc, argv, __FILE__,
                    "lib.string.replace", 0,
                    run_test,
                    "|-option-spec", &opt_var);
}
```

`rw_test` performs five steps:

1. Directs output to `rw_stdout` and registers an `atexit` handler so
   destructors can emit notes safely.
2. Registers test-specific options via `rw_vsetopts`, then registers
   the driver's built-in options, and evaluates `argv` together with
   the `RWSTD_TESTOPTS` environment variable (unless
   `--ignore-environment` is given; [cmdopt.cpp](../../tests/src/cmdopt.cpp)).
3. Sets a `setjmp` recovery point and invokes `testfun (argc, argv)`.
   An active `rw_fatal` jumps back out with exit status `9`.
4. Prints the diagnostic summary table
   (`# | DIAGNOSTIC | ACTIVE | TOTAL | INACTIVE |`).
5. When `--compat` is set (the default under `make run`), also prints
   the three-line compatibility footer parsed by `exec`:

```text
## Warnings = 0
## Assertions = 1234
## FailedAssertions = 0
```

### 1.2 Diagnostic functions and severities

The public diagnostic functions
([rw_driver.h](../../tests/include/rw_driver.h),
[opt_diags.h](../../tests/src/opt_diags.h)) are:

| function | severity | label | behavior when `expr == 0` (active) |
|---|---|---|---|
| `rw_info` | S1 | `INFO` | prints informational message |
| `rw_note` | S2 | `NOTE` | prints note (counted as warning by non-compat harness) |
| `rw_warn` | S5 | `WARNING` | prints warning (becomes S4 `XWARN` if line is in `--expect`) |
| `rw_assert` | S7 | `ASSERTION` | prints failure (becomes S6 `XASSERT` if line is in `--expect`) |
| `rw_error` | S8 | `ERROR` | prints error (counted as failed assertion) |
| `rw_fatal` | S9 | `FATAL` | prints fatal error and `longjmp`s out of `testfun` (exit `9`) |

`expr == 0` is **active** (increments both total and active counts and
emits the message when unmasked). `expr != 0` is **inactive** (pass:
increments total only, downgraded to S0 `ITRACE`, unless `--expect`
names that line, which turns an unexpected pass into S3 `EXPECT`).
By default only S0 (`ITRACE`) is masked; S1–S9 are unmasked.
`rw_enable (fun, bool)` toggles a diagnostic family programmatically;
`RW_ASSERT (expr)` ([rw_testdefs.h](../../tests/include/rw_testdefs.h))
is an unconditional internal self-check of test logic.

### 1.3 Driver command-line options

Useful options accepted by every driver-linked test
([driver.cpp](../../tests/src/driver.cpp),
[opt_lines.cpp](../../tests/src/opt_lines.cpp),
[opt_types.cpp](../../tests/src/opt_types.cpp)):

- **Filtering by source line:** `--enable-line=<ranges>`,
  `--no-line=<ranges>`, `--expect=<ranges>` (comma-separated `N`,
  `-N`, `N-`, `N-M`). Tests query `rw_enabled (line)`.
- **Filtering by type:** `--no-<T>` and `--enable-<T>` for `bool`,
  `char`, `schar`, `uchar`, `shrt`, `ushrt`, `int`, `uint`, `long`,
  `ulong`, `llong`, `ullong`, `flt`, `dbl`, `ldbl`, `wchar`, `pvoid`
  (queried via `rw_enabled (name)`).
- **Tristate test options:** options declared with `~` accept
  `--enable-` / `--use-` / `--with-` (`+1`) and `--disable-` /
  `--no-` / `--without-` (`-1`).
- **Verbosity and output:** `--trace` (unmask S0 passes),
  `--severity=<ranges>` (e.g., `--severity=7-9`), `-q` / `--quiet`
  (S7–S9 only), `-b` / `--brief`, `-v` / `--verbose`, `--csv`,
  `--compat`, `--no-stdout`, `-o` / `--output[:file]`,
  `--ulimit=<res>:<num>,...`, `--help`.

### 1.4 Formatting extensions (`rw_printf`)

All diagnostic functions format through `rw_printf` / `rw_snprintfa` /
`rw_asnprintf` ([rw_printf.h](../../tests/include/rw_printf.h)).
Common extensions beyond `printf`:

- `%b` (`true`/`false`), `%m` / `%{#m}` (`strerror` / `ENOMEM`),
  `%K` (`SIGABRT`).
- `%{#c}`, `%{#lc}`, `%{#s}`, `%{#ls}` (escaped, quoted characters
  and strings); `%{S}`, `%{lS}` (`std::string*`, `std::wstring*`);
  `%{Ac}` / `%{Ad}` / `%{Ax}` (arrays).
- Library enums: `%{Is}` (`iostate`), `%{Io}` (`openmode`),
  `%{Iw}` (`seekdir`), `%{If}` (`fmtflags`), `%{Lc}` (locale
  category), `%{LC}` (`ctype_base::mask`), `%{t}` (`struct tm*`).
- Control and callbacks: `%{?}`/`%{:}`/`%{;}` (conditional),
  `%{$VAR}` (environment variables such as `%{$FUNCALL}` set by
  `rw_setvars`), `%{@}` (nested format), `%{+}` (append), and `%{!}`
  user formatters (e.g., `%{/*.*Gs}` for generic `char` / `wchar_t` /
  `UserChar` strings registered in [char.cpp](../../tests/src/char.cpp)).

## 2. The `TEST` table idiom

### 2.1 `StringTestCase`, `ContainerTestCase`, and dispatch

String and container suites define a 13-field row struct
([rw_strings.h](../../tests/include/rw_strings.h),
[rw_containers.h](../../tests/include/rw_containers.h)):

```cpp
struct StringTestCase {
    int         line;     // __LINE__
    int         off;      // target offset (NPOS if unused)
    int         size;     // target count
    int         off2;     // argument offset
    int         size2;    // argument count
    int         val;      // single character value
    const char *str;      // initial target string (directive form)
    size_t      str_len;
    const char *arg;      // argument string (0 => self-reference)
    size_t      arg_len;
    const char *res;      // expected result string (directive form)
    size_t      nres;
    int         bthrow;   // exception / exception-safety selector
};
```

Each test file defines a local `#define TEST(...)` immediately before
each overload's `static const StringTestCase ..._test_cases[]` array,
populating `__LINE__`, `sizeof s - 1`, and `NPOS` for unused columns.
Passing `0` for `arg` selects a self-referential call (for example,
`str.replace (..., str)`).

`DEFINE_STRING_TEST_FUNCTIONS` and `rw_run_string_test`
([21.strings.cpp](../../tests/src/21.strings.cpp)) expand each table
across the Cartesian product of:

- `char`, `wchar_t`, and `UserChar`;
- `std::char_traits` and `UserTraits` (skipping `char_traits<UserChar>`);
- `std::allocator` and `UserAlloc`;
- every listed overload; and
- for iterator-range overloads, 10 iterator categories (`InputIter`,
  `ConstFwdIter`, `ConstBidirIter`, `ConstRandomAccessIter`,
  `pointer`, `const_pointer`, `iterator`, `const_iterator`,
  `reverse_iterator`, `const_reverse_iterator`).

Before running a row, the dispatcher checks `rw_enabled (tcase.line)`
so `--enable-line=<N>` isolates a single row.

### 2.2 Compact string notation (`rw_expand` and `rw_match`)

[char.cpp](../../tests/src/char.cpp) implements two directive forms
inside `str`, `arg`, and `res`:

- `<Uhhhh>` — hex code unit (e.g., `<U0>` for an embedded NUL `'\0'`).
- `<char>@<N>` — repeat `<char>` `N` times (e.g., `"a@4096"`,
  `"<U0>@2"`).

`StringTestCaseData<charT>` expands `str` and `arg` via `rw_expand`
into 256-character stack buffers (falling back to heap allocation for
larger strings). `rw_match (tcase.res, str.data (), str.size ())`
matches the unexpanded directive string directly against the result
buffer, returning the mismatch offset (or `len` on an exact match).

### 2.3 The `bthrow` column and exception-safety loop

The exact integer codes in `bthrow` are interpreted by each test
file's `test_<op>` function; **always check the local file before
picking a non-zero value**:

| `bthrow` | `21.string.replace.cpp` | `21.string.append.cpp` / `assign.cpp` | `21.string.insert.cpp` | `23.list.insert.cpp` |
|---|---|---|---|---|
| `-1` | no exceptions or `bad_alloc` loop | no exceptions or `bad_alloc` loop | no exceptions or `bad_alloc` loop | disables `bad_alloc` loop |
| `0` | `bad_alloc` injection loop | `bad_alloc` injection loop | `bad_alloc` injection loop | `bad_alloc` injection loop |
| `1` | `out_of_range` (`!use_iters`) | `out_of_range` (`cstr_size_size`) | `out_of_range` (`!use_iters`) | disables `bad_alloc` loop |
| `2` | `out_of_range` (`!use_iters`) | `length_error` | `out_of_range` (`size_cstr_size_size`) | disables `bad_alloc` loop |
| `3` | `length_error` | — | `length_error` (`!use_iters`) | disables `bad_alloc` loop |

When `bthrow == 0`, tests that include
[rw_new.h](../../tests/include/rw_new.h) run the operation in an
allocation-failure loop (`for (throw_count = 0; ; ++throw_count)`):

1. Before the call, `rw_get_string_state (str)` snapshots
   `{ data (), size (), capacity () }`.
2. Each iteration arms both `rwt_free_store::throw_at_calls_[0]`
   (the driver's replacement global `operator new`) and
   `SharedAlloc::throw_at_calls_[m_allocate]` (for `UserAlloc`) to
   throw `std::bad_alloc` on the `(throw_count + 1)`-th allocation.
3. On catching `std::bad_alloc`, the test asserts strong exception
   safety (`str_state.assert_equal (...)`) and repeats with a higher
   limit until the call completes without throwing.
4. After the loop, it disarms both triggers (`0`) and checks that
   `throw_count` matches whether capacity had to grow.

### 2.4 Writing a regression against a table test

1. Locate the overload's `..._test_cases[]` array and inspect the
   local `#define TEST(...)` and `bthrow` dispatch in `test_<op>()`.
2. Append a `TEST(...)` row using `<U0>` / `<c>@<N>` notation, `0`
   for `arg` if self-referential, and `bthrow = 0` for normal +
   exception-safety coverage (or the file's exception code).
3. Rebuild the single test and isolate the new row with
   `--enable-line=<line>` (and `--enable-char` / overload flags if
   narrowing further):

   ```sh
   make -C <build>/tests 21.string.replace
   <build>/tests/21.string.replace --enable-line=412 --trace
   ```

4. Run the full test binary (`./21.string.replace`) and check the
   suite table against `doc/notes/baseline/`. Adding one table row
   increases the assertion count across every specialization and
   `bad_alloc` loop iteration, so pinned baselines update with the
   commit.

For bugs that do not fit an existing table test (standalone minimal
reproducers), add a small self-contained test under `tests/regress/`
that exits `0` silently (`NOUT`) on success and calls `assert` on
failure.

## 3. How the harness (`exec`) runs and classifies rows

### 3.1 Environment and limits

[GNUmakefile](../../GNUmakefile) symlinks `./run` in `tests/` and
`examples/` to `$(BINDIR)/exec` and sets `RUNFLAGS = -t 60` in
`makefile.in`. [GNUmakefile.tst](../../etc/config/GNUmakefile.tst)
appends:

```make
RUNFLAGS += --compat -x "--compat -O -" --ulimit=as:$(ASLIMIT)
```

where `ASLIMIT` is `1 GiB` plus `128 MiB × NCPUS` in `pthreads`
builds. `make run` ([makefile.rules](../../etc/config/makefile.rules))
clears `LANG`, `LANGUAGE`, and all `LC_*` variables so host locale
settings cannot perturb tests, creates a fresh `TMPDIR` cleaned up on
exit, sets `LD_LIBRARY_PATH`, `TOPDIR`, and `TZ`, and invokes
`./run $(RUNFLAGS) $(RUNTARGET)`.

### 3.2 Execution and timeout

For each target ([runall.cpp](../../util/runall.cpp),
[exec.cpp](../../util/exec.cpp)):

1. Counts `"warning:"` lines in `<target>.log` and `<target>.o.log`
   and checks that the binary exists and is executable.
2. Forks a child that starts its own session (`setsid`), redirects
   `stdin` from `/dev/null` (or an input file) and both `stdout` and
   `stderr` to `<target>.out`, applies `setrlimit` for any `--ulimit`
   flags, and `execv`s the target.
3. Enforces the `-t` timeout with `alarm()`. If the timer expires,
   the parent signals the child's process group (`-child_pid`) at
   one-second intervals in escalating order: `SIGHUP`, `SIGINT`,
   `SIGQUIT`, `SIGTERM`, `SIGKILL`, `SIGKILL`. Because `SIGHUP` arrives
   first, a timed-out test normally reports status **`HUP`**.
4. Only when the child exits normally with status `0` does the harness
   open `<target>.out` and parse it ([output.cpp](../../util/output.cpp)).

### 3.3 Output parsing and STATUS tokens

In `tests/` (`--compat`), `check_compat_test` scans `<target>.out`
for the three `## Warnings / Assertions / FailedAssertions` lines. In
non-compat test mode, `check_test` parses the `# | (S<N>) ...` summary
table (S7–S9 count as assertions/failures; S2–S6 active count as
warnings). In `examples/` (`-d`), `check_example` diffs `<target>.out`
byte-for-byte against the reference `.out` file.

`print_status_plain` ([display.cpp](../../util/display.cpp)) prints
the `STATUS` column in strict precedence order:

| `STATUS` | meaning |
|---|---|
| `COMP` | failed to compile (no `.o` object) |
| `LINK` | `.o` exists, executable missing |
| `EXIST` | executable not found (child exit `127`) |
| `XPERM` | file exists without execute permission |
| `EXEC` | `fork` failed or `execv` failed (exit `126`) |
| `NOUT` | exit `0`, empty output (expected pass for silent `tests/regress` programs) |
| `OUTPUT` | example missing reference `.out` file |
| `BREF` | example reference file unreadable |
| `DIFF` | example output differs from reference |
| `FORMAT` | exit `0`, output lacked a recognizable driver summary (expected for driver self-tests; also triggered if runtime warnings prepend or alter output without a summary) |
| `OFLOW` | assertion counter overflowed `unsigned` |
| `ERROR` | `stat()` system error on target |
| `NKILL` | process survived all six timeout kill signals |
| `<SIG>` | killed by signal (e.g., `ABRT`, `SEGV`, `FPE`, `HUP` on timeout, `XCPU`) |
| `<N>` | non-zero exit status (e.g., `1`, or `9` from `rw_fatal`) |
| `0` | exit `0` with parsed summary (`WARN`, `ASSERTS`, `FAILED`, `PERCNT` columns populated) |

`WARN` combines compile warnings, link warnings, and test warnings.
`runall` itself always exits `0` after printing `PROGRAM SUMMARY:`;
certification compares normalized tables (`bin/norm`) against
`doc/notes/baseline/*.txt` ([ref-test-baseline.md](ref-test-baseline.md)).
