# The test-suite baseline

The six 64-bit configurations were measured in full at 7ad89421 on
2026-12-05 on aarch64 Linux; the two 32-bit configurations (`11s` and
`11s-clang`) remain at 7d57e054 (2026-12-03, x86-64 Linux) until an
x86-64 run re-pins them. The preceding certification at 45f205c7
measured all eight configurations on x86-64 and the six 64-bit
configurations on aarch64; their normalized tables matched across
architectures.

The whole suite, run under its own harness on the current toolchain.
It is the reference for every change: which tests fail, by how much,
and why, where that is known. The numbers are pinned under
`doc/notes/baseline/`, one file per configuration. Each file is the
harness's own table without the timing columns. The two shared
debug configurations have a second pin, of the names their library
exports (chapter 6).

## 0. The short version

- Every test builds. The harness runs 277 programs per configuration.
- No assertion fails, no program exits non-zero or dies of a signal,
  in any configuration, under either compiler.
- One build type is optimized, 12D. Its table differs from 15D by
  one assertion of `23.deque.iterators` (chapter 4).
- The tables come from a host with every glibc locale installed. A
  host with `en_US.UTF-8` alone differs from them in fifteen locale
  rows (chapter 2). A pin is a configuration's table, whatever the
  machine: the 15D table of an aarch64 host is the x86-64 one row for
  row.
- A failure in the tables is a fact to record, not a regression to
  chase, until its `TODO` entry says otherwise.
- The shared library of 15D exports 2154 names of its own under GCC
  and 2142 under Clang, pinned in `15D.exports` and
  `15D-clang.exports` (chapter 6). It re-exports 167 and 157 names of
  the compiler's support library besides, which the pins leave out.
  An aarch64 build exports the same names.

Toolchain: GCC 16.2.1, Clang 23.1.4, glibc 2.44, x86-64 Linux.
The aarch64 runs use GCC 16.2.1, Clang 23.1.1 and glibc 2.44.

## 1. Running the suite

Run `make run` from a build directory's `tests` subdirectory. It runs
every built test through `bin/exec`, the harness, and prints one row
per program and a summary. The timeout comes from the build's
`makefile.in`: `RUNFLAGS = -t 60`. The slowest single-threaded test
in the recorded runs is `22.locale.codecvt`; its duration depends
on the machine and build configuration.

The rule exports `TOPDIR`, `TMPDIR`, `TZ` and `LD_LIBRARY_PATH`. To
run a test by hand, set `TOPDIR` to the source tree and work from
the build's `tests` directory. The locale tests exec
`../bin/localedef`.

Set only the timeout, and set it in `makefile.in`. `RUNFLAGS` on the
`make` command line replaces the whole variable. It drops the
`--compat` and `--ulimit` options the rules append, and the tables
come out different.

The status column separates process failure from output
classification:

- A nonzero exit or a signal is reported before the output is read.
  `ABRT`, `SEGV` and the like name signals. `HUP` is a timeout.
- After a zero exit the harness looks for the driver's summary.
  `NOUT` means no output. `FORMAT` means no summary it recognizes.
- `EXEC` is a file that could not be executed. `COMP` is a test that
  did not build.

The harness's own zero exit means it finished, not that every test
passed. Read the rows and the summary.

### 1.1 Rows that pass without a summary

Of the 83 regression tests under `tests/regress`, 79 are plain
programs that assert and exit. They print nothing, so a pass is
`NOUT`. Two print without a summary, so a pass is `FORMAT`:
`27.basic_ios.copyfmt.stdcxx-1058` and
`27.stringbuf.members.stdcxx-427`. Two report through the driver:
`22.locale.cons.stdcxx-485` and `22.locale.messages.stdcxx-542`.

Five driver self-tests report on their own. They test the driver's
support functions, not the harness's output parser, and none calls
`rw_test` or reports through `rw_assert`:

| test | successful output | failure contract | successful runner row |
|---|---|---|---|
| `0.cmdopts` | diagnostics from deliberately rejected arguments | unexpected parser or callback results set exit status 1 | `FORMAT` |
| `0.strncmp` | overload banners | a mismatch prints a diagnostic and sets exit status 2 | `FORMAT` |
| `0.valcmp` | specialization banners | a mismatch prints a diagnostic and sets exit status 1 | `FORMAT` |
| `0.braceexp` | none | a mismatch increments `nerrors`; main returns 1 if any occurred | `NOUT` |
| `0.printf` | progress and its own assertion summary | failed checks print a summary and return 1 | `FORMAT` |

Banners and silent success have been these programs' convention since
their first commits. Reporting through libc also keeps the observation
apart from what is observed: `0.cmdopts` replaces the option registry
the driver uses, and `0.printf` tests the formatter the driver's
diagnostics use.

The harness keeps these contracts. `run_target` in `util/runall.cpp`
calls `parse_output` only after a zero, unsignalled exit. `check_test`
and `check_compat_test` in `util/output.cpp` then classify empty
output as `ST_NO_OUTPUT` and a missing summary as `ST_FORMAT`. A
test that uses driver assertions still needs its summary; exit zero
alone does not show success.

## 2. The reference

Four configurations, named as the build system names them. The
number is the debugging, optimization and thread-safety level. `s`
is an archive, `d` a shared library. Lowercase is 32-bit code,
uppercase 64-bit.

| configuration | file | programs | assertions | failed | non-zero exits | signalled |
|---|---|---|---|---|---|---|
| 11S, debug, archive, 64-bit | `baseline/11S.txt` | 277 | 12,346,837 | 0 | 0 | 0 |
| 11s, debug, archive, 32-bit | `baseline/11s.txt` | 277 | 12,342,652 | 0 | 0 | 0 |
| 15D, debug, shared, threads, 64-bit | `baseline/15D.txt` | 277 | 12,349,361 | 0 | 0 | 0 |
| 12D, optimized, shared, threads, 64-bit | `baseline/12D.txt` | 277 | 12,349,362 | 0 | 0 | 0 |

Chapter 4 lists where the four differ.

The host the tables come from has every locale of glibc's
`SUPPORTED` list and the Shift_JIS one built by hand. The locale
tests run the sections gated on the C library knowing a named locale,
and fifteen rows depend on it: `22.locale.codecvt`, `collate`,
`cons`, `cons.stdcxx-485`, the six `ctype` tests, `globals`,
`moneypunct`, `name`, `numpunct` and `time.get`. Each was read in its
test: the program asks the host for its locales with
`rw_locale_query` or `rw_locales` and runs sections only for the
names it finds, or, in `22.locale.name`, constructs locales by their
C library names; `22.locale.cons` runs its category rows where
`setlocale` knows `de_DE.UTF-8` and warns where it does not. The
thirteen other than `globals` and `cons` also moved when the pins
first came from such a host (3c882e6a). The other programs that ask
the host, `22.locale.num.get`, `num.put`, `messages`, `codecvt.do_out`,
`codecvt.length` and the MT programs, use one name they find or run
a fixed number of rounds, and count the same on either host. A host
with `en_US.UTF-8` alone exercises fewer locale-dependent sections,
so its tables differ from the pins in those rows and the totals.
The `run` target of
`etc/config/makefile.rules` clears `LANG`, `LANGUAGE` and the `LC_`
variables before it runs the tests:
`22.locale.moneypunct` exercises the native locale too, and counted
135020 assertions under none, 135050 under `LC_ALL=C` and 135100
under `LC_ALL=en_US.UTF-8` before the target cleared them. A table
depends on the host's locales alone.

`bin/driver` runs the certification. It exports one revision per
configuration, builds each through `bin/buildntest`, runs its suite,
writes a page per build, and compares each table with its pin. The
two are normalized by `bin/norm`, which keeps the table from its
heading to the failed assertions line, drops the timing columns and
squeezes the blanks. The verdict counts the tables identical to their
pins; one that differs fails the run, with the difference beside the
log. Shared builds also have their exported names checked as chapter
6 describes; an extraction or comparison failure fails the run.
`bin/derive-pin` writes a pin from a run log. A pin edited by
hand for one row takes the row's difference in its `Assertions` total
in the same edit; a pin derived from a full run has both.

The tables were pinned on 2026-09-30 from full rebuilds, after the
address-space limit was scaled to the processor count (chapter 3.2)
and the `setbase` extension and `bin` were removed
(`analysis-numeric-base.md`). After the removal of the locking
extension the same day, 15D was measured again in full and the other
five in the rows that named the extension; only `27.basic.ios` moved,
in the two thread-safe tables (`analysis-basic-ios-flags.md`). After
the removal of the file stream additions, also that day, five
configurations were measured again in full and 15D-clang in its
`27.*` rows; only `27.filebuf` moved. The GCC tables were measured
again in full on 2026-10-07, at c755a926. Three rows moved, each with
the commit that changed its test: `19.cerrno` runs 4 assertions, not 5
(d006f308); `21.char.traits.compare` is new (6bb238b6);
`27.ostream.inserters.stdcxx-51` passes (415860cc). All six were
measured again in full on 2026-10-09, when the `once` test of
`__rw_once` came in with its 600 assertions. No other row moved. The
GCC tables were measured again in full on
2026-10-13, at bf5fbd46, after the locale MT tests took sizes of
their own (`analysis-locale-mt-sizing.md`). Only their rows moved:
the seven timeouts of 15D pass, `22.locale.codecvt.mt` counts 1,600
assertions in 15D, not 12,800 (48 since it races the ISO-2022
database cache), and `22.locale.facet.mt` counts 8, not 40, in every
configuration. All six were measured again on
2026-10-14, at c40c5d16, after the strict ANSI removals: `17.extensions`
is gone, `18.exception` counts 1,097, `21.cwchar` 118, `21.cwctype`
294, `22.locale.num.get` 51,894 and `23.bitset.cons` 1,677, in every
configuration; the Clang tables took the locale MT rows of 2026-10-13
in the same run. All six were measured again on 2026-10-19, at
d354aafd, on the host with every glibc locale, after the oracles of
`22.locale.codecvt` were repaired (`analysis-test-fixtures.md`,
chapter 4.5): thirteen of the locale rows above and `money.put.mt`
grew, and nothing else moved.

Since then the pins have moved with the commits below. Counts apply
to every configuration pinned at that point unless an entry names
particular configurations or gives separate 32-bit counts:

- ed33d6d2, 2026-10-19, measured at 708f731d: the locale MT census
  of chapter 3.2. Seven rows went, `22.locale.globals` came, and the
  rewritten locale MT rows count; 268 programs.
- df2646ee, 2026-10-26: `22.locale.ctype.tolower` and `toupper`,
  19,388 to 19,390.
- 5bbe3e4b, 2026-10-26: `22.locale.collate`, 145,854 to 145,856.
- 592e858e, 2026-10-28: `22.locale.time.put`, 2,156 to 2,232; the
  totals were left 76 short.
- 5a8c2912, 2026-10-29: no row; the totals brought to their rows'
  sum.
- fa0fe473, 2026-10-29: `22.locale.ctype.is`, 25,432 to 25,434.
- e33e3773, 2026-10-29: `22.locale.ctype.scan`, 17,124 to 17,126.
- f56f7adb, 2026-10-29: `22.locale.collate`, 145,856 to 145,862.
- e4dedf65, 2026-10-29: `25.merge`, 23,364 to 23,472, and
  `25.sort`, 5,076 to 6,204.
- 11087a6a, 2026-10-29: `22.locale.time.put`, 2,232 to 2,272.
- 8820446f, 2026-10-29: `22.locale.time.put`, 2,272 to 2,304.
- 8cf34a6f, 2026-10-29: `22.locale.money.put`, 1,328 to 1,346.
- 9d3e7b3d, 2026-10-29: `22.locale.time.get`, 2,125 to 2,225, and
  its runtime warnings, 24 to 22.
- 967a487d, 2026-10-29: `22.locale.time.get`, 2,225 to 2,249.
- 4a1b1087, 2026-10-29: `22.locale.time.get`, 2,249 to 2,261.
- 59f3a87e, 2026-10-29: `22.locale.time.get`, 2,261 to 2,337, and
  its runtime warnings, 22 to 20.
- 2829b153, 2026-10-29: `22.locale.time.get`, 2,337 to 2,389.
- 892e6c86, 2026-10-29: `22.locale.time.get`, 2,389 to 2,493.
- e39b96fb, 2026-10-30: `22.locale.time.get`, 2,493 to 2,529.
- d85d3f98, 2026-10-30: `22.locale.time.get`, 2,529 to 2,561.
- 8abda9b3, 2026-10-30: `22.locale.collate`, 145,862 to 145,873.
- dd8f4349, 2026-10-30: `22.locale.ctype.is`, 25,434 to 25,438;
  `ctype.scan`, 17,126 to 17,132; `ctype.tolower` and `toupper`,
  19,390 to 19,395.
- b910448a, 2026-10-30: `22.locale.time.get`, 2,561 to 2,597.
- c964ca59, 2026-10-30: `22.locale.time.get`, 2,597 to 2,605, the
  rows d15125bb added without a pin.
- e438cc11, 2026-10-31: `22.locale.time.get`, 2,605 to 2,729, and
  its runtime warnings, 20 to 12.
- 503ae88c, 2026-10-31: `22.locale.time.get`, 2,729 to 2,819, and
  `22.locale.time.put`, 2,304 to 2,402.
- ffea5ffe, 2026-11-01: `22.locale.time.get`, 2,819 to 3,007, and
  its runtime warnings, 12 to 6.
- 90a98455, 2026-11-01: `22.locale.time.get`, 3,007 to 3,015.
- 50087549, 2026-11-01: `22.locale.time.get`, 3,015 to 3,027.
- 34e12013, 2026-11-02: `22.locale.ctype.toupper` and
  `22.locale.ctype.tolower`, 19,395 to 19,396 each.
- 76b24202, 2026-11-02: `22.locale.num.put`, 1,485 to 1,495 (1,481 to
  1,491 on 32-bit), and `22.locale.num.get`, 51,894 to 51,990.
- 0a3b2cca, 2026-11-03: `22.locale.num.get`, 51,990 to 55,206.
- 5438f794, 2026-11-03: `22.locale.money.put`, 1,346 to 1,352.
- 60c683eb, 2026-11-03: `22.locale.money.get`, 3,952 (3,960 on 32-bit) to
  4,160.
- f58562cd, 2026-11-03: `22.locale.num.put`, 1,495 to 1,499 (1,491 to
  1,495 on 32-bit).
- 9c4860bd, 2026-11-03: `22.locale.time.get`, 3,027 to 3,071.
- c580b059, 2026-11-03: `22.locale.time.get`, 3,071 to 3,131.
- 62777111, 2026-11-03: `22.locale.time.get`, 3,131 to 3,283.
- de46dc9a, 2026-11-03: `22.locale.time.get`, 3,283 to 3,315.
- 499174d2, 2026-11-03: `22.locale.codecvt`, up 22 in each configuration (618 to
  640 under 15D).
- 70192003, 2026-11-03: `22.locale.time.get`, 3,315 to 3,323.
- befeac41, 2026-11-03: `22.locale.codecvt`, up 3 in each configuration (640 to 643
  under 15D).
- 5bd87359, 2026-11-03: `22.locale.codecvt`, up 15 in each configuration (643 to
  658 under 15D).
- 10ad3c6c, 2026-11-03: `22.locale.codecvt`, up 4 in each configuration (658 to 662
  under 15D).
- bc8fa4e7, 2026-11-03: `22.locale.codecvt`, up 6 in each configuration (662 to 668
  under 15D).
- 71b965fb, 2026-11-04: `22.locale.cons.mt`, 1,000 to 800, in 15D
  alone, and the 15D summary brought to the sum of its rows.
- 9ed9ac31, 2026-11-04: the other five tables measured in full by
  the nightly. `22.locale.cons.mt` 400 to 200 in the single-threaded
  ones and 1,000 to 800 in 15D-clang; the summaries brought to the
  sums of their rows; `22.locale.codecvt` one failed in the four
  single-threaded tables, there since 10ad3c6c and unmeasured until
  this run: the C-library wide `length` with a corrupt state, which
  10ad3c6c stopped checking (`analysis-codecvt-corrupt-state.md`).
- 2026-11-04: `22.locale.codecvt` no longer runs its corrupt-state
  section against the two C-library facets in any configuration, as
  the C library takes the state as it comes: 684 to 668 in 11S and
  11S-clang, 688 to 672 in 11s and 11s-clang, 0 failed; 15D and
  15D-clang already skipped them.
- 2026-11-04: `22.locale.collate`, 145,873 to 145,883 in 15D, the
  undefined two-byte character of the test locale, narrow and wide;
  the other five tables are to move by the same ten.
- 2026-11-04: `22.locale.num.put`, 1,499 to 1,465 in 15D: the rows of
  the negative-precision extension leave with it, seven and three
  standard rows in their place; the other five tables are to move
  by the same 34.
- 2026-11-04: `22.locale.num.put`, 1,465 to 1,467 in 15D, a grouped
  long double of 301 digits; the other five tables are to move by
  the same two.
- 2026-11-04: `22.locale.money.put`, 1,352 to 1,353 in 15D, a string
  of 999 digits grouped; the other five tables are to move by one.
- 2026-11-04: `22.locale.money.put`, 1,353 to 1,354 in 15D, `1e320L`;
  the other five tables are to move by one.
- 2026-11-04: `22.locale.time.get`, 3,323 to 3,331, a locale of 101 era
  records; `22.locale.time.put`, 2,402 to 2,406, a 300-character
  `%c`; the other five tables are to move by the same twelve.
- 2026-11-04: `22.locale.time.put`, 2,406 to 2,430 in 15D, six rows
  of formats that grow `do_put`'s buffer, narrow and wide; the other
  five tables are to move by the same 24.
- 2026-11-04: `22.locale.time.get`, 3,331 to 3,332: localedef rejects a
  source of 101 era records; the other five tables are to move by one.
- 2026-11-04: `22.locale.time.put`, 2,430 to 2,438, a width and a
  precision of eleven digits in a format, bounded at 64; the other
  five tables are to move by the same eight.
- d69bfa0b, 2026-11-04: the other five tables measured in full by the
  nightly: the day's rows of `22.locale.collate`, `money.put`,
  `num.put`, `time.get` and `time.put`, as the lines above say, and
  the summaries to the sums of their rows.
- 2026-11-04: `27.filebuf`, 86 to 178 in 15D: every combination of the
  five mode bits, the unlisted ones failing; the other five tables are
  to move by the same 92.
- 2026-11-04: `27.istream.unformatted.get`, 1,650 to 1,652 in 15D, get ()
  after read (); the other five tables are to move by the same two.
- 2026-11-04: `23.list.splice` is new, 29 assertions in 15D, 269
  programs: `splice` and `merge` relink nodes; the other five tables
  are to gain the same row.
- 2026-11-05: `23.list.assign`, 20,542 to 50,000, `23.list.capacity`,
  2,416 to 7,742, `23.list.cons`, 13,164 to 12,434, and
  `23.list.insert`, 35,892 to 61,308, in 15D: with a node per
  element the exception-safety loops run one pass per node, so the
  cases of 331 nodes and more are gone and two shapes they alone
  covered return at 128; the other five tables are to move the same
  way.
- 2026-11-05: `22.locale.globals`, 78,320 to 78,327, in 15D: seven
  rows for a type derived from a standard facet, with its own `id`
  and with its base's; the other five tables are to gain the same
  seven.
- 2026-11-05: `20.function.objects`, 221 to 197 in 15D: the eight
  `__rw` function objects became helpers of `valarray` (68912090); the
  summary followed in 8352eb38.
- 2026-11-05: `27.basic.ios`, 7 to 9 in 15D: `off_type` of `basic_ios`
  and `basic_stringstream` is `traits::off_type`; the other five
  tables are to move by the same two.
- 2026-11-05: `27.strstream` is new, 8 assertions in 15D, 270
  programs: `ostrstream` and `strstream` no longer take `ate` for
  `app`; the other five tables are to gain the same row.
- 2026-11-05: `27.strstream`, 8 to 12 in 15D: `freeze` no longer stops
  writes into a caller's array; the other five tables are to move by
  the same four.
- 2026-11-05: `27.ostream`, 5,788 to 5,798 in 15D: `put` and `write`
  leave the width alone; the other five tables are to move by the
  same ten.
- 2026-11-05: `27.objects`, 22 to 30 in 15D: the standard objects'
  stdio state leaves their format flags; the other five tables are to
  move by the same eight.
- 2026-11-05: `20.function.objects`, 197 to 221 in 15D: the test
  exercises the `valarray` helpers again; with the line above, the
  other five tables do not move.
- 2026-11-05: `27.istream.fmat.arith`, 26,648 to 26,808 in 15D: the
  `short` and `int` extractors take the signed range under an empty
  `basefield`; the other five tables are to move by the same 160.
- 2026-11-05: `27.stringbuf.virtuals`, 86,124 to 86,140 in 15D: a
  string buffer starts writing at its end only under `ate` or `app`;
  the other five tables are to move by the same 16.
- 2026-11-05: `2.smartptr.shared` (121), `2.smartptr.weak` (45) and
  `8.cstdint` (157) leave all six tables with `include/tr1`: 267
  programs in 15D and 265 in the other five, nine runtime warnings
  fewer.
- 2026-11-05: `27.basic.ios`, 9 to 11 in 15D: `getloc` on a non-const
  object returns a copy; the other five tables are to move by the
  same two.
- 2026-11-05: `27.stringbuf.virtuals`, 86,140 to 86,152 in 15D: `app`
  keeps the put pointer at the end, a put-side seek reports it; the
  other five tables are to move by the same 12.
- dc5300f5, 2026-11-15: all six tables replaced whole from one run of
  the six configurations on x86-64. The five other than 15D take
  every row 15D moved since 71bcb14e, the lines above that say "the
  other five tables are to move" among them, and the rows they
  lacked. 15D, edited row by row since then from runs on aarch64,
  keeps every row and takes the sum of its rows for its total, which
  had fallen 3,612 behind. 271 programs in each: new since 71bcb14e
  are `22.locale.codecvt.iso2022`, `23.associative.iterators`,
  `23.list.splice`, `23.vector.bool`, `26.valarray.members` and
  `27.strstream`.
- a653fdbb, 2026-11-15: `20.allocator.members` (40) is new in all
  six tables, 272 programs in each. 15D took the row by hand with
  the test; the other five take it from one run of the six
  configurations on x86-64, in which no other row moved.
- 68ff2270, 2026-11-15: `18.support.rtti`, 24 to 33 in all six
  tables: nine assertions on two types of one name, each local to
  its file. 15D took the row by hand with the test; the other five
  take it from one run of the six configurations on x86-64 at
  482755cb, in which no other row moved.
- ebba8126, 2026-11-16: `26.c.math.depr` is new in all six tables,
  59 assertions, 57 in the two 32-bit ones, where `long` is no wider
  than `int` and the test does not check the values of `abs (long)`
  and `div (long, long)`: `<stdlib.h>` and `<math.h>` bring the
  overloads of 26.5 to the global namespace. 15D took the row by hand
  with the test, 273 programs; the other five take it from one run
  of the six configurations on x86-64 at fe665b84, in which no other
  row moved but that of the line below.
- e73a7ec2, 2026-11-16: `22.locale.category` (28) is new in all six
  tables, 274 programs in each: each standard facet of a named locale
  has the program's `type_info` object, and the program catches the
  library's `runtime_error` by its type. 15D took the row by hand with
  the test; the other five take it from the run of the line above.
- 2026-11-17: `12D.txt` is new, the optimized configuration, 274
  programs and 12,590,260 assertions, none failed. It is derived
  from one run of 12D on x86-64 at 5b56153e; a second build and run
  of the same sources equals it. Two test fixes made the table
  clean. 1679abbd compares the members of `std::tm` in
  `22.locale.time.get`, where `memcmp` read padding that a copy need
  not carry. 5b56153e keeps the division of the `18.limits.traps`
  oracle, which GCC dropped where nothing read the quotient and
  folded for `bool`. A 12D table on aarch64 has the same total.
  `12D-clang.txt` is new beside it, the same table row for row. It is
  derived from one run of 12D-clang on x86-64 at 5b56153e; a second
  build and run of the same sources equals it.
- a8ca14b5, 2026-11-21: all eight tables replaced whole from one run
  of the eight configurations on x86-64, in which ten rows moved with
  the commits that changed their tests, by the same count in every
  table but where the line says. `20.allocator.members`, 40 to 112:
  rows for the members other than `allocate` and `max_size`
  (bb342522). `22.locale.codecvt`, 688 to 696 (692 to 696 on 32-bit):
  `wcsrtombs` gets a terminated buffer (434ebc8b).
  `22.locale.ctype.tolower` and `toupper`, 19,396 to 19,395 each: the
  braced `TEST` drops the stale assertion of the `char` pass
  (c678fd18). `22.locale.num.get`, 55,206 to 58,410: `unsigned short`
  (f5c7bd37). `22.locale.num.put`, 1,467 to 1,559 (1,463 to 1,555 on
  32-bit): `unsigned long long`, and its runtime warnings, 2 to 0
  (e90039b9). `26.accumulate` and `26.inner.product`, 2,048 to 4,096
  each: the call counts (48c779d0). `27.filebuf.codecvt`, 205,586 to
  205,590: `unshift` and a `noconv` `out` of the test facet
  (c759e0e6, d4b5e48a). `27.istream.fmat.arith`, 26,808 to 27,128
  (26,728 to 27,008 on 32-bit): the extractor rows of the four
  unsigned types (8e6572d4, 411ee6b6). No other row moved; 274
  programs in each.
- ef11a8c8, 2026-11-21: all eight tables replaced whole from one run
  of the eight configurations on x86-64, in which four rows are new
  and two moved with the commits that changed their tests, by the
  same count in every table. `22.locale.cons` is new, 52: the
  `runtime_error` of the constructors for a bad name, a null name and
  a bad category, and the categories that combine the classic locale
  with `de_DE.UTF-8` (38100ab6). `23.list.ops` is new, 5,252:
  `remove`, `remove_if`, `unique`, `sort` and `reverse` (91bc5c2e;
  the harness formats their calls since b569103e and 12e9a4dc).
  `23.set`, 4,352, and `23.map`, 4,546, are new: the members of the
  four associative containers, the complexity of Table 69 bounded by
  a counting comparison (82b9f78c). `23.list.splice`, 33 to 43:
  `merge` keeps the list's elements before the equivalent ones of its
  argument and bounds its comparisons (3d9f732c). `27.ostream`, 6,452
  to 6,564: `put` and `write` (51f3193f). The tree's range insert
  (bb488d5a) moved no row; 278 programs in each.
- The test-driver retirement removes the guard-page allocator's self-test
  (58 assertions). Eighteen string and list programs lose allocation
  checks that accepted every result. The filebuf destructor test observes
  EOF on a FIFO and two locale tests lose descriptor surveys. Together
  those 21 rows drop 267,247 assertions in GCC 15D. The other seven tables
  take the same deltas. The timing and allocation rollback checks remain.
- b56b7174, 2026-12-01: GCC 12D and 15D replaced whole from fresh
  runs on aarch64. Three rows move in each: `0.ctype`, 5,109 to
  5,137, gains 28 checks of classification and exception attribution
  (8d22f5d9, fbdd7543, edad7619, cbdc0e24); `23.list.ops`, 5,252
  to 5,126, loses 126 exception checks because the corrected sort
  makes fewer comparisons (b6521c3d); `27.istream.sentry`, 836 to
  845, gains nine wide classification checks (d977d826). Each total
  falls by 89. All 277 programs pass, with no failed assertion,
  non-zero exit or signal. No other row changes. The other six
  tables were not remeasured in that run.
- 2026-12-01, unspecified monetary data: GCC 15D's full suite adds
  88 assertions to `22.locale.money.put`, 1,354 to 1,442. Both the
  C-library path and a compiled C.UTF-8 database supply the classic
  pattern and zero precision for unspecified fields. The checks
  cover both character widths, domestic and international amounts,
  both signs and overloads, with and without `showbase`. All 277
  programs pass; no other row changes. The total is 12,345,084.
  The other seven configurations were not remeasured in that run.
- 45f205c7, 2026-12-02: all eight configurations measured in full
  on x86-64. GCC 12D gains the 88 monetary checks. GCC 11S and
  11s and all four Clang tables take those checks and the three
  count changes above: +28 +88 -126 +9 = -1 assertion per table.
  GCC 15D is unchanged. All 277 programs pass in each run, with
  no failed assertion, non-zero exit or signal. The six 64-bit
  configurations measured on aarch64 give identical normalized
  tables. The 15D export lists match their GCC and Clang pins on
  both architectures; the unpinned 12D lists also match across
  architectures for each compiler.

- 2026-12-02, ignored collation elements: GCC 15D gains 150
  assertions in `22.locale.collate`, 145,883 to 146,033. The checks
  cover both character widths, forward and backward position levels,
  ignored-only strings, leading and trailing ignored elements,
  expansions, direction changes and equal transforms and hashes.
  All 277 programs pass; no other row changes. The total is
  12,345,234 and the exported names remain at pin.

- 2026-12-02, monetary placement limits: GCC 15D gains 144 assertions
  in `22.locale.moneypunct`, 135,028 to 135,172. The 72 cases cover
  all twelve placement fields at -2, -1, zero, the upper limit, one
  above it and 256. They check acceptance and field-specific source
  diagnostics. Against the previous compiler, 48 assertions fail.
  All 277 programs pass with the repair; no other row changes. The
  total is 12,345,378.

- 2026-12-02, source-defined wide ctype repertoire: GCC 15D gains
  39 assertions in `22.locale.ctype`, 91,101 to 91,140. They cover
  wide masks and case pairs outside Latin-1, a source range and a
  blank-only member, Latin-1 encoding rejection and narrow case
  mapping when only one endpoint is encodable. The previous writer
  fails 11 of these assertions. All 277 programs pass with the new
  writer; no other row changes. The total is 12,345,417.

- 7d57e054, 2026-12-03: the other seven configurations measured in
  full on x86-64. Each takes the 150 collation checks of 71a92e1e,
  the 144 monetary checks of 6b231333 and the 39 ctype checks of
  536248ed, 333 assertions more in total. No other row changes.
  All 277 programs pass in each configuration, with no failed
  assertion, non-zero exit or signal. The Clang 15D exported names
  remain at pin.

- 7ad89421, 2026-12-05: the six 64-bit configurations measured in full
  on aarch64 at version `5.0.0`. Each gains 318 assertions in `23.map`
  (4,546 to 4,864) and 159 in `23.set` (4,352 to 4,511) for equal-key
  ordering (d4e4d993), and 3,467 in `26.valarray.cassign` (7,702 to
  11,169) with `TEST (UserClass)` enabled after fixing STDCXX-512
  (979f5b7e, 7ad89421) — 3,944 assertions more in total, and one fewer
  runtime warning (31 to 30). No other row changes. All 277 programs
  pass in each configuration, with no failed assertion, non-zero exit
  or signal; `15D.exports` and `15D-clang.exports` remain at pin. The
  two 32-bit tables (`11s` and `11s-clang`) await an x86-64 run.

The runtime warnings of the 64-bit tables fell from 60 to 42 with
those of `22.locale.time.get`, to 33 when `2.smartptr.shared` and
`2.smartptr.weak` left with `include/tr1`, to 31 when
`22.locale.num.put` lost its two (e90039b9), and to 30 when
`26.valarray.cassign` enabled `TEST (UserClass)` (979f5b7e).

## 3. What fails

### 3.1 `21.string.stdcxx-162`

Nothing fails. The test requires a string body of at most 24 bytes,
and in 15D every string body of the 4.2.x releases carried its own
mutex, 64 bytes, the layout of every release on Linux/x86-64. The
mutex went with that binary interface; the row is `NOUT`, a pass, in
every configuration.

### 3.2 The MT locale rows of 15D

Until 2026-10-13 seven older locale MT tests ended in 15D with
`HUP`: each ran one thread per processor, 32 on the machine the
tables come from, and ran each threaded section to its own 60-second
soft timeout, so the rows recorded the harness, not the library.
They were then sized under ThreadSanitizer, and on 2026-10-19 a
census of what each covered (the commits from 5c1368e6 to ed33d6d2)
retired six of them, `money.get.mt`,
`money.put.mt`, `num.get.mt`, `num.put.mt`, `time.get.mt` and
`time.put.mt` (the `get` and `put` facets hold no state of their
own), turned `globals.mt` into the single-threaded
`22.locale.globals`, and rewrote the rest to the gated shape.

Every locale MT program now provokes the race it covers: four
threads, whatever the processor count, wait on a gate and start
together at the first use of a fresh object, round after round, 200
rounds, and a check judges each round. `22.locale.codecvt.mt` runs
six, one per component database of a cache the process keeps. Each
runs in about a second or less in 15D, and each counts in every
configuration; with one thread, the single-threaded builds run the
rounds without the race.
The eleven, and what each races:

| program | races | 15D |
|---|---|---|
| `22.locale.use_facet.mt` | the facet slots of a fresh body, read at once, every standard facet in turn; leak check: the facets die with the body | 200 |
| `22.locale.facet.mt` | the facet reference counts | 8 |
| `22.locale.id.mt` | a user facet's id | 999 |
| `22.locale.codecvt.mt` | the ISO-2022 converters' database cache, the first conversion through each of the six component databases of `ISO-2022-JP-2` | 48 |
| `22.locale.ctype.mt` | the `widen` and `narrow` caches of a fresh `ctype` facet | 800 |
| `22.locale.numpunct.mt` | the `numpunct` data built from the C library; leak check | 1,200 |
| `22.locale.moneypunct.mt` | the `moneypunct` data, the four facets in turn; leak check | 1,200 |
| `22.locale.time.put.libc.mt` | the `time_put` data, both character types in turn; leak check | 200 |
| `22.locale.messages.mt` | the catalog repository, `open` of one catalog from every thread; leak check | 600 |
| `22.locale.statics.mt` | the swap of the global locale, with the returned locales checked as a multiset | 200 |
| `22.locale.cons.mt` | the constructor from a name and the combinations, from every thread at once; the results compared | 800 |

The harness limits each test's address space to 1 GiB
(`etc/config/GNUmakefile.tst`), STDCXX-440's guard against a test
that takes the machine's memory. In thread-safe builds the limit
grows by 128 MiB per processor, since each thread maps an 8 MiB stack
and a 64 MiB `malloc` arena. On 32 processors 15D runs under 5 GiB.

## 4. Differences between configurations

| row | 11S | 11s | 15D | 12D |
|---|---|---|---|---|
| `18.numeric.special.float` | 134 | 119 | 134 | 134 |
| `20.temp.buffer` | 10888 | 10788 | 10888 | 10888 |
| `22.locale.num.put` | 1559 | 1555 | 1559 | 1559 |
| `26.c.math.depr` | 59 | 57 | 59 | 59 |
| `27.istream.fmat.arith` | 27128 | 27008 | 27128 | 27128 |
| `23.deque.iterators` | 4921862 | 4921862 | 4921862 | 4921863 |
| `atomic_add`, `atomic_xchg` | 0 | 0 | 66, 22 | 66, 22 |
| `22.locale.codecvt.mt` | 12 | 12 | 48 | 48 |
| `22.locale.ctype.mt` | 200 | 200 | 800 | 800 |
| `22.locale.numpunct.mt` | 600 | 600 | 1200 | 1200 |
| `22.locale.moneypunct.mt` | 600 | 600 | 1200 | 1200 |
| `22.locale.cons.mt` | 200 | 200 | 800 | 800 |

Reasons, in order:

- 32-bit GCC skips the signaling NaN section of
  `18.numeric.special.float`. GCC's x87 code generation quiets a
  signaling NaN copied through the floating-point unit, so the
  library's characterization reports none, and the test checks
  `has_signaling_NaN` against the characterization.
- `20.temp.buffer` and `22.locale.num.put` run a few more cases in
  64-bit. Both pass everywhere.
- `22.locale.codecvt` counts the same in 15D and 11S since 2026-11-04,
  when its corrupt-state section stopped running against the two
  libc-backed facets everywhere; 15D had skipped them since
  2a4b5c5f, since their state check sat under the locale lock. 11s
  counts the same as both since 2026-11-21, when
  `test_libstd_do_in` gave the buffer it fills one zeroed character
  more. `test_libstd_do_out` passes that buffer to `wcsrtombs`, and
  in the single-byte locales, `de_DE` and `fr_FR`, `in` fills it
  whole, so until then the C library read past its end. Its two
  checks against the C library thus ran or not with what followed
  the buffer on the heap: under the harness, in 11s alone and for the
  two `fr_FR` names alone, 4 assertions more than 11S and 15D. All
  three now run the checks for the four names, 696 assertions, also
  under `--trace`.
- `26.c.math.depr` checks the values of `abs (long)` and
  `div (long, long)` with an argument an `int` cannot hold, so it
  skips the two checks in 32-bit, where `long` is no wider than `int`,
  and notes that it did.
- `27.istream.fmat.arith` has six more rows in 64-bit. `test_int`
  checks four hexadecimal, octal and decimal inputs only where
  `_RWSTD_INT_MAX < _RWSTD_LONG_MAX`; `test_uint` checks `"-1"` only
  where `_RWSTD_UINT_MAX < _RWSTD_ULONG_MAX`; `test_ulong` checks
  `"-1"` in its eight-byte branch. Each row runs with `char` and
  `wchar_t`, each with standard and user-defined traits, and checks
  the exception, extracted count, `gcount`, state and value: six
  rows times four stream types times five assertions gives the
  120-assertion difference under both compilers.
- `23.deque.iterators` checks the size of the deque's iterator only
  under `_RWSTD_NO_DEBUG_ITER`, which `rw/_defs.h` defines without
  `_RWSTDDEBUG`, so the optimized build counts one assertion more.
- The atomic operation tests count only in the thread-safe builds.
- `22.locale.codecvt.mt` counts two checks per thread and round,
  `22.locale.ctype.mt` one, `22.locale.numpunct.mt` and
  `22.locale.moneypunct.mt` one per thread and two per round, and
  `22.locale.cons.mt` one per thread: 12, 200, 600 and 200 with the
  one thread of a single-threaded build; 48, 800, 1,200 and 800
  with four.

The single-threaded builds run each MT test with one thread. Two
count nothing in any build, `19.exceptions.mt` and
`20.temp.buffer.mt`. Eight count the same in every build:
`22.locale.use_facet.mt`, `22.locale.time.put.libc.mt` and
`22.locale.statics.mt` 200 each, `22.locale.messages.mt` 600,
`22.locale.id.mt` 999, `22.locale.facet.mt` 8, `21.string.cons.mt` 16
and `21.string.push_back.mt` 2.

A commit that re-pins a row of the table above edits the row here.

## 5. The same suite under Clang

`11S-clang.txt`, `11s-clang.txt`, `15D-clang.txt` and `12D-clang.txt`
are the same four configurations built with Clang (`CONFIG=gcc.config CXX=clang` on the `config` line), run and
pinned the same way. `analysis-clang.md` records what it took.

| configuration | assertions | failed | non-zero exits | signalled |
|---|---|---|---|---|
| 11S-clang | 12,346,837 | 0 | 0 | 0 |
| 11s-clang | 12,342,667 | 0 | 0 | 0 |
| 15D-clang | 12,349,361 | 0 | 0 | 0 |
| 12D-clang | 12,349,362 | 0 | 0 | 0 |

Measured at 44420f7a, they matched the GCC tables of that date row
for row, with one exception. `18.numeric.special.float` runs 134
assertions in the 32-bit Clang build, where GCC's runs 119. Clang
generates SSE code for i386, which carries a signaling NaN.

Measured again at c40c5d16 on 2026-10-14, they match the GCC tables
row for row, `21.string.stdcxx-162` included, but for the
`18.numeric.special.float` row of the 32-bit build. `bin/driver`
takes a Clang configuration as the build type with `-clang` appended
and runs it through the same `buildntest` call with `CXX=clang` on
the make line.

Measured again at dc5300f5 on 2026-11-15 with Clang 23.1.4, the same
holds: the 11S and 15D tables equal GCC's, and the 32-bit ones differ
in that one row. The 12D-clang table, pinned on 2026-11-17 at
5b56153e, equals the 12D one row for row.

Measured again at 45f205c7 on 2026-12-02, all four Clang tables
match GCC's except for those 15 assertions in the 32-bit build.
The three 64-bit Clang tables also match across x86-64 and aarch64.
Measured again at 7d57e054 on 2026-12-03 on x86-64, all four Clang
tables include the collation, monetary and ctype checks and match
GCC's except for those 15 assertions in the 32-bit build. Measured
again at 7ad89421 on 2026-12-05 on aarch64, the three 64-bit Clang
tables match GCC's row for row; `11s-clang` awaits an x86-64 run.

## 6. The exported names

The shared library exports the names its headers mark and no others
(README, 6). The suite sees that set only where a program of the
tree calls a name that left it, so the two shared debug
configurations pin it: `15D.exports` and `15D-clang.exports`, one
mangled name per line, sorted bytewise. A mangled name is exact; the
demangled form of a constructor or destructor stands for two or
three symbols. `c++filt` reads a pin or a difference.

The library's objects are compiled `-fvisibility=hidden
-fvisibility-inlines-hidden` (`VISFLAGS` in `etc/config/gcc.config`).
The second flag hides each inline member function that has no mark of
its own, but not a member of an explicit instantiation, which an
unoptimized program calls in the library. Thus the functions that a
program defines for itself where it calls them leave the pins: the
implicitly declared destructors, the instantiations of member
templates, and the inline members of classes that are not templates,
of explicit specializations and of specializations the library does
not explicitly instantiate. The flag removes 236 names of 15D under
GCC and 180 under Clang, 24 of 12D under GCC and 20 under Clang, and
adds none. The library and a program then each hold a copy of such
a function at its own address; the conformance record's row "Inline
functions hidden in the library" says why no program can tell
(`ref-conformance.md`, chapter 2).

The marks stand on the primary templates, not on the `extern
template` declarations, for two reasons. 72 names of the GCC pin are
members of the twelve `_byname` specializations of `messages`,
`numpunct`, `moneypunct`, `time_get` and `time_put` that the library
instantiates implicitly: their destructors, vtables and type
information. Their one mark is the primary template's, so a mark on
the declarations alone would leave them hidden, and
`22.locale.category` checks that a program sees the type information
of each facet as its own. GCC also gives an instantiation the most
restrictive visibility of its template arguments, so `allocator`,
`char_traits` and the two stream buffer iterators carry the mark too:
without it, each specialization that takes one of them as an argument
would be hidden.

`bin/derive-exports` writes the pin from a build's library:

```
bin/derive-exports <build>/lib/libstd15D.so > doc/notes/baseline/15D.exports
```

It takes the names `nm -D --defined-only` lists, without a symbol
version, and keeps those that one of the library's own objects
defines, the `.o` files beside it in the build's `lib` directory.
The rest come from `libsupc++.a`: `gcc.config` links the library
with `-lsupc++`, and the archive's members keep their default
visibility, so the library re-exports their names, 167 under GCC
and 157 under Clang of the 2322 and 2300 that `nm` lists. None of
them is defined by an object of the library. They follow the
compiler release and the archive members the library's objects call
for, not the marks: GCC's objects call `__cxa_bad_cast`,
`__cxa_bad_typeid` and `__cxa_throw_bad_array_new_length` and take
ten names that Clang's do not. The pins leave them out, so a compiler
upgrade that changes the archive does not move them.

The pins come from x86-64 builds. A 15D build on aarch64 exports the
same names under either compiler, so one pin serves both, as one
table does. Two builds of the same sources and toolchain give the
same pin. No exported name carries a source line: the four static
mutexes that `_RWSTD_MT_STATIC_GUARD` keys on `__LINE__` and their
getters, eight names the library exported before the marks, are
hidden.

GCC and Clang differ in 12 names, all of them in the GCC pin. Each
compiler defines the variants of a constructor or destructor that a
library source uses, and GCC also defines the complete-object variant
(`D1`) as an alias of the base-object one (`D2`): the 12 are the
complete-object destructors of the twelve `_byname` specializations.
No mark works for one compiler alone.

A difference from the pin is a name that joined or left the
interface. A name leaves when a mark is lost, or when a typedef or
a forward declaration that names a specialization moves above its
template's marked declaration or definition: both compilers fix the
visibility of a specialization where it is first named. A name joins
with a new mark, or when a library source starts to use a member of
a marked class that the flag does not hide, of which the library then
keeps a copy: a member of a template it does not explicitly
instantiate, defined outside the class without `inline`, as the
destructors of the `_byname` facets are, or under GCC an inline
member its class declares without `inline`. It leaves when the last
such use goes. The nightly run of the eight
configurations derives the names of each shared build and compares
those of 15D and 15D-clang with their pins, and its summary reports
a difference as it reports a table's. `bin/driver` makes the same
check. It writes the names to `<night-dir>/<config>.exports` and the
difference to `<night-dir>/<config>.exports.diff`. The pin comes
from the exported revision, or the directory named by `-p`, as the
table's does. An extraction or comparison failure makes the driver
exit non-zero even when every test table matches. A shared build
without an exports pin is reported as unpinned; its names are still
derived and retained. Archive builds have no dynamic exports to check.

The names of 12D are derived and not pinned, because the set of an
optimized library follows the optimizer as well as the sources and
the marks. Under GCC 16 on x86-64 the 12D library exports 2150
names. 36 names of `15D.exports` are not among them, and 32 of its
names are not in the pin. The 36 and the 32 are members of
`basic_string` that take or make its iterator, `__rw_debug_iter`
under `_RWSTDDEBUG` and a pointer in 12D. Under Clang 23 the 12D
library exports 2126 names: those of `15D-clang.exports` less the 36
and the base-object destructors (`D2`) of the twelve `_byname`
specializations, plus the 32. A pin of the 12D names would thus move
with a compiler release that inlines differently, with no change in
the tree.

A program compiled at `-O0` still links against the library built at
`-O2`: it leaves undefined only the user-declared inline members of
the explicitly instantiated classes, which the library's explicit
instantiations emit at every level, and it emits for itself the names
an optimized library drops, the implicitly declared destructors, the
instantiations of member templates and the inline functions that are
not templates. The measurement recorded in b7e9e921, for the suite
at 5b56153e, covered 274 tests, 134 examples, the test driver and
four utilities. Under GCC 16 and Clang 23 on x86-64, those programs
compiled at `-O0` linked against the `-O2` library of the same
compiler with no undefined name, and the suite's table equalled
that of the build at `-O2` throughout. This measurement does not
cover programs added after that revision.

A commit that moves the set derives the pin again and names in its
message the names that joined or left, and why.
