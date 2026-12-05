# ABI, exports, and versioning

## 0. tl;dr

The revival targets complete ISO/IEC 14882:2003 conformance and keeps
neither source nor binary compatibility with the 4.2.x release line.
The version rule itself still holds: the major number tracks source
compatibility and the minor number tracks binary compatibility. The
macros in [_config.h](../../include/rw/_config.h) still read `4.2.2`
until a release is cut; the next release number is `5.0`.

Shared libraries are built with `-fvisibility=hidden
-fvisibility-inlines-hidden`, exporting only declarations marked
`_RWSTD_EXPORT` (2,154 symbols in GCC `15D`, 2,142 in Clang `15D`).
`bin/derive-exports` filters out re-exported `libsupc++` symbols, and
`bin/driver` checks every pinned shared build against
`doc/notes/baseline/*.exports`.

Because `basic_string` is an inline handle whose header code directly
indexes the `__rw::__string_ref` block stored immediately *before*
`_C_data`, any change to the string body's size, layout, sentinel, or
reference-counting protocol breaks every pre-existing caller binary.

## 1. Version macros and `_RWSTD_VER` checks

[_config.h](../../include/rw/_config.h) defines the version macros:

```cpp
#define _RWSTD_VER 0x04020200          // 0xMMmmuupp
#define _RWSTD_VER_STR   "4.2.2"       // patch omitted when 0
#define _RWSTD_VER_MAJOR ((_RWSTD_VER >> 24) & 0xff)
#define _RWSTD_VER_MINOR ((_RWSTD_VER >> 16) & 0xff)
#define _RWSTD_VER_MICRO ((_RWSTD_VER >>  8) & 0xff)
#define _RWSTD_VER_PATCH (_RWSTD_VER & 0xff)
```

The compatibility contract documented in `_config.h` is:

- **Same major, increasing minor** (e.g., `4.1` → `4.2`): backward
  source and binary compatible (new library runs old binaries).
- **Same major and minor, changing micro** (e.g., `4.2.1` → `4.2.2`):
  forward and backward source and binary compatible.
- **Different major** (e.g., `4.x` → `5.0`): neither source nor binary
  compatibility is promised.

### Current `_RWSTD_VER` consumers

Every `#if _RWSTD_VER_MAJOR < 5` compatibility guard in `include/` and
`src/` (including the x86-64 string mutex guard and retired MSVC
guards) was removed in `d743fa8d` and `58d5f40b`. Only four sites in
the tree still reference `_RWSTD_VER`:

| site | role |
|---|---|
| [GNUmakefile](../../GNUmakefile) | parses `_RWSTD_VER` via `awk` into `LIBVER` (`4.2.2`), written to `makefile.in` and appended to the shared library filename |
| [src/version.cpp](../../src/version.cpp) | embeds `_RWSTD_VER_STR` in `__rw::__rw_ident[]` for POSIX `what` (hidden from dynamic exports since `77ae0f7b`) |
| [tests/src/driver.cpp](../../tests/src/driver.cpp) | prints the library version in the test banner |
| [tests/numerics/26.valarray.cassign.cpp](../../tests/numerics/26.valarray.cassign.cpp) | `#if 0x05000000 > _RWSTD_VER` — the sole remaining live conditional on `_RWSTD_VER`, skipping `TEST (UserClass)` (STDCXX-512) while `_RWSTD_VER` remains `4.2.2` |

## 2. Shared library naming, visibility, and exports

### 2.1 Library naming and ELF metadata

[GNUmakefile.lib](../../etc/config/GNUmakefile.lib) builds shared
libraries as `libstd<BUILDTYPE>.so.<LIBVER>` (currently
`libstd15D.so.4.2.2`) with a symlink `libstd<BUILDTYPE>.so` pointing
to it, compiled with `-fPIC -fvisibility=hidden
-fvisibility-inlines-hidden` and linked with `-shared -lsupc++`.

The build sets neither `DT_SONAME` (`-Wl,-soname`) nor ELF symbol
versions. The historical `src/mapfile.gcc` (`RWSTD.4.1.3`) was never
passed on Linux (`MAPFLAGS` was empty) and was removed in `f0713560`.

### 2.2 Visibility control

In [include/rw/_defs.h](../../include/rw/_defs.h), `_RWSTD_EXPORT`
expands to `__attribute__ ((__visibility__ ("default")))` unless
`_RWSTD_NO_VISIBILITY_ATTRIBUTE` is defined, and `_RWSTD_TI_EXPORT` is
`_RWSTD_EXPORT`.

Visibility was tightened in three steps:

1. **`77ae0f7b`** added `VISIBILITY_ATTRIBUTE.cpp` and
   `-fvisibility=hidden`, dropping GCC `15D` exports from 3,044 to
   2,558 (Clang `15D` from 2,930 to 2,479). Marks sit on primary
   templates so the 12 implicitly instantiated `_byname` facets export
   their symbols and so GCC's template-argument visibility propagation
   does not hide instantiations parameterized on `allocator`,
   `char_traits`, or stream buffer iterators.
2. **`026aa893`** ensured `src/ti_*.cpp` units see `extern template`
   declarations rather than keeping hidden copies of each other's
   explicit instantiations.
3. **`4c6727da`** added `-fvisibility-inlines-hidden`, removing 223
   inline symbols in GCC `15D` and 180 in Clang `15D` (the C++03 7.1.2
   p4 inline function address tradeoff is recorded in
   [ref-conformance.md](ref-conformance.md)). `593db6dc` later marked
   five primary facet templates so `_RWSTD_NO_INSTANTIATE` builds
   continue sharing facet IDs and RTTI.

### 2.3 Export pins and symbol inventory

[bin/derive-exports](../../bin/derive-exports) extracts the library's
own dynamic exports by intersecting `nm -P -D --defined-only`
(stripping any `@version`) with `nm -P -g --defined-only` over the
build's `lib/*.o` files, sorted under `LC_ALL=C`. That excludes
re-exported symbols pulled in from static `libsupc++.a` (167 under
GCC, 157 under Clang).

`bin/driver` checks every pinned shared build against
`doc/notes/baseline/*.exports` (identical on x86-64 and aarch64):

- `15D.exports`: **2,154** symbols
- `15D-clang.exports`: **2,142** symbols

The 12-symbol difference consists entirely of GCC's `D1`
complete-object destructor aliases for the 12 implicitly instantiated
`_byname` facet specializations. Optimized `12D` builds are derived
and retained by `bin/driver` but not pinned because optimizer inlining
and debug-vs-pointer string iterator signatures shift the export set
(2,150 under GCC 16, 2,126 under Clang 23).

Breakdown of `doc/notes/baseline/15D.exports` (2,154 symbols):

| count | category |
|---:|---|
| 761 | iostreams (Clause 27, `strstream`, inserters/extractors) |
| 353 | limits and numerics (Clauses 18 & 26: `numeric_limits`, `valarray`, `slice`, `gslice`, `complex`) |
| 352 | locales and facets (Clause 22) |
| 271 | strings and `char_traits` (Clause 21: `basic_string<char\|wchar_t>`) |
| 226 | RTTI, vtables and VTTs (76 typeinfo, 76 typeinfo name, 70 vtable, 4 VTT) |
| 111 | `__rw::` internal helpers and runtime support |
| 56 | exceptions and RTTI classes (Clauses 18–19) |
| 24 | guard variables for function-local statics |

## 3. What breaks when the string body changes

`basic_string` ([include/string](../../include/string),
[include/string.cc](../../include/string.cc)) is a single pointer
`_C_data` to character 0, while its metadata header
`__rw::__string_ref` ([include/rw/_strref.h](../../include/rw/_strref.h))
lives immediately *before* `_C_data` in the same allocation (see
[ref-string-replace.md](ref-string-replace.md) chapter 1). Because
half the class is inlined into caller translation units while
explicit instantiations (`src/ti_string.cpp`, `src/ti_wstring.cpp`)
live in `libstd*.so`, changing `__rw::__string_ref` breaks binary
compatibility in five concrete ways:

1. **Negative-offset header addressing.** Callers inline
   `_C_pref()`, which computes `static_cast<__string_ref*>(
   static_cast<void*>(_C_data)) - 1`, subtracting
   `sizeof(__string_ref)` bytes from `_C_data`. If a caller and the
   library disagree on `sizeof(__string_ref)` (for example, 64 bytes
   with an embedded `pthread_mutex_t` vs 24 bytes without), they read
   and write different addresses for `_C_refs`, `_C_cap` and `_C_size`,
   and pass the wrong base pointer to `allocator::deallocate`.
2. **Inlined vs out-of-line field offsets.** `size()`, `capacity()`,
   `clear()`, `push_back()`, `begin()`, copy construction and
   `_C_unlink()` are inlined in `<string>`, whereas `_C_get_rep()` and
   `replace()` are called out of `libstd*.so`. Reordering or resizing
   any field in `__string_ref` corrupts every string passed across the
   library boundary.
3. **Allocation size and destructor mismatch.** `_C_get_rep()` allocates
   `__cap + sizeof(__string_ref) / sizeof(value_type) + 2` elements
   and calls `_C_init()`, while inlined `_C_unlink()` computes the
   deallocation size from the caller's `sizeof(__string_ref)` and
   calls `_C_destroy()`. A mismatch passes the wrong count to
   `deallocate` and either leaks `_C_mutex` or calls
   `pthread_mutex_destroy` on non-mutex memory.
4. **Static empty-string sentinel (`_C_null_ref`).** `libstd*.so`
   exports `basic_string::_C_null_ref` (`__rw::__null_ref`, containing
   a `__string_ref` followed by `_C_eos`). Callers inline
   `_C_nullref()->data()` and test `this == string_type::_C_nullref()`
   in `_C_inc_ref` / `_C_dec_ref` / `_C_unref`. Changing
   `sizeof(__string_ref)` shifts `_C_eos`, mismatches the ELF symbol
   size (`st_size`), and causes `_C_unlink` to miss the sentinel check
   and attempt to free static storage.
5. **Reference-count protocol mismatch.** Mixing a translation unit
   that updates `_C_refs` under `_C_mutex` with one that uses atomic
   built-ins — or changing `_RWSTD_STRING_REF_OFFSET` (1, where stored
   `0` means one owner and `-1` means unshareable) — breaks concurrent
   copy/destroy synchronization on shared bodies.

## 4. Breaking changes since 4.2.x (toward 5.0)

The revival accumulated the following ABI and source breaks relative
to 4.2.2:

| change | commits | effect |
|---|---|---|
| String-body mutex removed on x86-64 Linux | `58d5f40b` | drops `_C_mutex` from `__string_ref` (64 B → 24 B on LP64) and switches to atomic refcounting ([adr-string-body-mutex.md](adr-string-body-mutex.md)) |
| Dead `numpunct` cache members removed | `3b046e29` | shrinks `std::numpunct<_CharT>` and alters derived-class layouts |
| x86 / x86-64 atomic assembly removed | `3b046e29`, `09eafeac` | removes exported `__rw_atomic_add*` / `__rw_atomic_xchg*` symbols in favor of `__atomic` built-ins |
| Stream locking flags moved out of `fmtflags` | `1803887b` | removes `ios_base::nolock`/`nolockbuf` and adds `ios_base::_C_nolock`, changing `sizeof(ios_base)` and all derived streams |
| Pre-standard extensions & `tr1/` removed | `3ef7f10d`, `a139fb29`..`f402f64c`, `56e87c8e` | removes `_RWSTD_STRICT_ANSI`, file-descriptor stream ctors, `ios_base::failure` subclasses, `stringbuf` `char*` overloads, `num_get` `short`/`int`, `allocator<const T>`, and incomplete `include/tr1/` ([analysis-post-strict-ansi.md](analysis-post-strict-ansi.md)) |
| Locale body and facet overhaul | `1e5236a4`..`7a72a557` | removes global locale/facet repositories, `_C_get_std_facet`, facet bitmaps, and makes standard facet destructors protected |
| `list` iterator split and node relinking | `6176752e`, `bae140ef` | splits `list::iterator` and `list::const_iterator` into distinct types, changing mangled signatures |
| Hidden default visibility and mapfile removal | `77ae0f7b`, `4c6727da`, `f0713560` | removes ~890 internal and inline symbols from the dynamic symbol table and drops `src/mapfile.gcc` |
