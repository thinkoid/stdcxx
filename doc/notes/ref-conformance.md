# The conformance record

## 0. tl;dr

The library targets **ISO/IEC 14882:2003**, with extensions and a
selection of Library Working Group defect resolutions. Its public
surface covers the C++03 library's major components. That coverage
is not a claim that every requirement has been verified: the known
defects are `TODO` entries, and only clause 22 has a clause-by-clause
audit (`ref-locale.md`, chapters 8 to 13).

**Building with a modern compiler does not provide a modern standard
library.** The implementation has its C++98 foundation and C++03
interface, and keeps both. The target is the C++03 library, complete,
with the suite clean; later standards are not.

This record describes the tree as of 2026-11-02: component coverage,
concrete departures, selected defect resolutions checked against the
code, and the broad gap to later libraries. Measurements are the
pinned baseline tables in `doc/notes/baseline/`.

## 1. What the C++03 target covers

The original `README` states the target and lists the public headers.
The implementation follows the C++03 library's organization:

| C++03 clause | implemented surface | principal entry points |
|---|---|---|
| 17: library introduction | Configuration, implementation types and library-wide conventions | `include/rw/_config.h`, `_defs.h` |
| 18: language support | Limits, allocation, type information, exceptions and C support headers | `<limits>`, `<new>`, `<typeinfo>`, `<exception>`, `include/ansi/` |
| 19: diagnostics | Standard exception classes and assertion/error facilities | `<stdexcept>`, `<cassert>`, `<cerrno>` |
| 20: utilities | Pairs, function objects and adaptors, allocators, raw-storage algorithms, `auto_ptr` | `<utility>`, `<functional>`, `<memory>` |
| 21: strings | Character traits and `basic_string` | `<string>`, `include/rw/_traits.h` |
| 22: localization | Locale composition and the standard narrow/wide facets | `<locale>`, `include/loc/`, `src/locale_*.cpp` |
| 23: containers | Sequence and ordered associative containers, adaptors and bitsets | `<vector>`, `<deque>`, `<list>`, `<map>`, `<set>`, `<queue>`, `<stack>`, `<bitset>` |
| 24: iterators | Traits, categories, adaptors and stream iterators | `<iterator>`, `include/rw/_*iter*.h` |
| 25: algorithms | Nonmodifying and modifying algorithms, sorting, searching, set and heap operations | `<algorithm>` |
| 26: numerics | Numeric algorithms, complex numbers, valarrays and C mathematics | `<numeric>`, `<complex>`, `<valarray>`, `<cmath>` |
| 27: input/output | Stream state, buffers, formatted/unformatted I/O, files and string streams | `<ios>`, `<streambuf>`, `<istream>`, `<ostream>`, `<fstream>`, `<sstream>`, `<iostream>` |
| Annex D: compatibility | Deprecated facilities including `strstream` and C-style header forms | `<strstream>`, `include/ansi/*.h` |

These are **coverage entries, not certification marks**. In particular,
the C wrappers depend on the host C library, and language-support
facilities meet compiler/runtime interfaces. Their presence cannot
establish every required signature, value or runtime behavior.

The supported platform scope is also narrower than the historical
manual: GCC and Clang on x86 and x86-64 Linux, with aarch64 next; the
library builds and runs its suite there, with lock-free atomic
operations, but no suite tables are pinned for it yet.
Compiler characterizations determine the active implementation paths.
A conformance result must identify that configuration, not just the
source revision.

## 2. Deliberate extensions and departures

The strict switch is gone. `_RWSTD_NO_EXTENSIONS` used to select
`_RWSTD_STRICT_ANSI`, and a block in `include/rw/_config.h` defined
the `_RWSTD_NO_EXT_*` macros under it. The additions behind those
macros left the tree on 2026-09-30 and in October 2026, one subsystem
per commit: the file stream interface of classic iostreams
(descriptors and `FILE*`s, `attach`, `detach`, the permissions
argument, `nocreate` and `noreplace` among it), `setbase`'s bases
other than 8, 10 and 16 with `bin`, the `nolock` and `nolockbuf`
format flags, the `ios_base::failure` subclasses, the `stringbuf`
character pointer constructors and `str` overloads, the deep-copy
`basic_string::copy`, the `num_get` and `num_put` members beyond the
standard's, the `void` forms of `count`, `count_if` and `distance`,
the comparison operators of `vector<bool>::reference`, the allocator
of const elements, and the `bitset` constructors from character
pointers and from `string` and `wstring`. Nothing reads an
`_RWSTD_NO_EXT_*` macro now.

What the gates also covered keeps its code with the macro gone:
choices the standard permits, defect resolutions the block disabled
under an extension name, and two additions kept on their merits.
The table also records the departures no gate covered, the locale's
among them. For a locale row, `ref-locale.md` holds the argument and
the row is its summary. Permitted readings and rules within an added
interface are labeled as such; inclusion in this table alone does not
make a choice a C++03 defect. The [departures manual](../manual.md)
provides the classified inventory.

Four readings of `include` and `src` against 14882:2003, one per
area (the containers, iterators, algorithms, utilities and numerics;
the strings and streams; the locale; clauses 17 to 19 with the C
headers and Annex D), found 67 comments that said "extension", 56
of them on an addition of the library. The code marks each addition
or departure with one word, `addition` or `departure`, beside its
paragraph citation where it has one and alone where it has none:
`// 27.5.2.1, p1; the mode argument: an addition`,
`// addition: long long`. A comment names no document; the locations
each row names are the index from this document to the code. The
word "extension" is left where it names a compiler's or the C
library's extension, a sign extension or a reserved field. One
extension stays by decision: `time_get`'s format members, C++11's
("`time_get` with a format").

| choice in the tree | effect and source |
|---|---|
| Stream truth conversion | `basic_ios` converts to a private pointer-to-member type where 14882:2003's 27.4.4.3 writes `operator void*`. That is LWG 468's resolution, adopted into the first C++0x draft: a conversion to an unspecified type that converts only to `bool`, pointer-to-member the suggested shape, so a stream cannot be deleted, compared to a pointer or passed as an integer by accident, and `void* p = cin;` does not compile. C++11 then replaced it with `explicit operator bool` (LWG 1094), the same contract with language support; the tree keeps the 468 form (`include/rw/_basic_ios.h`). |
| In-place assign | `deque` and `vector` assign over their existing elements where 23.2.1.1, p7-8 and 23.2.4.1, p2-3 write an erase and an insert; the element count and the result are the standard's, the copy and assignment counts are not (`include/deque.cc`, `include/vector.cc`). |
| `unique` predicate argument order (open reading) | C++03 23.2.2.4 p19 and 25.2.8 p1 spell the later element first, `pred(*i, *(i - 1))`. C++11 keeps that order for `list::unique` (23.3.5.5 p19), but reverses it for `unique` and explicitly requires an equivalence relation (25.3.9 p1-2). The library's `list::unique` passes the earlier element first. The algorithm uses earlier-first calls in `adjacent_find`, later-first calls in its following scan, and earlier-first calls in `__unique_copy` (`include/list.cc`, `include/algorithm.cc`). The calls are recorded without choosing a new behavior: an admissible order-sensitive predicate or observable call trace must settle their significance before a regression pins an order. See the [manual's open classifications](../manual.md#8-open-classifications). |
| Retained deque buffers and staged sources | `deque` keeps every buffer it allocates until it is destroyed or swapped away; pops and `clear` empty it without freeing, as `vector`'s capacity survives `clear`. A range insert from any source other than a pointer or the deque's own iterator is consumed into a temporary first, so an exception from the source leaves the deque unchanged, which 23.2.1.3, p2 asks of every exception but `T`'s; other libraries trust the source and do not pay the second copy (`include/deque.cc`, `doc/notes/analysis-deque-redesign.md`). |
| Associative range insertion | C++03 23.1.2 Table 69 requires linear complexity for `a.insert(i, j)` when the input is sorted by `value_comp()`. All four containers append in linear time when each incoming key compares after the current rightmost key. An interleaved or equivalent key takes the ordinary tree descent, so even sorted input can take O(N log(size() + N)) comparisons, the bound C++11 gives in Table 102 (`include/rw/_tree.h`). |
| `bitset<0>` extraction succeeds | 14882:2003 23.3.5.3, p6 calls `setstate (failbit)` "If no characters are stored in str", which for `N` 0 is every extraction; C++11 reads the same. The library has C++20's rule, N4849 20.9.4, p6: "If N > 0 and no characters are stored in str". Extracting into a `bitset<0>` succeeds and stores nothing. No test pins it (`include/bitset.cc`, `__rw_extract_bitset`). |
| Primary template definitions | `char_traits`, `ctype`, `collate`, `codecvt`, `numpunct` and `moneypunct` have primary templates beyond the required specializations (`include/rw/_traits.h`, `include/loc/`). The templates exist; not all of them are usable. `ctype` and `codecvt` define degenerate members for any type, so streams on `signed char` and `unsigned char` instantiate. `collate`'s defines the class and none of its three virtuals: `collate<unsigned char>` compiles and fails to link. Every virtual of `numpunct` and `moneypunct` reaches a stub that asserts in a debug build and returns a null pointer the virtual dereferences in a release build (`include/loc/_punct.h`, `__rw_get_punct`). (`ref-locale.md` ch. 9, 10 and 11) |
| Portable random sequence | The `random_shuffle` generator works in 32-bit words, so the sequence is the same on every target. With thread-local storage, each thread starts the same sequence; without it, threads share a guarded generator. Reducing the result modulo the requested range introduces bias when the range size does not divide 2^32, and a range larger than 2^32 has unreachable indices (`src/random.cpp`). |
| Replaceable allocation functions | `src/memory.cpp` defines the `operator new` and `operator delete` variants a support library lacks, per the `_RWSTD_NO_OPERATOR_*` probes. Its source records that these fallback definitions are no longer replaceable. None of the probes fires in the recorded GCC or Clang configurations. |
| Types local to a file | 14882:2003 18.5.1, p3 has `operator==` return "true if the two values describe the same type". Two classes of one name, each in the unnamed namespace of its file, are two types with one mangled name. GCC begins such a name with `*`; `before`, and `operator==` and `operator!=` through it, then order the two by the addresses of their names, and `name` returns the name without the mark (`src/typeinfo.cpp`). Clang writes no mark: the two compare equal, as they do with GCC's own library, and a handler for one catches the other. `18.support.rtti` asserts that `type_info` and the handler agree. |
| Inline functions hidden in the library | 14882:2003 7.1.2, p4: "An inline function with external linkage shall have the same address in all translation units." The shared library is compiled `-fvisibility-inlines-hidden`, which hides each inline member function that has no mark of its own and is not a member of an explicit instantiation, so the library and a program that calls such a function each hold a copy at its own address: 236 names of the 15D library under GCC, 180 under Clang. No program can compare the two. 134 of the 236 are constructors, destructors and their virtual thunks, whose address a program cannot take (12.1, p12; 12.4, p2). The other 102, members of `char_traits`, `allocator`, `ios_base`, `ctype`, `codecvt` and the stream buffer iterators among them, the library calls and never names as a value: no header or library source applies `&` to one, passes one as a function pointer or forms a pointer to member of one. The 4 names Clang hides and GCC does not are base-object destructors. The library thus hands a program no address it could compare with its own. The static locals of such a function stay shared, since neither compiler hides them under the flag, and none of the 236 has one. No test pins it (`etc/config/gcc.config`, `doc/notes/baseline/15D.exports`). |
| `<pthread.h>` in a reentrant program | 14882:2003 17.4.4.1, p1: "A C++ header may include other C++ headers." `<pthread.h>` is not one. In a reentrant build, `_RWSTD_REENTRANT`, which `_REENTRANT` from `-pthread` sets (`include/rw/_config.h`), `<rw/_mutex.h>` includes `<rw/_mutex-pthread.h>`, which includes `<pthread.h>` for the type of the mutex member of `__rw_mutex_base`. `<string>`, `<streambuf>`, `<istream>` and every locale header reach it, so a program that includes `<string>` sees `pthread_create`, `sched_yield` and the rest at global scope, and one that declares such a name itself collides. The mutex is a member by value of the standard classes that lock; hiding the header needs opaque storage for it and out-of-line lock calls, a layout and ABI change to every such class. No test pins it (`include/rw/_mutex-pthread.h`). |
| A replaceable throw handler | 14882:2003 17.4.4.8, p1 has a library function "report a failure by throwing an exception of the type(s) described in their Throws: paragraph"; 21.3.4, p3, for one, has `at` throw `out_of_range`. Every throw the library makes goes through `__rw::__rw_throw`, most through `_RWSTD_REQUIRES`, and `__rw_throw` calls through the exported function pointer `__rw::__rw_throw_proc`. A null pointer makes `__rw_throw` return at once, and a handler that returns does the same: either way the caller goes on past the failed check, and `basic_string::at` returns `_C_data [__pos]` for a position past the end. A handler that throws something else makes the library throw a type no Throws paragraph names. The pointer is the suite's seam for observing the library's throws: `18.exception` installs a returning handler and checks the ids, `18.support.dynamic` wraps the default one, and `21.string.exceptions` installs one that throws the id as an `int`. A program reaches it only through a reserved name (17.4.3.1.2, p1) in `<rw/_error.h>`, which "should never be #included directly by a program"; no example or reference page teaches it (`src/exception.cpp`, `include/rw/_error.h`). |
| Exceptions take a character pointer | 14882:2003 19.1.1 to 19.1.9 give each `<stdexcept>` class one constructor, `explicit logic_error (const string& what_arg)` and its kin, and 27.4.2.1.1 gives `ios_base::failure` `explicit failure (const string& msg)`. The nine classes and `failure` also take `explicit X (const char*)`, C++11's text: 19.2.1, p4-5 declare `explicit logic_error(const char* what_arg);` with the postcondition `strcmp(what(), what_arg) == 0`, its eight siblings follow, and 27.5.3.1.1, p4 gives `failure` the same without C++11's `error_code`. `<stdexcept>` declares `std::string` incomplete and never defines it, so `throw std::runtime_error ("x")` with no `<string>` in the translation unit compiles through this constructor alone. The pointer used to default to null, which gave every class a default constructor no edition has; the default is gone, and `std::logic_error e;` does not compile. The library's own throws pass a null pointer and assign the text after (`include/stdexcept`, `include/rw/_iosfailure.h`; `src/exception.cpp`, `__rw_throw_exception`). |
| Bump by `streamsize` | `gbump` and `pbump` take a `streamsize` where 27.5.2.3.1, p4 and 27.5.2.3.2, p4 write `int`. The library's own callers pass stream sizes and pointer differences, and an `int` cannot hold the advance of a buffer past `INT_MAX` characters on a 64-bit target. LWG issue 255 asked for this change in 2000 and was closed as not a defect in 2017, to spare the many derived classes in the wild; the library has no such constituency, so this addition stays, the only one of the strict switch's that did (`include/streambuf`). |
| Unsigned range under hex and oct | 14882:2003 27.6.1.2.2 converts `operator>> (short&)` and `operator>> (int&)` through a `num_get::get` on the type that the 2003 `num_get` lacks. C++11 27.7.2.2.2, p2-3 reads a `long` and, outside `numeric_limits<short>` or `numeric_limits<int>`, sets `failbit` and stores the bound. The library does so for a negative value and under `dec` or an empty `basefield`. Under `hex` or `oct` it checks a non-negative value against `USHRT_MAX` or `UINT_MAX` and converts it to the signed type: "ffff" under `hex` stores `short (-1)` with `goodbit`, and "10000" sets `failbit` and stores `SHRT_MAX`. That is the inverse of the inserter, which formats a `short` or `int` under `hex` or `oct` through its unsigned type (LWG 117, C++11 27.7.3.6.2), so `short (-1)` goes out as "ffff" and reads back; C++11's p2 would clamp it to `SHRT_MAX`. An empty `basefield` takes the signed range, since the inserter writes decimal there and the parser cannot tell a decimal sequence from a prefixed one: "40000" sets `failbit` and stores `SHRT_MAX`. `27.istream.fmat.arith` pins the three cases and their `int` counterparts on a 64-bit `long` (`include/loc/_num_get.h`, `__rw_check_overflow_short`, `__rw_check_overflow_int`). |
| `basic_streambuf` takes an open mode | 14882:2003 27.5.2.1 declares the protected constructor `basic_streambuf()`. The library's takes an `ios_base::openmode` that defaults to `in \| out`, which 17.4.4.4, p2 permits: "by adding arguments with default values to a member function signature". The mode lands in the buffer's state and gates the get and put paths, so a derived class can build an input-only base whose `sputc` never stores into the put area and calls `overflow` instead. It is how the library's buffers know their direction: `basic_filebuf` and `basic_stringbuf` pass their modes through it. The default call behaves as the standard's. No test pins it (`include/streambuf`, `include/streambuf.cc`). |
| `fpos` takes a state and names its type | 14882:2003 27.4.3 gives `fpos` the two `state` members, and Table 88 (27.4.3.2, p1) requires construction from an `int` and a `streamoff`. The library's constructor is `fpos (streamoff = 0, const state_type& = state_type ())`: `fpos` is default-constructible and takes a state, which 17.4.4.4, p2 permits. A public `typedef state_type` names the template argument; neither 2003 nor C++11 (27.5.4) declares it. Documented in `doc/manual.md` (7.4; previously in the archived `doc/stdlibref/fpos.html`); no library caller passes a state and no test names either (`include/rw/_traits.h`). |
| Overrides of `xsputn` and `showmanyc` | 14882:2003 27.8.1.1's synopsis lists the virtuals `basic_filebuf` overrides, and 27.7.1's those of `basic_stringbuf`; neither lists `xsputn`, and `basic_stringbuf`'s lacks `showmanyc`. 17.4.4.4, p2 lets an implementation "declare additional non-virtual member function signatures within a class", and "The same latitude does not extend to the implementation of virtual" functions. The library overrides `xsputn` in both, for speed: a bulk write moves the whole block at once where the base's `xsputn` goes a character at a time through `sputc`. `basic_stringbuf::showmanyc` counts the characters written past the end of the get area, where the base's returns 0. The difference shows in a derived class: both overrides store or write the characters themselves and never call `overflow`, so a derived `overflow` does not see `sputn`'s characters. Documented in `doc/manual.md` (7.5; previously in the archived `doc/stdlibref/basic-filebuf.html` and `basic-stringbuf.html`); no test pins the bypass (`include/fstream`, `include/fstream.cc`, `include/sstream`, `include/sstream.cc`). |
| `app` keeps the put pointer at the end | 14882:2003 27.4.2.1.4, Table 86 gives `app` the effect "seek to end before each write". A string buffer cannot act on each write: 27.5.2.2.5, p1 has `sputc`, while a write position is available, `pptr () < epptr ()` (27.5.1, p3), store "c at the next pointer for the output sequence", increment "the pointer", and call no virtual. Under `app` the buffer keeps the put pointer at the end of the sequence instead, as C's "a" mode does: a seek succeeds, and the next write still appends. `str (s)` and the constructor start the pointer at the end, a departure from C++11 27.8.2.3, p3's "otherwise pptr() == pbase() is true" (chapter 3, 562). `seekoff` and `seekpos` with `out` leave the pointer where it is and return the end, the position `pubseekoff (0, cur, out)` reports; an offset outside the sequence still fails, and the get side moves as before. On "abc" in `out \| app`, `pubseekpos (0, ios::out)` returns 3 and `sputc ('x')` gives "abcx"; `27.stringbuf.virtuals` pins it (`include/sstream.cc`, `basic_stringbuf::_C_str`, `basic_stringbuf::seekoff`). |
| An argument of `xsputn` that overlaps the put position | 14882:2003 27.5.2.4.5, p1 has `xsputn` write "as if by repeated calls to sputc(c)", and 21.1.1, Table 37 defines `X::copy(s,p,n)`, under "pre: p not in [s,s+n)", as "for each i in [0,n), performs X::assign(s[i],p[i])". `basic_stringbuf::xsputn` copies its argument to `pptr ()` with `traits_type::copy`, which is `memcpy` for `char` and `wmemcpy` for `wchar_t`. An argument that starts among the pending characters and runs past `pptr ()` meets the table's precondition and overlaps the destination; the two texts define the result as the `sputc` sequence, but C99 7.21.2.1, p2 leaves an overlapping `memcpy` undefined, so the library does not promise it. Only a class derived from the buffer can pass such an argument, since `pbase ()` and `pptr ()` are protected. An argument that ends at or before `pptr ()` is copied as written, across a reallocation too. A departure kept as a limit; no test pins it (`include/sstream.cc`, `xsputn`; `include/rw/_traits.h`, `copy`). |
| A ring of ties is left alone | 14882:2003 27.6.2.3, p2 has the output sentry call `os.tie()->flush()` and 27.6.1.1.2, p2 the input sentry `is.tie()->flush()`. `flush` constructs a sentry of its own (LWG 581), so on a ring of ties the calls recurse without end, and 2003 has no rule against a ring. C++11 27.5.5.3, p2 (LWG 835) adds one: "If tiestr is not null, tiestr must not be reachable by traversing the linked list of tied stream objects starting from tiestr->tie()." The sentry walks the chain with a tortoise and a hare and, on a ring or on two streams of the chain sharing a buffer, does not flush the tie; a chain is flushed as p2 says. Two streams on distinct buffers tied to each other thus synchronize neither: a departure from p2 under 2003, which footnote 292 does not reach, and the library's defined handling of a case C++11 leaves undefined. The precondition is adopted from C++11. `27.ostream` and `27.istream.sentry` pin it (`include/ostream`, `basic_ostream::_C_opfx`). (`analysis-flush-reentry.md` ch. 8) |
| A conversion that makes no progress fails the write | 14882:2003 27.8.1.4, p8 has `overflow` repeat a call of `codecvt::out` that left characters. After `partial`: "output to the file characters from xbuf up to xbuf_end, and repeat using characters from end to p." After `ok` with nothing consumed: "(buf isn't large enough) then increase BSIZE and repeat from the beginning." Where the call consumed nothing and stored nothing, the first repeat is the same call again, without end, and the second grows a buffer without bound. 22.2.1.5.2, p4 does not make such a call the request for more input: its `partial` for which "additional source elements are needed before another destination element can be produced" has `from_next==from_end`, the elements consumed. `basic_filebuf` converts into a buffer of 512 chars that does not grow, since no encoding writes one character in more, and fails the write on a call that consumes nothing and stores nothing, whatever it returns: `sync` returns -1, `overflow` returns `eof`, `sputn` returns the characters written before it, the file holds those and the put area keeps the rest, as 27.5.2.4.5, p5 has a failed flush leave them. A departure from the letter of both sentences. `27.filebuf.codecvt` pins it under both results (`include/fstream.cc`, `_C_write_conv`). |
| Installing the facet a locale holds is a copy | 14882:2003's 22.1.1.2, p13 and 22.1.1.3, p4 give a locale built with a facet no name. The template constructor passes no facet when the locale already holds the same object for the type, so the result is a named copy, equal to the source: `de.combine<num_get<char> >(en)` equals `de`, since every locale holds the one ordinary `num_get<char>` (`include/loc/_locale.h`). (`ref-locale.md` ch. 8) |
| `has_facet` without `throw ()` | The 22.1 synopsis and 22.1.2 declare `has_facet` `throw ()`. The library declares no exception specification. `has_facet` of a standard facet reads a slot and throws nothing; the first `has_facet` of a program's facet type initializes its id under a static guard, and a lock that fails throws `runtime_error` (`include/loc/_locale.h`, `include/rw/_mutex.h`). (`ref-locale.md` ch. 8) |
| `use_facet` checks the dynamic type | 22.1.2, p2 returns the locale's facet for the id. The library `dynamic_cast`s it to the requested type: `use_facet<collate_byname<char> >(locale::classic ())` throws `bad_cast`. `22.locale.globals` pins it for every byname facet (`include/loc/_locale.h`). (`ref-locale.md` ch. 8) |
| An invalid category throws | 22.1.1.2, p14 has no Throws clause. The two-locale constructor with a category outside `all` throws `runtime_error` with the message "bad category value" and the value. The name-and-category constructor checks the category before the name and throws the same, so a bad category is named as such, not as a bad name. `22.locale.cons` pins both, in `test_bad` (`src/locale_combine.cpp`). (`ref-locale.md` ch. 8) |
| `LC_CTYPE` selects nothing where it is 0 | C++03 22.1.1.1.1 p1 requires setwise category intersection and p2 requires acceptance of the `LC_` constants. On glibc, `LC_CTYPE` and an empty intersection both have value 0; `_C_arg2category` maps it to `none`, so the constructors select no facets. `locale::ctype` avoids the collision (`src/locale_body.h`; `ref-locale.md` 8.3). See the [manual entry](../manual.md#35-lc_ctype-equal-to-zero-selects-no-category). |
| `locale::facet` and `locale::id` are the library's classes | The nested classes of the 22.1.1 synopsis are typedefs of `__rw::__rw_facet` and `__rw::__rw_facet_id`. Ordinary code retains the public spellings; the difference is representation and type identity, with implementation members exposed only under reserved names (`include/loc/_locale.h`). See the [manual's representation departure](../manual.md#36-the-facet-and-id-types-are-aliases). (`ref-locale.md` ch. 8.3) |
| A mixed name does not reach the C library | 22.1.1.5, p2 has `locale::global` call `setlocale (LC_ALL, loc.name ().c_str ())` for a named locale. The library makes the call, but glibc takes a composite name only when it lists all twelve of glibc's categories, and the library's lists six: the call fails and the C locale stays as it was. The library keeps its six-category name: the C locale is set for the program's own C calls, and composing glibc's form would tie the name to one C library (`src/locale_global.cpp`). (`ref-locale.md` ch. 8) |
| Encodings known to the library | 22.1.1.1.2, p4 gives a byname facet "the virtual function semantics equivalent to that facet of the locale constructed by locale(const char*) with the same name". `codecvt_byname<wchar_t, char, mbstate_t>` also takes the encoding names `UTF-8` (strict), `utf-8` (relaxed), `ISO-2022-JP` and `ISO-2022-JP-2`, of which glibc has no locale: `locale ("UTF-8")` throws `runtime_error` (22.1.1.2, p7), so the equivalent facet would throw. The library's facet converts with its own converters instead, the "encodings known to the library implementor" of 22.2.1.5, p3, and maps no database for a UTF-8 name. The names have been documented since 2005 (now in `doc/manual.md` 4.1; previously in the archived `doc/stdlibref/codecvt-byname.html`). `22.locale.codecvt` pins the UTF-8 names, constructed directly and installed in a locale, and `22.locale.codecvt.iso2022` the ISO-2022-JP converters (`src/wcodecvt.cpp`, `src/iso2022.cpp`). (`ref-locale.md` ch. 9) |
| Cached `narrow`, `widen` and `always_noconv` | 22.2.1.3.2, p10-11, 22.2.1.1.1, p6-7 and 22.2.1.5.1, p5 have `narrow`, `widen` and `always_noconv` return their virtual's answer. The library calls each virtual once per character and facet and returns the stored answer after; a `do_narrow` result equal to the default is not stored. A derived virtual whose answer changes, or that counts its calls, sees the difference. `22.locale.ctype.mt` pins the narrow and widen caches (`include/loc/_ctype.h`, `include/loc/_codecvt.h`). (`ref-locale.md` ch. 9) |
| `length` counts complete characters | 22.2.1.5.2, p10 has the required instantiations, the wide one among them, return "the lesser of max and (from_end-from)". The byname wide facet returns the bytes of at most `max` complete characters, as LWG 305's resolution reads, which narrows the sentence to `codecvt<char, char, mbstate_t>`; the classic facet gives the same number either way. `22.locale.codecvt.length` pins it (`src/wcodecvt.cpp`, `__rw_libstd_do_length`). (`ref-locale.md` ch. 9) |
| The classic wide `codecvt` narrows by truncation | 22.2.1.5.2, p2 has `out` stop at a character it cannot convert. `codecvt<wchar_t, char, mbstate_t>::do_out` stores the low eight bits of every `wchar_t` and returns `ok`: U+20AC becomes `'\xac'`. No test pins it (`src/wcodecvt.cpp`). (`ref-locale.md` ch. 9) |
| A corrupt `mbstate_t` on the C-library path | 22.2.1.5.2, p1 and p9 require a state that is initial or the result of converting what came before; C99 7.24.6, p3 gives a meaning to a zero-valued object and to one its own functions altered, and to no other contents. The library's own paths assert `mbsinit` in a debug build and return `error`, or 0 from `length`, on any other state. The C-library `in` and `length` of the wide byname facet take the state as the C library takes it, since under glibc a carried half character and a corrupt state answer `mbsinit` alike: a corrupt state there is undefined, and under glibc's UTF-8 `mbrtowc` does not return from one. `22.locale.codecvt` runs its corrupt-state section against the library's paths only (`src/wcodecvt.cpp`, `analysis-codecvt-corrupt-state.md`). (`ref-locale.md` ch. 9) |
| Floating values are grouped | 22.2.2.2.2, p16 inserts thousands separators "For integral types". `num_put` groups the integral part of a floating value too: `1,234,567.500000` under `"\3"`. That is C++11's text, 22.4.2.2.2 stage 2, "For arithmetic types". `22.locale.num.put` pins it (`src/num_put.cpp`, `__rw_put_groups`). (`ref-locale.md` ch. 10) |
| A zero precision is specified | 22.2.2.2.2, p11 puts the precision in the conversion only under `fixed` or when it is positive. The library writes `.0` for a zero precision without `fixed`, so 1234.5 at precision 0 is `1e+03`, not `%g`'s `1234.5`. That is LWG 231's resolution, C++11's text. `22.locale.num.put` pins it (`src/punct.cpp`, `__rw_get_stdio_fmat`). (`ref-locale.md` ch. 10) |
| The `0x` prefix in stage 2 | 22.2.2.1.2, p8's atoms hold no `x` or `X`. `num_get` accepts `0x` and `0X` before hex digits under `hex`, under an empty `basefield` and for `void*`, as `scanf`'s `%x`, `%i` and `%p` do; C++11's atoms add `x` and `X`. `22.locale.num.get` pins it (`include/loc/_num_get.cc`). (`ref-locale.md` ch. 10) |
| `money_put` reads `units` as `"%.0Lf"` | The `long double` overload rounds monetary units to an integer using `%.0Lf`, the spelling in C++11 22.4.6.2.2 p1, rather than C++03 22.2.6.2.2 p1's `"%.01f"`. The scaled numeric path selects zero precision before applying the monetary pattern (`include/loc/_money_put.cc`, `src/num_put.cpp`). (`ref-locale.md` ch. 10.3.10) |
| Two spaces after an international symbol; `sign_posn` 0 as `"()"` | These are readings within the monetary pattern rules, not additional interfaces. A trailing space in the international currency symbol and the pattern's `space` both print, so en_US can produce `-USD  1,234.56`. A locale-data `sign_posn` of 0 becomes the sign `"()"`, whose first character precedes the value and whose remaining character follows the complete pattern (`include/loc/_money_put.cc`, `src/punct.cpp`, `util/localedef/wmonetary.cpp`; 22.2.6.3). (`ref-locale.md` ch. 10.3.11) |
| A monetary group of more than 255 digits | 22.2.3.1.2, p3 makes a group unlimited for an element that is 0, negative or `CHAR_MAX`, and puts no bound on a monetary digit string. `money_put`'s string overload computes its group sizes through `__rw_put_groups`, one byte per group, so an unlimited group of 256 digits or more wraps its count: 256 reads as 0 and ends the separator walk, 300 as 44 and misplaces a separator. It needs an unlimited element after a bounded one, which no glibc locale has, and a string of 256 digits; the integer and long double overloads group in place and do not reach it. Recorded as a limit (`include/loc/_money_put.cc`, `src/num_put.cpp`). (`ref-locale.md` ch. 10) |
| A separator wider than a byte | 22.2.3.1.2, p1-2 and 22.2.6.3.2, p1-2 make each separator one `char_type`. A narrow separator the locale spells in more than one byte is a space when the character is white space in the locale, the no-break spaces U+00A0, U+2007 and U+202F included, and the classic facet's `.` or `,` otherwise: fr_FR.UTF-8's U+202F is `' '`, so `num_put<char>` writes `1 234 567,89`, and de_CH's U+2019 is `','`. The wide facet keeps the locale's character. `22.locale.numpunct` and `22.locale.moneypunct` pin it (`src/punct.cpp`, `__rw_narrow_sep`; `util/localedef/wnumeric.cpp`, `narrow_sep`). (`ref-locale.md` ch. 10) |
| An empty separator turns the grouping off | 22.2.3.1.2, p2 makes the thousands separator "A character", and p3 has the empty grouping indicate "no grouping". Where the locale's thousands separator is empty and its grouping is not, the facet's grouping is empty, narrow and wide, numeric and monetary, and the separator stays `'\0'`: bg_BG's `"\3"` under an empty separator is `""`, so `num_put` writes 1234567 as `1234567`, not `1\0234\0567`, as glibc's `printf` and libstdc++ do. `22.locale.numpunct` and `22.locale.moneypunct` pin it (`src/punct.cpp`, `__rw_get_numpunct`, `__rw_get_moneypunct`; `util/localedef/wnumeric.cpp`, `write_punct`). (`ref-locale.md` ch. 10) |
| A grouping mismatch stores the value | 22.2.2.1.2, p1 and 22.2.6.1.2, p1 leave the value unchanged on an error. Where the separators disagree with `grouping ()`, `num_get` stores the value and sets `failbit`: `12,34` under `"\3"` reads 1234. `money_get` does the same for `units` and `digits`. C++11's 22.4.2.1.2, p3-4 stores first and checks the grouping after. `22.locale.num.get` pins it (`src/num_get.cpp`, `__rw_get_num`; `include/loc/_money_get.cc`). (`ref-locale.md` ch. 10) |
| `money_get` sets `eofbit` on success | 22.2.6.1.2, p1 leaves `err` alone when a valid sequence is recognized. `money_get` adds `eofbit` whenever the input ended, valid or not: `1,234.56` under en_US reads 123456 with `eofbit`. `22.locale.money.get` pins it (`include/loc/_money_get.cc`). (`ref-locale.md` ch. 10) |
| `money_get` keeps the caller's `err` | 22.2, p2 has the `get()` members take an `iostate&` "whose value they ignore"; 22.2.6.1.2, p1 has `money_get` set `err` "to (err|str.failbit)", in every edition since 2003. `money_get` follows its own paragraph and ORs, so a `failbit` passed in stays; `time_get` and `num_get` follow p2 and start from `goodbit`, as C++11 22.4.5.1.1, p8 and 22.4.5.1.2, p12 spell out for the format members. No test pins the OR (`include/loc/_money_get.cc`). (`ref-locale.md` ch. 12.1) |
| `collate<char>` orders bytes as `unsigned char` | 22.2.4.1.2, p1 has `collate<char>` compare lexicographically, by `operator<`, which on a signed `char` puts `'\x80'` before `'a'`. The library compares with `memcmp`, `'\x80'` after `'a'`, and so agrees with `char_traits<char>::lt` under LWG 467 (chapter 3) and with `basic_string<char>::compare` (`src/collate.cpp`). (`ref-locale.md` ch. 11) |
| An invalid catalog is diagnosed | Beyond the valid, still-open catalog precondition of 22.2.7.1.2 p5, `messages::close` throws `invalid_argument` for an invalid or already-closed handle; `get` of an invalid handle returns its default string (`src/messages.cpp`, `include/loc/_messages.cc`). `22.locale.messages` pins the double-close exception. (`ref-locale.md` ch. 11.3) |
| Width and precision in a locale's time format | 14882:2003 22.2.5.3.2 has `do_put` format as `strftime` would, and `strftime` has no width or precision in a directive. A locale's own formats, `d_t_fmt` and the others, may give a directive `%[-|0][w][.p]`, HP-UX `strftime`'s extension, which the 2005 import reads in `__rw_fmt_time`: the width is a minimum field width, the precision a minimum digit count, both applied to the numeric directives only, through `snprintf`. No shipped locale has one. A width or precision is bounded at 64, since no directive produces more than five characters and a larger one sizes nothing but the buffer; the digits past the bound are read and dropped. `22.locale.time.put` pins the bound (`src/time_put.cpp`). (`ref-locale.md` ch. 12) |
| `time_get` with a format | `time_get::get` with a conversion specifier and modifier, `get` over a `strptime`-style format range, and the virtual `do_get` behind them are C++11's 22.4.5.1.1, p6-10 and 22.4.5.1.2, p11-12, not 2003's. They stay as an exception to the 2003 baseline: the facet shipped them in 2001, N2070 and N2211 took them into the standard from this implementation, and the POSIX specifier engine is reachable only through them; it reads every specifier. They left in b7443c95 and came back the same day (`include/loc/_time_get.h`). (`ref-locale.md` ch. 12) |
| Each `do_get` updates the `tm` | A rule of the added format interface: the reader updates the supplied `tm` and keeps no separate state between virtual calls. Existing century, hour and era fields therefore affect later directives; parsing a week number does not derive the remaining date. C++11 22.4.5.1.2 p14 leaves update versus overwrite unspecified (`include/loc/_time_get.cc`). (`ref-locale.md` ch. 12.3) |
| Years before 0 | The added format reader accepts signed `%C`, `%y` and `%Y` within each directive's input width. `time_put` writes century -5 and year 43 for year -543, and does not reduce centuries modulo 100. Years -1 through -99 do not all round-trip through `%C%y`. These rules define the extended-year behavior, rather than a C++03 format-reader requirement (`include/loc/_time_get.cc`, `src/time_put.cpp`). (`ref-locale.md` ch. 12.3) |
| Two-digit years in `do_get_year` | The implementation-defined choice of 22.2.5.1.2 p8 is a year without a pivot: `do_get_year` uses `%Y`, so `"26"` means year 26 and `"12345"` consumes 1234 with the final 5 unread (`include/loc/_time_get.h`, `_time_get.cc`). This is a permitted choice, not a departure. (`ref-locale.md` ch. 12.3) |
| Extensions of the `time_get` and `time_put` interface | The format reader accepts a null `tm*` and parses without storing. `time_put::put` accepts a null pattern-end pointer for a zero-terminated format, and `do_put` with a null `tm*` returns the locale's format text for the supported composite directives. C99/POSIX directives, `%k`, `%l`, `%OC` and `%Op` extend the C90 basis; the reader also recognizes `%Z` and `%z` (`include/loc/_time_get.cc`, `_time_put.cc`, `src/time_put.cpp`). Locale format widths have a separate row above. See the [manual's argument and directive additions](../manual.md#62-additional-directives-and-argument-forms). (`ref-locale.md` ch. 12.3) |
| Narrow names matched by element | `time_get<char>` matches a locale's names, the months, weekdays, `am_pm` and alternate digits, one `char` at a time; under a multibyte charmap a name is a byte string. 14882:2003's 22.2.5.1.2, p6 has the facet read on past a complete name while the characters that follow could still match a longer one, and fail when they do not; the input iterator it reads through cannot give those characters back. A name that is a prefix of longer names, where the longer names' next character shares its first byte with the text after the name, cannot be read through the narrow facet: lzh_TW's alternate digit 廿 before 年 is the case, since 廿四, 廿六 and 廿八 go on with the same first byte as 年. The wide facet matches one `wchar_t` per character, sees the mismatch in its one element of lookahead and reads the name. This is the standard's bound, not the library's; glibc's `strptime` backtracks over a string held in memory, which the iterator interface cannot. The narrow facet's unit is the byte, and CJK date text parses through the wide facet (`include/loc/_punct.cc`, `__rw_match_name`). (`ref-locale.md` ch. 12) |
| Empty `am_pm` names | hy_AM, sm_WS and su_ID define `am_pm` as two empty strings and format a time with `%r`, hy_AM and sm_WS in `t_fmt`, su_ID in `d_t_fmt`; `time_put` writes 09:05:09 and 21:05:09 under `%r` both as "09:05:09 ". `time_get`'s `%p` matches the empty AM name at once, as glibc's `strptime` does, and reads the text back as 09:05:09. The PM half has no bytes to carry and no parser recovers it; the afternoon hours of these three locales do not round-trip under `%r` (`include/loc/_time_get.cc`, `do_get`). (`ref-locale.md` ch. 12) |
| An era mismatch is not a fallback | XSH's `strptime` takes the unmodified conversion "If the alternative format or specification does not exist in the current locale". A locale with era records has the alternative, so `%EC`, `%Ey` and `%EY` on text that is no era of the locale's, "19" under `%EC` in ja_JP, set `eofbit` and read nothing, per C++11 22.4.5.1.2, p13, which makes every failure of a valid `E` directive `eofbit` with unspecified members. glibc's `strptime` falls back to `%C`, `%y` and `%Y` there. A locale without era records reads the three as the plain ones, and `%Ec`, `%Ex` and `%EX` as `%c`, `%x` and `%X` where the era format is empty or missing (`include/loc/_time_get.cc`, `__rw_read_era`; `src/time_put.cpp`, `__rw_get_timepunct`). (`ref-locale.md` ch. 12) |
| A zeroed `tm` lies in an era | `%Ey` reads its year in the era the date in the `tm` lies in, since the `tm` is the only carrier between two `do_get` calls and holds no era. A zeroed `tm` is 1900, which lies in an era under ja_JP (明治 33), th_TH (พ.ศ. 2443) and zh_TW (民前 12), so a lone `%Ey` is determined and p13 does not apply: "8" alone is 明治 8, 1875, under ja_JP. `%EC` before or after it moves the year into the era it names (`doc/notes/analysis-time-get-state.md` chapter 9). (`ref-locale.md` ch. 12) |
| `%Ey` reads four digits | `%Ey` reads up to four digits, 0 to 9999, without a sign, as glibc's `strptime` does: an era's year runs to 2569 under th_TH and 1872 under ja_JP's 西暦. A year outside its era sets `eofbit`, as 平成 40 does (`include/loc/_time_get.cc`, `__rw_read_era_year`). (`ref-locale.md` ch. 12) |
| An era is every record of its name | ja_JP writes each era after 明治 as two records with one name: a first-year record whose format writes 元年, and a record from the next January. Their offsets agree on one count. The era of the reader's lookup and of `%Ey`'s bounds is the union of the records of the name, from the earliest bound to the latest. C++11 22.4.5.1.2, p13 sets `eofbit` where the input does not "unambiguously determine" the members, and 令和 1 names one year: "%EC %Ey" reads "令和 01", which `time_put` writes for 2019-06-01, as 2019. glibc bounds the year by each record alone and cannot read it (`src/era.cpp`, `__rw_get_era_span`). (`ref-locale.md` ch. 12) |
| A plain digit under `%O` only where no symbol exists | `time_get` reads an `%O`-modified value as the locale's alternative symbol where the table defines one, and as ordinary digits only for a value beyond the table. The table is a list of whole numerals, not a digit set: lzh_TW's 32 entries run 〇 to 卅一, and 45 has no spelling in them. That is the inverse of `time_put`, which writes the symbol below the table and ordinary digits from its end, as glibc's `strftime` does, so the reader takes the one text the writer produces for each value: "三" under `%Od` reads 3 and "3" fails; "45" under `%OM` reads 45. glibc's `strptime` takes ordinary digits for any value and latches that choice for the rest of the call. The one text the reader takes that the writer does not produce is "0" for value 0 where the first symbol is empty, a table no shipped locale has. XSH's `strptime` says only that `%O` uses the alternative numeric symbols; the strict reading is kept (`include/loc/_punct.cc`, `__rw_match_name`; `include/loc/_time_get.cc`, `do_get`). (`ref-locale.md` ch. 12) |
| `is_modulo` of the signed types | 14882:2003 18.2.1.2, p56 calls a type modulo if two positive numbers can add to a result that wraps around to a third number that is less, and p57 says that is "generally" true for signed integers "on most machines". A signed sum that leaves the range is undefined (5, p5), so no program may rely on the wrap, and the library says false for every signed type. C++11 18.3.2.4, p60 defines the property by any `+`, `-` or `*` whose result leaves the range, and the example of C++17 [numeric.limits.members], p62 says false for the signed types unless an implementation defines their overflow. GCC and Clang fold `x + 1 < x` on a signed `x` to false, GCC at every optimization level and Clang from `-O1`. A program built with `-fwrapv` still reads false: nothing in a header can tell the flag was given. A type narrower than `int` adds in `int` (5, p9) and is false with the rest. The library said true for the signed types from the 2005 import until 2026. `18.numeric.special.int` pins it (`include/limits`). |
| Compiler types beyond 2003 | `long long` and `unsigned long long` are supported wherever the compiler has them: `numeric_limits`, the `num_get` and `num_put` virtuals and their public callers, the stream inserters and extractors, and `abs`. 14882:2003 does not name the type; the library follows the compiler's type set, and the `LONG_LONG` characterization decides, not a policy switch. The extra virtuals widen two facet vtables; a program that overrides the 2003 virtuals is unaffected (`include/rw/_config.h`, `etc/config/src/LONG_LONG.cpp`, `include/loc/_num_get.h`, `include/loc/_num_put.h`, `include/istream`, `include/ostream`). (`ref-locale.md` ch. 10) |
| Later defect corrections | LWG 559's cv-qualified `numeric_limits` (chapter 3) and LWG 434's `bitset::to_string` overloads (`include/bitset`) are unconditional. |

Copy-on-write strings and the compatibility mutex in their bodies are
implementation choices within the historical design, not automatically
C++03 defects. Their suitability for a later standard's iterator,
invalidation and concurrency requirements requires a separate audit.
The [string tour](ref-string-replace.md) explains the current representation.

**Equal-key ordering is another permitted C++03 choice.** C++03
23.1.2 Table 69 does not specify placement among equivalent keys.
The shared tree gives `multimap` and `multiset` the following order:

| operation | order among equivalent keys |
|---|---|
| Value insertion | The new element follows all existing equivalent elements, preserving insertion order. This also meets C++11 23.2.4 Table 102's rule for `a_eq.insert(t)`. |
| Range construction | Equivalent elements retain their order in the input range. The range walk inserts each element in turn. |
| Hinted insertion | The new element still follows all existing equivalent elements, regardless of the hint. C++11 Table 102 instead places it as close as possible before the hint; that later rule is not implemented. |

In `include/rw/_tree.cc`, `_C_insert` descends right on an equivalent
key. The hinted shortcuts require strict comparisons, so an
equivalent key falls back to that descent. The range walk in
`include/rw/_tree.h` likewise uses ordinary insertion for equivalent
keys. For a `multimap` containing `(1, 'a')` and `(1, 'b')`, inserting
`(1, 'c')` with a hint at the first element still produces the order
`a`, `b`, `c`. This permitted choice is recorded here rather than in
the manual's inventory of C++03 departures.

## 3. Defect resolutions present in the implementation

LWG issue numbers in comments preserve the reasoning behind particular
changes. **A citation alone is not proof that the final resolution is
fully implemented.** The following selected entries have corresponding
code, rather than just a historical mention. “Present” here describes
that code; it does not claim a new conformance test or an audit of every
later amendment to the issue.

| LWG issue | implementation evidence | location |
|---|---|---|
| 596 | `app` alone and `in \| app` open as `"a"` and `"a+"`, the two rows the resolution adds to Table 92 (C++11 Table 132); every combination the table and the resolution do not list fails the open | `src/file.cpp`, `__rw_io_modes`, `__rw_stdio_modes` |
| 23 | Integer extraction checks the range of the destination, sets `failbit` and clamps overflow in the narrowing helpers. (`ref-locale.md` ch. 10) | `include/loc/_num_get.h` |
| 123 | The fill `operator= (const T&)` of `slice_array`, `gslice_array`, `mask_array` and `indirect_array` is `const`, where 14882:2003 26.3.5.4, 26.3.7.4, 26.3.8.4 and 26.3.9.4 declare `void operator=(const T&);`. C++11 26.6.5.4 and its three siblings have the resolution's `void operator=(const T&) const;`, as the helpers' other assignments are. | `include/valarray` |
| 186 | `bitset::set(pos, value)` takes `bool`, defaulting to `true`; the comment calls this the proposed resolution. | `include/bitset` |
| 214 | `set` and `multiset` supply non-const lookup overloads alongside const ones; comments identify the proposed resolution. | `include/set` |
| 253 | The copy constructors of `slice_array`, `gslice_array`, `mask_array` and `indirect_array` are public, where 14882:2003 26.3.5.1, 26.3.7.1, 26.3.8.1 and 26.3.9.1 give each "no public constructors". Under 8.5.3, p5 the copy constructor "shall be callable whether or not the copy is actually done" when the rvalue `v[s]` binds to the `const slice_array&` of the converting `valarray` constructor, so `valarray<int> w (v[s]);` is ill-formed under the 2003 declarations. C++11 26.6.5.1 and its three siblings declare `slice_array(const slice_array&);` under `public:`. The resolution's public copy assignment is not taken: it stays private, as in 2003. | `include/valarray` |
| 307 | Container adaptors expose the underlying container's reference typedefs; `queue::front/back` return those types. | `include/queue`, `include/stack` |
| 350 | `allocator::address` obtains the address through casts to character references, bypassing an overloaded address-of operator. | `include/rw/_allocator.h` |
| 353 | `pair` has the template assignment `template <class U, class V> pair& operator= (const pair<U, V>&)`, which 14882:2003 20.2.2's synopsis lacks. The issue closed as NAD Editorial, resolved by N1856; C++11 20.3.2, p20-22 has the member: "Effects: Assigns p.first to first and p.second to second." | `include/rw/_pair.h` |
| 389 | The const `valarray::operator[] (size_t)` returns `const T&` where 14882:2003 26.3.2.3 returns `T`, "the value of the corresponding element"; C++11 26.6.2.4 has the resolution's `const T&`. `&cv[0]` on a const `valarray` points into the array. | `include/valarray` |
| 396 | The constructor from `basic_string` takes the two digit characters, `'0'` and `'1'` by default, and compares the string's characters with them; `to_string` takes the same pair, and the three overloads of LWG 434 pass it on. The text is C++11 20.5.1 and 20.5.2. | `include/bitset`, `src/bitset.cpp` |
| 453 | String-buffer seeking rejects a nonzero offset when the relevant buffer pointer is null. | `include/sstream.cc` |
| 467 | `char_traits<char>::lt` compares after conversion to `unsigned char`, matching bytewise ordering. | `include/rw/_traits.h` |
| 559 | cv-qualified `numeric_limits` specializations inherit the unqualified specialization. | `include/limits` |
| 562 | A string buffer's put position starts at the end of its initial string when the mode has `ate` or `app`, and at the beginning otherwise; `in` does not move it. C++11 27.8.2.3, p3: "if mode & ios_base::ate is true, pptr() == pbase() + s.size() holds, otherwise pptr() == pbase() is true", which the constructor reaches through `str (s)` (27.8.2.1, p3). `stringstream ss ("abc"); ss << 'x';` gives "xbc". Under `app` the position departs from p3's "otherwise": chapter 2, "`app` keeps the put pointer at the end". | `include/sstream.cc`, `basic_stringbuf::_C_str` |
| 622 | `basic_filebuf` destruction catches exceptions from `close`. | `include/fstream` |

Further cited issues include string construction and search (5, 7,
42), locale conversion (19, 74, 75, 305, 382), stream input and output
(60, 117, 129, 136, 243, 581), string-buffer positioning (432),
and utility/iterator behavior (110, 111, 112, 127, 181, 265, 348).
These are pointers for expanding the record, **not additional
audited resolutions**. Core Working Group citations in the same files
concern compiler language behavior and should not be counted as library
resolutions.

## 4. What the measured failures establish

The [baseline record](ref-test-baseline.md) covers eight configurations:

| GCC pin | Clang pin | build |
|---|---|---|
| `11S.txt` | `11S-clang.txt` | 64-bit debug archive |
| `11s.txt` | `11s-clang.txt` | 32-bit debug archive |
| `15D.txt` | `15D-clang.txt` | 64-bit debug reentrant shared |
| `12D.txt` | `12D-clang.txt` | 64-bit optimized reentrant shared |

Its chapter 2 counts the programs of each table. No table records a
failed assertion, a non-zero exit or a signal. **These are test counts, not
percentages of the standard implemented.** Assertions have unequal scope, and
process failures can prevent later assertions from running.

| area | current evidence and its limit |
|---|---|
| String range self-aliasing | Repaired; the relevant assignment, insertion and replacement tests and regressions pass in all eight configurations. This is evidence for the repaired path, not every string requirement. |
| Locale facets | The `num_get`, `time_get` and `money_get` rows pass. `num_get` and `money_get` grow their digit buffers instead of failing or overrunning, and both throw `bad_alloc` where the buffer size would wrap, `num_get` since e2bc861d. `num_put` and `money_put` also grow their buffers for long or grouped output; allocation failure throws `bad_alloc`, and `__rw_put_buffer` guards own the allocated output storage. The separate monetary grouping limit remains: a group length occupies one byte, so 256 digits or more wrap its count. (`ref-locale.md` ch. 10 and 12) |
| Numerics | The limits, math and valarray rows pass; the failures were test defects and a driver comparison. The extensions row is gone with the switch. |
| Memory/lifetime symptoms | The intermittent string-iterator result was the test driver reading past short buffers, and the `21.cwchar` exit-time corruption a test's use of a write-only stream; both are repaired. |
| Streams | The file streams have the standard's interface only: the additions from classic iostreams (descriptor and `FILE*` constructors, `fd ()`, `attach ()`, `detach ()`, extra open modes, a permissions argument) are gone. `basic_ios::flags ()` meets the postcondition of `init` in every configuration since the locking extension left the format flags. `setbase` and the clearing of `basefield` follow the standard since the `setbase` extension and `bin` were removed; `27.std.manip` pins them. |
| Reentrant locale use | The sanitizer investigation found races and use-after-free in the locale; they are repaired, and each repair has a multithreaded test. The eleven gated locale MT programs pass in every table: they took sizes of their own on 2026-10-13, and six older ones were retired on 2026-10-19 (`ref-test-baseline.md` chapter 3.2). C++03 did not itself specify the later thread library and memory model. |
| Test infrastructure | Several repaired failures belonged to tests or their driver. Known successful `NOUT` and `FORMAT` rows have individual reporting contracts; neither label alone proves success. |

The tables do not cover every optimization mode, configuration switch,
allocator, character type or permitted input. A completed conformance
audit will need requirements and focused checks, not merely a clean
aggregate suite result.

## 5. The gap to later libraries

The public-header inventory remains that of the C++03 implementation.
Representative later facilities absent from this tree are:

| standard generation | missing public facilities |
|---|---|
| C++11 | `array`, `forward_list`, unordered containers, tuples, public type traits, smart pointers such as `unique_ptr` and `shared_ptr`, regular expressions, random distributions, clocks, threads, mutexes, futures and atomics |
| C++14 | Facilities building on that foundation, including `make_unique` and `shared_timed_mutex` |
| C++17 | `string_view`, `optional`, `variant`, `any`, filesystem, memory resources and execution policies |

The generations above are compared against the WG21 working drafts
[N3337](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2012/n3337.pdf)
and [N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf).
They are a coarse inventory, not a complete list of additions or
wording changes.

Existing headers differ too. The inspected `string` and `vector`
interfaces lack the later move/initializer-list overloads and
emplacement interfaces; `<memory>` supplies the historical allocator,
raw-storage and `auto_ptr` facilities. Internal traits and atomic
helpers do not supply public `<type_traits>` or `<atomic>`. The
copy-on-write string itself is outside C++11. **New headers alone
would not make a later library.**

A later dialect also deprecates what C++03 code may rely on. C++11
D.3 deprecates the implicit copy constructor of a class that declares
a copy assignment. `vector<bool>::reference` is such a class, as
23.2.5 declares it: its assignment writes the bit, where its copy
constructor copies the position, so the two cannot both be implicit.
GCC and Clang compile the tree in their default dialect and warn
where a `reference` is copied (`-Wdeprecated-copy`): 7 lines in a 15D
build of the tests under GCC 16. C++20 declares the constructor
`= default`, which C++98 cannot spell. Written out, the constructor
is user-provided, and a function then takes and returns a `reference`
through memory where it passes it in registers now (measured in 11S
on aarch64). So the class stays as 23.2.5 has it, and the warning is
the dialect's. The iterators of `list` and of the tree, and
`allocator`, drew the same warning until each was changed.

## 6. Direction of the conformance work

The target is C++03. The revival does not raise the implementation
language past C++98 and does not implement later libraries; chapter 5
is a record of the distance, not a plan. The work has three tracks:

1. Establish the C++03 baseline: resolve current failures, distinguish
   test defects from library defects, and record the active extension
   policy for each measurement.
2. Expand the defect-resolution ledger: compare each cited issue with
   its adopted wording, identify configuration gates, and attach a
   focused regression or an existing test that actually exercises it.
3. Run the suite against other libraries. Most of it checks standard
   behaviour, not this library's additions. A disagreement with
   libstdc++ or libc++ is a defect in one of them or a question the
   standard leaves open (`TODO`).

Written by OpenAI LeChuck.
Brought up to date with the tree of 2026-11-02 by Claude.
