# Apache stdcxx: departures from C++03

The Apache C++ Standard Library originated at Rogue Wave and was
open-sourced through Apache in 2005. This revival continues the 4.2.x
maintenance lineage, retaining C++03 as its library specification and
C++98 as its implementation language. The original API descriptions
are superseded here by a record of differences from that specification.

Historical background: [project overview](../README.md).

## 0. tl;dr

This manual lists additions, corrections, departures and known limits
relative to **ISO/IEC 14882:2003 (C++03)**. The standard supplies the
ordinary library contract; the entries below specify the differences.

| classification | meaning |
|---|---|
| Addition | An interface or defined behavior beyond C++03; permitted implementation latitude is identified explicitly. |
| Correction | Selected later wording replaces the published C++03 wording. |
| Departure | A specified signature, operation or result differs. |
| Limit | A known input or configuration is not supported as specified. |

Code excerpts retain implementation spelling and are not standalone
programs. `/* ... */` separates omitted regions. LWG denotes the Library
Working Group. A cited issue identifies the associated correction;
it does not claim adoption of every subsequent amendment.

Open classifications appear in chapter 8. This inventory is not a
certificate of complete conformance. Ordinary implementation choices,
repaired defects and removed extensions are excluded.

**Contents**

1. [Headers, language support and diagnostics](#1-headers-language-support-and-diagnostics)
2. [Utilities, containers and algorithms](#2-utilities-containers-and-algorithms)
3. [Locale construction and facet interfaces](#3-locale-construction-and-facet-interfaces)
4. [Character conversion and collation](#4-character-conversion-and-collation)
5. [Numeric and monetary conversion](#5-numeric-and-monetary-conversion)
6. [Date and time extensions](#6-date-and-time-extensions)
7. [Numerics and streams](#7-numerics-and-streams)
8. [Open classifications](#8-open-classifications)

## 1. Headers, language support and diagnostics

### 1.1 C declarations also appear at global scope

**Departure — C++03 17.4.1.2 p4.** The default wrappers expose the
host declarations globally and import them into `std`. C++11
17.6.1.2 p4 permits this arrangement; C++03 places the declarations
in `std`. Additional host names, such as POSIX `random`, can also
become visible and conflict with application declarations.

**Implementation — `include/ansi/cstdlib` (separate extracts):**

```cpp
#  include _RWSTD_ANSI_C_STDLIB_H
/* ... */
using ::abort;
using ::abs;
using ::atexit;
using ::atof;
using ::atoi;
using ::atol;
using ::bsearch;
```

Sources: [cstdlib](../include/ansi/cstdlib),
[cmath](../include/ansi/cmath),
[`include/ansi`](../include/ansi),
[C-header reference](notes/ref-c-headers.md).

### 1.2 Optional pure C headers have narrower functionality

**Conditional limits — `_RWSTD_USE_PURE_C_HEADERS`.** The separate
pure-header declarations have the following restrictions; they are
not a fully conforming alternative to the default wrappers.

| facility | limitation |
|---|---|
| `<cstdlib>` overloads | `abs(long)` and `div(long,long)` are inside the conditional for C/C++ language-linkage overloads. Where `_RWSTD_NO_EXTERN_C_OVERLOAD` is defined, these C++03 26.5 overloads disappear. |
| `<cmath>` overloads | The pure declarations supply the `double` functions, but not the required `float`, `long double`, and integer-exponent overload set of 26.5. |
| `<cstdarg>` | The fallback macros use stack-pointer arithmetic and an unqualified `va_list`; they do not implement register-based variadic calling conventions. |
| `<csetjmp>` | The Linux fallback with eight-byte `long` declares `jmp_buf` as 25 `long` objects, which is not a portable description of the C library's buffer. In particular, the recorded aarch64 layout is larger. |
| Reentrant headers | `<pthread.h>` needs C-library types beyond the pure C90 declarations, so ordinary C++ headers can fail to compile in this combination. |

**Implementation — `include/ansi/_csetjmp.h`:**

```cpp
#  elif 8 == _RWSTD_LONG_SIZE
// ILP64: sizeof (jmp_buf) == 200
typedef long jmp_buf [25];
#  endif
```

Sources: [_cstdlib.h](../include/ansi/_cstdlib.h),
[_cmath.h](../include/ansi/_cmath.h),
[_cstdarg.h](../include/ansi/_cstdarg.h),
[_csetjmp.h](../include/ansi/_csetjmp.h),
[_mutex-pthread.h](../include/rw/_mutex-pthread.h).

### 1.3 Reentrant headers expose POSIX declarations

**Departure — C++03 17.4.4.1.** Reentrant headers that need the mutex
representation expose POSIX declarations. Consequently `<string>`
can introduce global names beyond the C++ library's reserved set.

**Implementation — `include/rw/_mutex-pthread.h`:**

```cpp
#include <pthread.h>
```

Sources: [_mutex-pthread.h](../include/rw/_mutex-pthread.h).

### 1.4 Compiler integer types beyond C++03

**Addition — characterized compiler integer types.** `long long` and
its unsigned counterpart extend `numeric_limits`, numeric facets,
stream input/output, and `abs`. The added numeric virtuals enlarge
the facet vtables. The `LONG_LONG` probe determines availability.

**Implementation — `include/loc/_num_get.h`:**

```cpp
// addition: long long
virtual iter_type
do_get (iter_type __begin, iter_type __end, ios_base &__flags,
        _RWSTD_IOSTATE &__err, _RWSTD_LONG_LONG &__val) const {
    return _C_get (__begin, __end, __flags, __err, _C_llong, &__val);
}
```

Sources: [limits](../include/limits),
[cstdlib](../include/ansi/cstdlib),
[_num_get.h](../include/loc/_num_get.h),
[_num_put.h](../include/loc/_num_put.h),
[istream](../include/istream),
[ostream](../include/ostream),
[LONG_LONG.cpp](../etc/config/src/LONG_LONG.cpp).

### 1.5 cv-qualified numeric limits

**Correction — C++03 18.2.1; LWG 559.** cv-qualified forms inherit
the unqualified specialization. C++03 has no corresponding partial
specializations.

**Implementation — `include/limits`:**

```cpp
template <class _TypeT>
struct numeric_limits<const _TypeT>: numeric_limits<_TypeT> { };

template <class _TypeT>
struct numeric_limits<volatile _TypeT>: numeric_limits<_TypeT> { };

template <class _TypeT>
struct numeric_limits<const volatile _TypeT>: numeric_limits<_TypeT> { };
```

Sources: [limits](../include/limits).

### 1.6 Exceptions accept character pointers

**Addition — C++03 19.1, 27.4.2.1.1.** The nine `<stdexcept>` classes
and `ios_base::failure` also accept `const char*`, within the
nonvirtual-member latitude of 17.4.4.4 p2. A string literal needs no
complete `std::string` definition. No public default constructor or
C++11 `error_code` parameter is supplied.

**Implementation — `include/stdexcept`:**

```cpp
explicit logic_error (const string& __str)
    : __rw::__rw_exception (__str) { }

// addition: the character pointer constructor
explicit logic_error (const char *__s)
    : __rw::__rw_exception (__s) { }
```

Sources: [stdexcept](../include/stdexcept),
[_iosfailure.h](../include/rw/_iosfailure.h).

### 1.7 Allocation fallbacks need not remain replaceable

**Conditional limit — C++03 17.4.3.4, 18.4.** A missing runtime
allocation function enables a fallback definition. The source warns
that this restores callability without preserving replaceability.
These fallbacks are inactive in the recorded ordinary GCC/Clang builds.

**Implementation — `src/memory.cpp`:**

```cpp
#ifdef _RWSTD_NO_OPERATOR_NEW_NOTHROW

_RWSTD_EXPORT void*
operator new (size_t __size, const std::nothrow_t&) _NEW_THROWS (())
{
    return malloc (__size);
}

#endif   // _RWSTD_NO_OPERATOR_NEW_NOTHROW
```

Sources: [memory.cpp](../src/memory.cpp).

### 1.8 Type identity depends on the compiler's RTTI names

**Conditional limit — C++03 18.5.1.** Fallback RTTI comparisons use
compiler names. GCC marks translation-unit-local names with `*`,
allowing address comparison. The recorded Clang case lacks that
mark, so distinct same-spelled local types can compare equal; the
compiler's exception matching shares the limitation.

**Implementation — `src/typeinfo.cpp`:**

```cpp
if ('*' == *_C_name && '*' == *rhs._C_name)
    return _C_name < rhs._C_name;

return 0 > strcmp (_C_name, rhs._C_name);
```

Sources: [typeinfo.cpp](../src/typeinfo.cpp),
[18.support.rtti.cpp](../tests/support/18.support.rtti.cpp).

### 1.9 Internal exception-handler replacement

**Internal addition — C++03 17.4.4.8.** Replacing the reserved
`__rw_throw_proc` pointer can suppress a required exception or change
its type. This is a test-support seam, not an application exception
policy. Returning from a failed check can leave execution outside
the checked operation's contract.

**Implementation — `src/exception.cpp` (separate extracts):**

```cpp
_RWSTD_EXPORT void (*__rw_throw_proc)(int, char*) = __rw_throw_exception;
/* ... */
if (!__rw_throw_proc)
    return;
```

Sources: [_error.h](../include/rw/_error.h),
[exception.cpp](../src/exception.cpp).

## 2. Utilities, containers and algorithms

### 2.1 Assignment between different pair specializations

**Addition — C++03 20.2.2; LWG 353.** Assignment accepts a different
`pair` specialization when both member assignments are valid.

**Implementation — `include/rw/_pair.h`:**

```cpp
// lwg issue 353, resolved in C++11 20.3.2, p20-22
template <class _TypeX, class _TypeY>
pair<_TypeT, _TypeU>& operator= (const pair <_TypeX, _TypeY> &__rhs) {
    return first = __rhs.first, second = __rhs.second, *this;
}
```

Sources: [_pair.h](../include/rw/_pair.h).

### 2.2 Container adaptors expose their reference types

**Correction — C++03 23.2.3; LWG 307.** `queue`, `priority_queue`
and `stack` expose the underlying reference types. Element access
uses those types rather than assuming `T&`, permitting proxy references.

**Implementation — `include/stack`:**

```cpp
typedef typename container_type::reference        reference;
typedef typename container_type::const_reference const_reference;
```

**Implementation — `include/stack`:**

```cpp
reference top () {
    return c.back ();
}
```

Sources: [queue](../include/queue),
[stack](../include/stack).

### 2.3 Assignment can reuse existing elements

**Departure — C++03 23.2.1.1, 23.2.4.1.** Range assignment can reuse
existing `vector` and `deque` elements. The resulting sequence is
unchanged, but assignment, construction and destruction counts differ
from the specified erase-and-insert operations.

**Implementation — `include/vector.cc`:**

```cpp
for (iterator __it = begin (); __it != __end; ++__it, ++__first) {
    if (__first == __last) {
        erase (__it, __end);
        return;
    }
    *__it = *__first;
}

insert (__end, __first, __last);
```

Sources: [vector.cc](../include/vector.cc),
[deque.cc](../include/deque.cc).

### 2.4 Sorted associative insertion is not always linear

**Complexity limit — C++03 23.1.2, Table 69.** Only keys strictly
beyond the rightmost key take the constant-time append path. Sorted
interleaved or equivalent keys can require O(N log(size() + N))
comparisons instead of the required linear range insertion. Sorted
construction with equivalent keys can take the same fallback.

**Implementation — `include/rw/_tree.h`:**

```cpp
if (_C_size && _C_cmp (__rmost->_C_key (), _KeyOf ()(__v)))
    _C_insert (0, __rmost, __v);
else
    insert (__v, __dup);
```

Sources: [_tree.h](../include/rw/_tree.h).

### 2.5 Bitset conversion additions

**Corrections/additions — C++03 23.3.5; LWG 186, 396, 434.** `set`
takes `bool`; the string constructor and `to_string` accept digit
characters. Additional `to_string` overloads allow omission of some
or all template arguments.

**Implementation — `include/bitset` (separate extracts):**

```cpp
bitset& set (_RWSTD_SIZE_T, bool = true);
/* ... */
template <class _CharT, class _Traits, class _Allocator>
explicit
bitset (const basic_string<_CharT, _Traits, _Allocator> &__str,
        typename basic_string<_CharT, _Traits,
                               _Allocator>::size_type __pos = 0,
        typename basic_string<_CharT, _Traits,
                               _Allocator>::size_type __n =
                                   _RWSTD_SIZE_MAX,
        _CharT __b0 = '0', _CharT __b1 = '1') {
    _C_from_char (__str.data (), __str.size (),
                  (_Traits*)0, __b0, __b1, __pos, __n,
                  _RWSTD_FUNC ("bitset::bitset (const basic_string&, "
                               "size_type, size_type)"));
}
/* ... */
basic_string<char, char_traits<char>, allocator<char> >
to_string (char __b0 = '0', char __b1 = '1') const {
    return to_string<char, char_traits<char>, allocator<char> >
        (__b0, __b1);
}
```

Sources: [bitset](../include/bitset).

### 2.6 Extraction into an empty bitset

**Correction beyond C++03 — 23.3.5.3 p6.** `bitset<0>` extraction
does not fail merely because it stores no characters. C++03 requires
`failbit` whenever none are stored. Other failures, including a failed
sentry, still apply.

**Implementation — `include/bitset.cc`:**

```cpp
if (_Size && _Size == __bit)
    __err |= __strm.failbit;
else
    __x = __tmp;
```

Sources: [bitset.cc](../include/bitset.cc).

### 2.7 The default shuffle is not uniformly distributed

**Limit — C++03 25.2.11 p1.** The default generator uses 32-bit words
and modulo reduction, which does not guarantee uniform distribution;
ranges above 2^32 cannot receive every index. Each thread starts the
same fixed sequence when thread-local storage is enabled. The overload
with a caller-supplied generator avoids this implementation generator.

**Implementation — `src/random.cpp` (separate extracts):**

```cpp
typedef _RWSTD_UINT32_T __rw_random_t;
/* ... */
if (0 == __rw_inx [0] && 0 == __rw_inx [1])
    __rw_seed (161803398U);

__rw_table [++__rw_inx [0] %= __rw_table_size] -=
    __rw_table [++__rw_inx [1] %= __rw_table_size];

return __rw_table [__rw_inx [0]] % limit;
```

Sources: [random.cpp](../src/random.cpp),
[algorithm.cc](../include/algorithm.cc).

### 2.8 Allocator address bypasses an overloaded address-of operator

**Correction — C++03 20.4.1.1 p1–2; LWG 350.** `address` bypasses
an overloaded `operator&`; the published expression is `&x`.

**Implementation — `include/rw/_allocator.h`:**

```cpp
pointer address (reference __x) const {
    // lwg issue 350
    return reinterpret_cast< pointer >(&reinterpret_cast< char& >(__x));
}
```

Sources: [_allocator.h](../include/rw/_allocator.h).

### 2.9 Set lookup has const and non-const overloads

**Correction — C++03 23.3.3, 23.3.4; LWG 214.** `set` and
`multiset` have const and non-const lookup overloads; const overloads
return const iterators. C++03 prints only const-qualified lookup
members returning `iterator`.

**Implementation — `include/set`:**

```cpp
iterator find (const key_type& __x) {
    return _C_rep.find (__x);
}

const_iterator find (const key_type& __x) const {
    return _C_rep.find (__x);
}
```

Sources: [set](../include/set).

## 3. Locale construction and facet interfaces

### 3.1 Reinstalling the same facet preserves the locale's name

**Departure — C++03 22.1.1.2 p13, 22.1.1.3 p4.** Reinstalling the
same facet object produces a named copy; `combine` can reach the
same shortcut. C++03 requires the result to have no name.

**Implementation — `include/loc/_locale.h`:**

```cpp
if (__rw::__rw_get_facet (__rhs, (_Facet*)0) == __facet)
    __facet = 0;

*this = locale (*__rhs._C_body, __facet);
```

Sources: [_locale.h](../include/loc/_locale.h).

### 3.2 `has_facet` lacks its exception specification

**Departure — C++03 22.1, 22.1.2.** `has_facet` lacks the required
`throw()`. Standard-facet lookup reads a slot; first lookup of a
program-defined facet can initialize an id under a guard whose lock
failure throws `runtime_error`.

**Implementation — `include/loc/_locale.h`:**

```cpp
template <class _Facet>
inline bool
has_facet (const locale &__loc)
{
    // Facet could be a const SomeFacet; strip the const qualifier
    const __rw::__rw_facet* const __pfacet =
        __rw::__rw_get_facet (__loc, (_Facet*)0);

    return 0 != __pfacet;
}
```

Sources: [_locale.h](../include/loc/_locale.h),
[_mutex.h](../include/rw/_mutex.h).

### 3.3 Facet lookup checks the dynamic type

**Defined behavior beyond ordinary lookup — C++03 22.1.2.** Dynamic
checking rejects a derived facet request when only its base object
is installed. For example, requesting `collate_byname<char>` from the
classic locale throws `bad_cast`; a shared id alone is insufficient.

**Implementation — `include/loc/_locale.h`:**

```cpp
template <class _Facet>
inline const __rw_facet*
__rw_get_facet (const std::locale &__loc, const _Facet*)
{
    const __rw_facet* const __pfacet =
        __rw_get_facet_by_id (__loc, _Facet::id);

    return dynamic_cast< const _Facet* >(__pfacet);
}
```

Sources: [_locale.h](../include/loc/_locale.h).

### 3.4 Invalid categories are diagnosed

**Defined behavior outside the precondition — C++03 22.1.1.1.1 p2.**
An invalid category throws `runtime_error`. The name-and-category
constructor diagnoses the category before the name. Valid categories
and C `LC_` constants remain the required input domain.

**Implementation — `src/locale_combine.cpp`:**

```cpp
_RWSTD_REQUIRES (__rw::__rw_locale::_C_check_category (
                     __rw::__rw_locale::_C_arg2category (cat)),
                 (_RWSTD_ERROR_LOCALE_BAD_CAT,
                  _RWSTD_FUNC ("locale::locale (const locale&, "
                               "const char*, category)"), cat));
```

Sources: [locale_combine.cpp](../src/locale_combine.cpp).

### 3.5 `LC_CTYPE` equal to zero selects no category

**Departure — C++03 22.1.1.1.1 p1–2.** When `LC_CTYPE` is zero,
it selects no facets: the implementation gives zero the meaning of
`locale::none`. C++03 also requires acceptance of `LC_CTYPE`. Use
`locale::ctype` to select that category without the representation collision.

**Implementation — `src/locale_body.h`:**

```cpp
static int _C_arg2category (int __cat) _THROWS (()) {
    return 0 == __cat ? int (__rw_cat_none) : _C_LC2category (__cat);
}
```

Sources: [locale_body.h](../src/locale_body.h).

### 3.6 The facet and id types are aliases

**Representation departure — C++03 22.1.1.** The synopsis's nested
classes are aliases of implementation classes. Ordinary use retains
the public spelling; the difference is type identity and reserved
members, not an additional application interface.

**Implementation — `include/loc/_locale.h` (separate extracts):**

```cpp
typedef __rw::__rw_facet facet;
/* ... */
typedef __rw::__rw_facet_id id;
```

Sources: [_locale.h](../include/loc/_locale.h).

### 3.7 Primary character and facet templates

**Addition with limits — C++03 21.1, 22.1.1.1.1.** Definitions outside
the required specializations do not promise arbitrary-character locale
support.

| template | behavior outside the required specializations |
|---|---|
| `char_traits<C>` | Supplies generic character operations. |
| `ctype<C>` and `codecvt<I,E,S>` | Supply degenerate primary-template behavior that permits some nonstandard character streams to instantiate. |
| `collate<C>` | Declares its virtuals without providing their definitions; use can fail at link time. |
| `numpunct<C>` and `moneypunct<C,I>` | Reach an unsupported punctuation stub; debug builds assert and release builds do not provide a usable facet. |

Sources: [_traits.h](../include/rw/_traits.h),
[_ctype.h](../include/loc/_ctype.h),
[_codecvt.h](../include/loc/_codecvt.h),
[_collate.h](../include/loc/_collate.h),
[_punct.h](../include/loc/_punct.h).

## 4. Character conversion and collation

### 4.1 Codecvt names can denote encodings rather than locales

**Addition/departure — C++03 22.1.1.1.2 p4.** The wide byname
converter accepts encoding names independently of `locale(name)`:
`UTF-8` is strict, `utf-8` relaxed; `ISO-2022-JP`, `ISO-2022-JP-2`
and the documented `@UCS` modifier are also recognized. C++03
requires byname semantics equivalent to the same named locale.

UTF-8 uses the built-in converter, not a database. UTF-16,
ISO-2022-KR and ISO-2022-CN are not recognized. A database-backed
converter remains limited to its charmap's repertoire.

**Implementation — `src/wcodecvt.cpp`:**

```cpp
const bool utf8_low = !strcmp (name, "utf-8");
const bool utf8_cap = !utf8_low && !strcmp (name, "UTF-8");

if (utf8_low || utf8_cap) {
    _C_flags |= __rw_utf8;

    if (utf8_cap)
        _C_flags |= __rw_strict;
}
```

Sources: [wcodecvt.cpp](../src/wcodecvt.cpp),
[iso2022.cpp](../src/iso2022.cpp).

### 4.2 Wide `length` counts complete converted characters

**Correction — C++03 22.2.1.5.2 p10; LWG 305.** Wide byname
`length` returns the external bytes covering at most `max` complete
internal characters. The published minimum of `max` and input length
is retained only where byte counting has that meaning. The source
states the corrected boundary explicitly:

**Implementation — `src/wcodecvt.cpp`:**

```cpp
// -10- Returns: (from_next-from) where from_next is the largest value
//      in the range [from,from_end] such that the sequence of values
//      in the range [from,from_next) represents max or fewer valid
//      complete characters of type internT. The instantiation
//      codecvt<char, char, mbstate_t> returns the lesser of max
//      and (from_end-from).
```

Sources: [wcodecvt.cpp](../src/wcodecvt.cpp).

### 4.3 Classic wide output truncates the character

**Limit — C++03 22.2.1.5.2 p2.** Classic wide output truncates to
`unsigned char` without rejecting an unrepresentable character.
With eight-bit bytes, U+0100 becomes 00 and U+20AC becomes AC;
C++03 requires conversion to stop at an unconvertible character.

**Implementation — `src/wcodecvt.cpp`:**

```cpp
// copy internal sequence to external
for (; from_next != from_end && to_next != to_end; ++from_next, ++to_next)
    // prevent conversion problems due to char signedness
    *to_next = static_cast< unsigned char >(*from_next);
```

The library's own paths additionally assert on invalid conversion state
in debug builds and return an error otherwise (`length` returns zero).
This is outside C++03's valid-state precondition. The C-library
fallback gives no such guarantee for arbitrary state bytes.

Sources: [wcodecvt.cpp](../src/wcodecvt.cpp).

### 4.4 Narrow classic collation orders unsigned bytes

**Departure/correction on signed-char targets — C++03 22.2.4.1.2 p1,
21.1.3.1 p6.** Classic `collate<char>` uses `memcmp`;
`char_traits<char>::lt` compares unsigned bytes (LWG 467). Both differ
from the specified built-in `<` when plain `char` is signed.

**Implementation — `src/collate.cpp`:**

```cpp
const int cmp = memcmp (__lo1, __lo2, __len1 < __len2 ? __len1 : __len2);
```

**Implementation — `include/rw/_traits.h`:**

```cpp
static bool lt (const char_type& __c1, const char_type& __c2) {
    // lwg issue 467: cast arguments to unsigned char
    // to get the same result as memcmp(&c1, &c2) < 0
    return   static_cast< unsigned char >(__c1)
           < static_cast< unsigned char >(__c2);
}
```

Sources: [collate.cpp](../src/collate.cpp),
[_traits.h](../include/rw/_traits.h).

### 4.5 Invalid message catalog handles

**Defined behavior outside the precondition — C++03 22.2.7.1.2.**
`get` returns the default string for an invalid catalog; `close` throws
`invalid_argument`. The standard requires a valid, still-open handle.

**Implementation — `src/messages.cpp`:**

```cpp
_RWSTD_REQUIRES (cat_closed, (_RWSTD_ERROR_INVALID_ARGUMENT,
                              _RWSTD_FUNC ("__rw_cat_close (int cat)")));
```

Sources: [_messages.cc](../include/loc/_messages.cc),
[messages.cpp](../src/messages.cpp).

## 5. Numeric and monetary conversion

### 5.1 Numeric formatting follows selected later rules

**Selected corrections — C++03 22.2.2.**

| kind | interface and difference from C++03 | source |
|---|---|---|
| Correction | Floating output is grouped. C++03 22.2.2.2.2 p16 limits separator insertion to integral types; the implementation groups the integral part of floating output too, as later wording does. | [num_put.cpp](../src/num_put.cpp) |
| Correction | Precision zero is supplied to the conversion even without `fixed`. C++03 22.2.2.2.2 p11 supplies it only under `fixed` or when positive. General formatting of 1234.5 at precision zero therefore uses `%.0g`. | [punct.cpp](../src/punct.cpp), `__rw_get_stdio_fmat` |
| Correction | Hexadecimal input accepts `0x` and `0X`. The C++03 22.2.2.1.2 p8 atom string omits `x` and `X`; the implementation accepts them for hexadecimal, autodetected integer, and pointer input. | [_num_get.cc](../include/loc/_num_get.cc) |

**Implementation — `src/punct.cpp`:**

```cpp
// follows resolution of lwg issue 231
if (0 <= prec) {

    // 7.19.6.1, p5 of C99 specifies that, when given using the
    // asterisk, negative precision is treated the same as if
    // it were omitted; treat negative precision the same here
    pbuf += sprintf (pbuf, ".%ld", long (prec));
}
```

### 5.2 Failed numeric extraction can store a value

**Correction/departure — C++03 22.2.2.1.2 p1.** Failure need not
preserve the destination. Integer overflow stores a bound; floating
overflow stores signed infinity where available. Both set `failbit`.
A grouping mismatch stores the value before setting `failbit`.

**Implementation — `include/loc/_num_get.h`:**

```cpp
if (__lval < __shrt_min) {
    __err |= __rw::__rw_failbit;
    return short (_RWSTD_SHRT_MIN);
}
else if (__lval > __shrt_max) {
    __err |= __rw::__rw_failbit;
    return short (_RWSTD_SHRT_MAX);
}
```

Sources: [_num_get.h](../include/loc/_num_get.h),
[num_get.cpp](../src/num_get.cpp).

### 5.3 Narrow signed integer extraction accepts unsigned hex/oct ranges

**Departure in the correction of C++03 27.6.1.2.2.** `short` and
`int` extraction passes through `long`. Nonnegative hex/oct input
uses the unsigned destination bound; decimal and autodetected input
use the signed bound. Thus hexadecimal `ffff` can become -1 in a
16-bit `short` without failure. Exceeding the selected bound sets
`failbit` and stores the signed limit.

**Implementation — `include/loc/_num_get.h`:**

```cpp
if (   __lval < 0
    || (__rw::__rw_hex != __base && __rw::__rw_oct != __base)) {
    // a negative value, and any value under dec or an empty
    // basefield, overflows outside the signed range
    __shrt_max = long (_RWSTD_SHRT_MAX);
    __shrt_min = long (_RWSTD_SHRT_MIN);
}
else {
    // departure: a non-negative value under hex or oct overflows outside
    // the unsigned range, the inverse of the inserter (lwg issue 117)
    __shrt_max = long (_RWSTD_USHRT_MAX);
    __shrt_min = long (_RWSTD_USHRT_MIN);
}
```

Sources: [_num_get.h](../include/loc/_num_get.h).

### 5.4 Monetary extraction and error state

**Departures and a wording conflict — C++03 22.2, 22.2.6.1.2.**

| kind | behavior | C++03 reference |
|---|---|---|
| Departure | A grouping mismatch can store `units` or `digits` before setting `failbit`. | 22.2.6.1.2 p1 says not to change the destination on invalid input. |
| Departure | Successful extraction that reaches the end adds `eofbit`. | 22.2.6.1.2 p1 says a valid sequence does not change `err`. |
| Conflicting wording resolved locally | `money_get` ORs its result into the incoming `err`, preserving existing bits. | Its own 22.2.6.1.2 p1 prescribes OR, while the general 22.2 p2 says the incoming value is ignored. |

**Implementation — `include/loc/_money_get.cc`:**

```cpp
if (__it == __end)
    __ebits |= __rw::__rw_eofbit;

__err |= __ebits;
```

Sources: [_money_get.cc](../include/loc/_money_get.cc).

### 5.5 Monetary floating input is rounded to integral units

**Correction — C++03 22.2.6.2.2 p1.** Floating monetary units are
rounded using `%.0Lf`, as in C++11, rather than the published
`%.01f`. The scaled-format path requests zero precision before
applying the monetary pattern; rounding follows the C conversion.

**Implementation — `src/num_put.cpp`:**

```cpp
fpr = prec < 0 && flags & _RWSTD_IOS_SCALED ? 0 : prec;
fmt = __rw_get_stdio_fmat (fmtbuf, type & ~__rw_facet::_C_ptr,
                           flags, fpr);
```

Sources: [_money_put.cc](../include/loc/_money_put.cc),
[num_put.cpp](../src/num_put.cpp).

### 5.6 Monetary groups larger than one byte can be misformatted

**Limit — C++03 22.2.3.1.2 p3 and monetary digit grammar.** The
string overload stores each calculated group length in one byte.
An unlimited group after a bounded group can exceed 255 digits:
256 becomes zero, 300 becomes 44, disrupting separator placement.
Growing the storage buffer does not widen these counts.

**Implementation — `src/num_put.cpp`:**

```cpp
if (pd == *pbuf + len) {
    // append the size of the last group, set `len', and break
    *ps++ = char (pd - last);
    len   = ps - *pbuf;
    break;
}
```

Sources: [num_put.cpp](../src/num_put.cpp),
[_money_put.cc](../include/loc/_money_put.cc).

### 5.7 Locale data that cannot be represented by one separator character

**Locale mapping policy — C++03 22.2.3.1.2, 22.2.6.3.2.** Each
separator must fit one `char_type`.

| source data | narrow facet | wide facet |
|---|---|---|
| Multibyte whitespace separator | Ordinary space | Original wide character |
| Other separator not representable in one byte | Classic `.` or `,` | Original wide character |
| Empty thousands separator with nonempty grouping | Empty grouping; zero separator | Empty grouping; zero separator |

The empty-separator rule prevents embedded zero characters in output.
These policies map locale data to the existing interface; they do not
add multicharacter separators.

Sources: [punct.cpp](../src/punct.cpp),
[wnumeric.cpp](../util/localedef/wnumeric.cpp).

## 6. Date and time extensions

### 6.1 Format-driven `time_get`

**Addition — C++03 22.2.5.1; C++11 22.4.5.1.1–2.** The
format-driven `get` overloads and virtual `do_get` extend C++03.
The older named members still use the locale's date/time formats.

**Implementation — `include/loc/_time_get.h`:**

```cpp
iter_type
get (iter_type, iter_type, ios_base&, _RWSTD_IOSTATE&, tm*,
     const char_type*, const char_type*) const;
```

**Implementation — `include/loc/_time_get.h`:**

```cpp
iter_type
get (iter_type __it, iter_type __end, ios_base &__flags,
     _RWSTD_IOSTATE &__err, tm *__time,
     char __fmt, char __modifier = '\0') const {
    return do_get (__it, __end, __flags, __err, __time, __fmt, __modifier);
}
```

Each `do_get` updates the supplied `tm`; no hidden parse state survives
between calls. Existing century, hour and era fields can affect later
directives. Week-number parsing does not derive the remaining date.

Sources: [_time_get.h](../include/loc/_time_get.h),
[_time_get.cc](../include/loc/_time_get.cc).

### 6.2 Additional directives and argument forms

**Additions — C++03 22.2.5.** C99/POSIX directives, `%k`, `%l`,
`%OC` and `%Op` extend the C90 basis. The added reader recognizes
`%Z` and `%z`.

| added form | effect |
|---|---|
| Null `tm*` to the format-driven reader | Parses without storing the result. |
| Null pattern-end pointer to `time_put::put` | Treats the pattern as a zero-terminated string. |
| Null `tm*` to `time_put::do_put` | For the supported composite directives, returns the locale's format text rather than formatting a date. |
| Width/precision in a locale's format | Numeric directives accept the implementation's width/precision syntax. Each quantity is bounded at 64. |

**Implementation — `include/loc/_time_get.cc`:**

```cpp
tm __tmp = __tmb ? *__tmb : tm ();
```

**Implementation — `include/loc/_time_put.cc`:**

```cpp
if (!__end)
    __end = __pat + char_traits<char_type>::length (__pat);
```

Sources: [_time_get.cc](../include/loc/_time_get.cc),
[_time_put.cc](../include/loc/_time_put.cc),
[time_put.cpp](../src/time_put.cpp).

### 6.3 Rules within the added format interface

**Rules of the added format interface.** These define the extension;
C++03 has no format-driven `get` to constrain them.

| case | behavior |
|---|---|
| Signed and extended years | `%C`, `%y` and `%Y` accept a sign within the input width. Output centuries are not reduced modulo 100. The output pair for year -543 is century -5 and year 43. Years -1 through -99 do not all round-trip through the combined `%C%y` spelling. |
| Era mismatch | If the locale has era records, a failed era match does not fall back to the ordinary century/year conversion. The era failure reports `eofbit` according to the selected C++11 wording. |
| Era context | `%Ey` uses the era containing the date already in `tm`; a zero-initialized `tm` denotes 1900, not an absence of era context. |
| Era year width | `%Ey` reads at most four unsigned digits. Records with the same era name form one era span for bounds checking. |
| Alternative numerals | `%O` accepts a locale's alternative symbol where one exists. Plain digits are accepted beyond the symbol table, with the special zero case for an empty first symbol. |
| Empty AM/PM names | An empty AM name matches immediately. A locale that outputs indistinguishable morning and afternoon text cannot recover the missing distinction on input. |

Sources: [_time_get.cc](../include/loc/_time_get.cc),
[_punct.cc](../include/loc/_punct.cc),
[era.cpp](../src/era.cpp),
[time_put.cpp](../src/time_put.cpp).

## 7. Numerics and streams

### 7.1 Valarray proxy and access corrections

**Corrections — C++03 26.3; LWG 123, 253, 389.**

| correction | difference from C++03 | source |
|---|---|---|
| Const element access | `const valarray<T>::operator[]` returns `const T&`, not the value `T` required by 26.3.2.3. A caller can take the address of the stored element. The source identifies LWG 389. | [valarray](../include/valarray) |
| Proxy copy construction | `slice_array`, `gslice_array`, `mask_array` and `indirect_array` have public copy constructors, where C++03's corresponding synopses provide no public constructors. This enables ordinary materialization of the proxy; the source identifies LWG 253. Copy assignment remains private. | [valarray](../include/valarray) |
| Const fill assignment | The four proxies' assignment from an element value is `const`, unlike the declarations in 26.3.5.4, 26.3.7.4, 26.3.8.4 and 26.3.9.4. The source identifies LWG 123. | [valarray](../include/valarray) |

**Implementation — `include/valarray`:**

```cpp
const value_type& operator[] (_RWSTD_SIZE_T __i) const {
    _RWSTD_ASSERT (__i < size ());
    return _C_array[__i];
}
```

**Implementation — `include/valarray` (separate extracts):**

```cpp
slice_array (const slice_array &__rhs)
    : _C_array(__rhs._C_get_storage()),
      _C_slice(__rhs._C_get_slice())
    { }
/* ... */
void operator= (const value_type&) const;
```

### 7.2 Stream truth conversion

**Correction — C++03 27.4.4.3; LWG 468.** A private member-pointer
conversion replaces `operator void*`. Boolean tests work; implicit
initialization of a `void*` does not. This is not C++11's explicit
`operator bool`.

**Implementation — `include/rw/_basic_ios.h` (separate extracts):**

```cpp
struct _C_uniq_type { int _C_foo;   /* never used */ };
typedef int _C_uniq_type::*_C_uniq_ptr;
/* ... */
operator _C_uniq_ptr () const {
    return fail () ? _C_uniq_ptr (0) : &_C_uniq_type::_C_foo;
}
```

Sources: [_basic_ios.h](../include/rw/_basic_ios.h).

### 7.3 Stream-buffer pointer increments use `streamsize`

**Signature departure — C++03 27.5.2.3.1–2.** Both `gbump` and
`pbump` take `streamsize` instead of `int`. A wider `streamsize`
permits advances beyond `INT_MAX`; exact pointer-to-member types differ.

**Implementation — `include/streambuf`:**

```cpp
void gbump (streamsize __n) {
    _RWSTD_ASSERT (_C_gptr != 0 || !__n);
    _C_gptr += __n;
    _RWSTD_ASSERT (_C_is_valid ());
}
```

**Implementation — `include/streambuf`:**

```cpp
void pbump (streamsize __n) {
    _RWSTD_ASSERT (_C_pptr != 0 || !__n);
    _C_pptr += __n;
    _RWSTD_ASSERT (_C_is_valid ());
}
```

Sources: [streambuf](../include/streambuf).

### 7.4 Extra nonvirtual construction interfaces

**Additions within C++03 17.4.4.4 p2.** A derived stream buffer can
select its direction at construction. `fpos` exposes `state_type` and
accepts a state when constructed. The C++03 call forms remain valid.

**Implementation — `include/streambuf`:**

```cpp
basic_streambuf (ios_base::openmode = ios_base::in | ios_base::out)
    _THROWS (());
```

**Implementation — `include/rw/_traits.h`:**

```cpp
typedef _StateT state_type;

fpos (_RWSTD_STREAMOFF __off = 0,
      const state_type &__state = state_type ())
    : _C_pos (__off),
      _C_state (__state)
    { }
```

Sources: [streambuf](../include/streambuf),
[_traits.h](../include/rw/_traits.h).

### 7.5 Additional stream-buffer virtual overrides

**Departure — C++03 27.8.1.1, 27.7.1, 17.4.4.4 p2.** File and
string buffers override `xsputn`; string buffers also override
`showmanyc`. The published synopses omit these virtual overrides.
Bulk output can bypass a further-derived `overflow`; string-buffer
availability can include output beyond the current get-area end.

**Implementation — `include/fstream`:**

```cpp
// departure: xsputn overridden for speed
virtual _RWSTD_STREAMSIZE
xsputn (const char_type*, _RWSTD_STREAMSIZE);
```

**Implementation — `include/sstream`:**

```cpp
virtual streamsize xsputn (const char_type*, streamsize);

virtual streamsize showmanyc ();
```

Sources: [fstream](../include/fstream),
[fstream.cc](../include/fstream.cc),
[sstream](../include/sstream),
[sstream.cc](../include/sstream.cc).

### 7.6 String-buffer append positioning

**Chosen append semantics — C++03 Table 86.** Under `app`, an output
seek within the valid range leaves the put pointer at the end and
returns that position. For `abc`, a seek to zero returns 3; writing
`x` yields `abcx`. This realizes append without a callback on each
`sputc`, rather than retaining the requested position until a later write.

**Implementation — `include/sstream.cc`:**

```cpp
if (this->_C_state & ios_base::app) {
    // app keeps the put pointer at the end (see _C_str)
    __newoff = __cur;
}
else {
    // bump pptr up (or down) to the new position
    this->pbump (__newoff - __cur);
}
```

Initial positioning under `app` also differs from the later
string-buffer rule that singles out `ate` alone.

Sources: [sstream.cc](../include/sstream.cc).

### 7.7 Overlapping string-buffer bulk output

**Limit — C++03 27.5.2.4.5 p1.** A source starting before `pptr()`
and extending across the destination does not have guaranteed
repeated-`sputc` semantics: standard character traits use
`memcpy`/`wmemcpy`, which do not support overlap. Derived classes can
form such a source. A source ending at or before the put position
is handled, including across reallocation.

**Implementation — `include/sstream.cc`:**

```cpp
traits_type::copy (this->pptr (), __s, __n);

this->pbump (__n);
```

Sources: [sstream.cc](../include/sstream.cc),
[_traits.h](../include/rw/_traits.h).

### 7.8 Tied-stream cycles are not recursively flushed

**Departure/defined handling — C++03 27.6.1.1.2, 27.6.2.3.** Tie
cycles and shared buffers suppress the tie flush; an acyclic chain
is flushed. C++03 requires the flush without a cycle precondition;
later wording forbids cycles.

**Implementation — `include/ostream`:**

```cpp
if (__p0 == __p1 || __p0->rdbuf () == __p1->rdbuf ()) {
    __tie = 0;
    break;
}
```

**Correction — C++03 27.6.2.6 p7; LWG 581.** `flush` constructs a
sentry, introducing state and tie checks. The published wording says
it does not behave as an unformatted output function.

**Implementation — `include/ostream.cc`:**

```cpp
const sentry __opfx (*this);
```

Sources: [ostream](../include/ostream),
[ostream.cc](../include/ostream.cc).

### 7.9 File conversion must make progress

**Departure — C++03 27.8.1.4 p8.** Conversion uses a fixed
512-byte buffer. No-input/no-output progress fails the write under
both `ok` and `partial`; C++03 prescribes retrying and, for the
`ok` case, increasing the buffer. A custom facet requiring a larger
buffer can fail. Converted output is written; pending characters remain.

**Implementation — `include/fstream.cc` (separate extracts):**

```cpp
char        __xbuf [_RWSTD_DEFAULT_BUFSIZE];
char* const __xbuf_end = __xbuf + sizeof __xbuf;
/* ... */
if (__from_next == __first && __to_next == __xbuf)
    return __first;
```

Sources: [fstream.cc](../include/fstream.cc).

### 7.10 Additional file-open modes

**Correction — C++03 27.8.1.3, Table 92; LWG 596.** `app` and
`in | app`, optionally with `binary`, add the append modes `a` and
`a+` absent from Table 92. This does not restore the removed
descriptor, `FILE*`, `nocreate` or `noreplace` interfaces.

**Correction — C++03 27.8.1.2 p3; LWG 622.** File-buffer destruction
catches `close` exceptions. Call `close` explicitly to observe failure.

**Implementation — `include/fstream`:**

```cpp
try {
    close ();
}
catch (...) {
    // LWG issue 622: swallow all exceptions
}
```

Sources: [file.cpp](../src/file.cpp),
[fstream](../include/fstream).

### 7.11 Standard-stream storage and hidden inline definitions

**Implementation departure — C++03 3.5 p10.** Standard stream symbols
are defined as aligned storage and constructed in place; `<iostream>`
declares them with their stream types. The differing declaration types
permit stream lifetimes to extend past other static destructors.

**Implementation — `src/iostream.cpp`:**

```cpp
_RWSTD_EXPORT __rw::__rw_aligned_buffer<stream> name;                     \
```

**Implementation departure — C++03 7.1.2 p4.** Shared builds can have
separate hidden copies of externally linked inline functions, despite
the same-address requirement. The existing export analysis finds no
library interface exposing these addresses for comparison.

**Implementation — `etc/config/gcc.config`:**

```make
VISFLAGS = -fvisibility=hidden -fvisibility-inlines-hidden
```

Sources: [iostream.cpp](../src/iostream.cpp),
[gcc.config](../etc/config/gcc.config).

## 8. Open classifications

These cases have an unresolved classification. The behavior is recorded
without treating a permitted choice or conflicting wording as a
confirmed conformance defect.

| question | current behavior and boundary |
|---|---|
| Facet-result caching | Specialized `ctype` caches single-character narrow/widen results, and narrow `codecvt` caches `always_noconv`. Individual forwarding paragraphs name virtual calls, but C++03 22.1.1 p6 expressly allows facet results to be cached and reused, and p7 requires stable results within certain operations. Whether a direct call on a standalone facet exposes a stronger obligation remains to be settled. Sources: [_ctype.h](../include/loc/_ctype.h), [_codecvt.h](../include/loc/_codecvt.h). |
| `unique` predicate order | `list::unique` passes the earlier element first; `unique` uses both argument orders along its search/copy paths. C++03 23.2.2.4 p19 and 25.2.8 p1 spell the later element first. The distinction needs an admissible order-sensitive predicate or observable call trace; later equivalence-relation requirements must not be assumed to resolve C++03 silently. Sources: [list.cc](../include/list.cc), [algorithm.cc](../include/algorithm.cc). |
| Pair ordering through `less` | `pair::operator<` uses `std::less` for its members, whereas C++03 20.2.2 p6 spells `operator<` expressions. The source cites LWG 348. Pointer ordering and the requirements on a valid user specialization of `less` must be considered before claiming an observable violation. Source: [_pair.h](../include/rw/_pair.h). |
| Mixed-locale names and C state | `locale::global` makes the `setlocale` call required by C++03 22.1.1.5 p2, but the host can reject a composite name containing only the six C++ categories, leaving the C locale unchanged. This is a portability limit; it is not evidence that the required call is absent. Source: [locale_global.cpp](../src/locale_global.cpp). |

The full locale explanations remain in
[the locale reference](notes/ref-locale.md). They are supporting
material, not a second authoritative list of departures.
