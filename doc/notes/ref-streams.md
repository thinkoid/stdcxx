# Inside the iostreams: `basic_streambuf`, `ios_base`, and `basic_filebuf`

## 0. tl;dr

The iostreams hierarchy splits into three cooperating layers, each
structured to keep common operations inline and untemplated work in
the compiled library:

1. **`basic_streambuf`** ([include/streambuf](../../include/streambuf),
   [include/streambuf.cc](../../include/streambuf.cc)) owns six
   character pointers (get area `eback`/`gptr`/`egptr` and put area
   `pbase`/`pptr`/`epptr`), a shared backing-buffer pointer/size, a
   packed state bitmask carrying `openmode` plus internal flags, a
   `locale`, and a private mutex (zero-sized in single-threaded
   builds). Fast paths (`sgetc`, `sbumpc`, `sputc`, `sputbackc`)
   advance pointers inline and call virtuals (`underflow`, `uflow`,
   `overflow`, `pbackfail`) only when an area is exhausted or gated
   off by its mode bits.
2. **`ios_base`** ([include/rw/_iosbase.h](../../include/rw/_iosbase.h),
   [src/ios.cpp](../../src/ios.cpp), [src/iostore.cpp](../../src/iostore.cpp))
   holds the non-templated stream state — including a type-erased
   `void* _C_rdbuf` so `clear`/`setstate`/`exceptions` live out of
   line — and pushes rarely used data (`tie()`, `iword()`, `pword()`,
   and callbacks) into a lazily allocated POD `_C_usr_data` block.
   User streams start unlocked (`_C_nolock = 1`); `ios_base::Init`
   constructs the eight standard streams in static aligned storage
   with `_C_nolock = 0` and `_C_sync = 1`.
3. **`basic_filebuf`** ([include/fstream](../../include/fstream),
   [include/fstream.cc](../../include/fstream.cc),
   [src/file.cpp](../../src/file.cpp)) maps onto **raw POSIX file
   descriptors** by default on Linux — encoding `fd` into `void*
   _C_file` as `fd + 1` so `STDIN_FILENO` (`0`) stays distinct from a
   closed null pointer — while retaining a `FILE*` path gated by
   `_RWSTD_IOS_STDIO`. Code conversion runs in 512-byte stack buffers
   (64 bytes for `unshift`) with no heap allocation during I/O, and
   `xsputn` bypasses the internal buffer on large writes.

This note follows the shape of [ref-string-replace.md](ref-string-replace.md):
a walk through the machinery for a reader meeting the classes for the
first time.

## 1. `basic_streambuf`: the buffering contract

### 1.1 Object layout and state bits

`basic_streambuf<_CharT, _Traits>` inherits privately from
`__rw::__rw_synchronized` ([include/rw/_mutex.h](../../include/rw/_mutex.h)).
In reentrant builds (`_RWSTD_REENTRANT`) that base supplies a
per-object `__rw_mutex _C_mutex`; in non-reentrant builds `_C_mutex`
is `static` and occupies no space in the object. `basic_ios`,
`basic_istream`, and `basic_ostream` are friends so sentries can lock
`_C_mutex` directly and streams can read `_C_getloc ()` without
copying the `locale`.

| member | visibility | role |
|---|---|---|
| `_C_buffer`, `_C_bufsize` | protected | base pointer and length of the backing character buffer (`0` initially), shared with derived buffers |
| `_C_state` | protected | packed `int`: low 12 bits hold `ios_base::openmode`; upper bits hold internal state flags |
| `_C_eback`, `_C_gptr`, `_C_egptr` | private | get area: start (putback floor), current read position, end |
| `_C_pbase`, `_C_pptr`, `_C_epptr` | private | put area: start, current write position, end |
| `_C_locale` | private | imbued `locale` (`pubimbue` calls virtual `imbue` *before* replacing `_C_locale`) |

The upper bits of `_C_state` encode derived-class state without
adding fields to every buffer:

| bit | value | meaning |
|---|---|---|
| `_C_stdio` | `0x100` | `_C_file` holds a C `FILE*` rather than an encoded POSIX fd |
| `_C_allocated` | `0x01000` | buffer is library-owned (`_C_own_buf ()` is a getter/setter on this bit) |
| `_C_out_mode` | `0x02000` | last operation on the buffer was output (`_C_out_last ()`) |
| `_C_unbuffered` | `0x04000` | unbuffered output mode (`_C_is_unbuffered ()`) |
| `_C_frozen`, `_C_constant`, `_C_dynamic` | `0x08000`..`0x20000` | `strstreambuf` state |

The protected constructor takes an optional `ios_base::openmode`
defaulting to `in | out` (an implementation addition documented in
[manual.md](../manual.md)): `basic_filebuf` and `basic_stringbuf`
pass their actual direction bits through it so `_C_is_in ()` and
`_C_is_out ()` gate the inline paths directly. `gbump` and `pbump`
take `streamsize` rather than `int` (LWG 255).

Every member asserts `_C_is_valid ()` in debug builds: each triple of
pointers must be either all null or monotonically ordered
(`eback <= gptr <= egptr`, `pbase <= pptr <= epptr`).

### 1.2 Fast paths and virtual fallbacks

| operation | inline fast path | virtual fallback |
|---|---|---|
| `in_avail ()` | `egptr () - gptr ()` when `gptr () < egptr ()` | `showmanyc ()` (default `0`) |
| `sgetc ()` | `*gptr ()` when `gptr () < egptr ()` | `underflow ()` (default `eof ()`) |
| `sbumpc ()` | `*_C_gptr++` when `_C_is_in () && gptr () < egptr ()` | `uflow ()` |
| `sputbackc (c)` | `*--_C_gptr` when `_C_putback_avail () && eq (gptr ()[-1], c)` | `pbackfail (c)` (default `eof ()`) |
| `sungetc ()` | `*--_C_gptr` when `gptr () > eback ()` | `pbackfail ()` |
| `sputc (ch)` | `*_C_pptr++ = ch` when `_C_write_avail () > 0` | `overflow (ch)` (default `eof ()`) |

Two subtleties live in the out-of-line base implementations in
[include/streambuf.cc](../../include/streambuf.cc):

- **`uflow ()`** calls `underflow ()` and increments `_C_gptr` only if
  `_C_gptr < _C_egptr`, supporting unbuffered derived buffers that
  return a character without setting get-area pointers.
- **`xsgetn (buf, n)`** saves the return value of `underflow ()`
  separately from `egptr () - gptr ()`: `basic_filebuf::underflow` can
  convert a valid prefix into the get area and still return `eof ()`
  on a `codecvt` error, and an unbuffered buffer can return a valid
  character with `navail == 0`.
- **`xsputn (buf, n)`** copies chunks into `[pptr (), epptr ())` via
  `traits_type::copy` and calls `overflow` for the character that
  fills the buffer. Both `basic_filebuf` and `basic_stringbuf`
  override `xsputn` for bulk throughput without calling `overflow`
  ([manual.md](../manual.md) 7.5).

## 2. `ios_base` and `basic_ios`: storage and lifecycle

### 2.1 Non-templated state and locking

`ios_base` inherits privately from `__rw::__rw_synchronized` and keeps
every format and status field in plain, non-templated storage
([include/rw/_iosbase.h](../../include/rw/_iosbase.h),
[src/ios.cpp](../../src/ios.cpp)):

- `void* _C_rdbuf` — type-erased `basic_streambuf*`, allowing
  `clear`, `setstate`, `exceptions`, and `rdbuf(sb)` in `basic_ios`
  to funnel through one non-templated `ios_base::_C_set (state,
  except, rdbuf)` in `src/ios.cpp`. Internal high bits on `iostate`
  (`_RWSTD_IOS_NOTHROW`, `_RWSTD_IOS_RETHROW`, `_RWSTD_IOS_LOCKED`)
  tell `_C_set` whether to suppress throws, rethrow an active
  exception, or skip re-locking `_C_mutex`.
- `_C_prec` (default `6`), `_C_wide` (default `0`), `_C_fmtfl`
  (default `skipws | dec`), `_C_state`, `_C_except`, `_C_loc`.
- `unsigned char _C_nolock` — non-zero disables locking on both the
  stream and its buffer. `ios_base::_C_init` sets `_C_nolock = 1` for
  every user stream; `ios_base::Init::_C_init` sets `_C_nolock = 0`
  on the eight standard streams. (`nolock`/`nolockbuf` format flags
  were removed in `1803887b`.)
- `unsigned char _C_sync` — non-zero marks the eight standard streams
  as synchronized with stdio. Combined with the static flag
  `_C_sync_with_stdio` (default `true`, toggled via
  `sync_with_stdio`), `basic_ostream::_C_is_sync ()` flushes stdio in
  `_C_opfx ()` and flushes `rdbuf ()->pubsync ()` in `~sentry ()`.
- `_C_usr_data* _C_usr` — pointer to lazily allocated extensible
  storage (initially `0`).

`basic_ios` ([include/rw/_basic_ios.h](../../include/rw/_basic_ios.h))
adds only one data member: `int_type _C_fill`, initialized to
`traits_type::eof ()` in `init ()` so streams over user character
types without a `ctype` facet can be constructed; `fill ()` widens
`' '` lazily on first use.

Locking uses two distinct mutexes: `ios_base::_C_mutex` protects
stream state (`flags`, `precision`, `imbue`, `_C_set`, `_C_tie`,
`_C_copyfmt`, `iword`, `pword`, `register_callback`, `fill`; `width`
is intentionally inline and unlocked), while `basic_streambuf::_C_mutex`
is acquired by `istream`/`ostream` sentries via
`basic_ios::_C_bufmutex ()` whenever `!_C_nolock && rdbuf ()`.

### 2.2 Extensible storage (`_C_usr_data`, `xalloc`, callbacks)

Rather than burdening every stream with `tie`, `iword`, `pword`, and
callback pointers, `ios_base` stores all four in a lazily allocated
POD `struct ios_base::_C_usr_data` ([src/iosdata.h](../../src/iosdata.h),
[src/iostore.cpp](../../src/iostore.cpp)):

- `void* _C_tie` (even `tie ()` lives here; untied streams pay zero
  extra bytes).
- `_C_iarray` / `_C_isize`, `_C_parray` / `_C_psize`, and
  `_C_cbarray` (`{ index, fn }`) / `_C_cbsize`, grown on demand by
  `__rw_realloc` (zero-initializing new slots, never shrinking).
- `_C_fire_fun _C_fire` — a member-function pointer set to
  `&ios_base::_C_fire_event` only when `iostore.cpp` allocates
  `_C_usr`, avoiding a link-time pull of `iostore.cpp` into programs
  that never use extensible storage or callbacks.
- `static _C_usr_data _C_std_usr_data[2]` — two static slots reserved
  for `std::cin` and `std::wcin` so tying them to `cout`/`wcout` does
  zero heap allocation (`_C_dealloc` frees their arrays without
  deleting the struct itself).

`xalloc ()` atomically increments a static `int` counter. On bad
index or allocation failure, `iword` and `pword` set `badbit` and
return a reset static dummy variable. `_C_fire_event` invokes
registered callbacks in reverse registration order; for `imbue` and
`copyfmt`, it copies the callback array to a temporary buffer and
temporarily releases `_C_mutex` so callbacks can call locking stream
methods without deadlocking. `_C_copyfmt` locks `rhs` first, copies
its state into temporaries, unlocks `rhs`, and only then locks
`*this` — preventing AB/BA deadlocks when two threads copy streams in
opposite directions.

### 2.3 `ios_base::Init` and the standard stream objects

Every translation unit that includes `<iostream>` defines a file-scope
`static std::ios_base::Init __rw_stream_initializer`. In
[src/iostream.cpp](../../src/iostream.cpp), `cin`, `cout`, `cerr`,
`clog`, `wcin`, `wcout`, `wcerr`, and `wclog` are defined as
zero-initialized `__rw_aligned_buffer<stream>` objects backed by
static aligned `filebuf`/`wfilebuf` objects and static 512-character
buffers — zero heap allocation at startup, and no automatic
destruction before user static destructors finish.

`Init::Init ()` atomically increments `__rw_ios_initcnt` and runs
`Init::_C_init ()` once through `__rw_once` ([ref-threading.md](ref-threading.md)
chapter 5): placement-constructing all eight streams on
`STDIN_FILENO`/`STDOUT_FILENO`/`STDERR_FILENO` (or `stdin`/`stdout`/
`stderr` under `_RWSTD_NO_NATIVE_IO`), tying `cin`→`cout` and
`wcin`→`wcout`, setting `unitbuf` on `cerr`/`wcerr`, and enabling
`_C_sync = 1` and `_C_nolock = 0`. When the last `Init::~Init ()`
decrements `__rw_ios_initcnt` to `0`, it calls `pubsetbuf (0, 0)` on
the six output streams — flushing them and switching them to
unbuffered output so any later static destructor output still reaches
the OS.

## 3. `basic_filebuf`: mapping onto POSIX and the C library

### 3.1 File handle encoding: POSIX fd vs `FILE*`

`basic_filebuf` adds four members to `basic_streambuf`
([include/fstream](../../include/fstream)): `void* _C_file` (`0` when
closed), `pos_type _C_cur_pos` (OS file position + `mbstate_t` at the
end of the filled get area or last write), `pos_type _C_beg_pos` (OS
file position + `mbstate_t` at the start of the active buffer), and
`_C_pbacksize` (putback characters kept at the front of `_C_buffer`,
capped at `_RWSTD_PBACK_SIZE = 4`). Default construction allocates a
512-character buffer (`_RWSTD_DEFAULT_BUFSIZE`).

The low-level I/O layer in [src/file.cpp](../../src/file.cpp) supports
both raw POSIX file descriptors and C `FILE*` handles through the same
`void* _C_file`, discriminated by `_RWSTD_IOS_STDIO` in `_C_state`:

- **Default on Linux (raw POSIX fd):** `basic_filebuf::open ()` rejects
  bits outside `_RWSTD_IOS_OPENMODE_MASK` (so user code cannot set
  `_RWSTD_IOS_STDIO`), calls `__rw_fopen` → POSIX `open (name, flags,
  0666)`, and encodes the descriptor as `reinterpret_cast<void*> (fd
  + 1)` so valid `fd == 0` (`STDIN_FILENO`) never aliases the closed
  null sentinel `0`. Every helper (`__rw_fclose`, `__rw_fread`,
  `__rw_fwrite`, `__rw_fseek`, `__rw_fileno`) subtracts `1` to recover
  `fd` and calls `close`/`read`/`write`/`lseek`.
- **C `FILE*` path (`_RWSTD_IOS_STDIO`):** used only when
  `_RWSTD_NO_NATIVE_IO` is defined for standard streams (via the
  private friend constructor for `ios_base::Init`). `_C_file` holds a
  real `FILE*`, and the helpers dispatch to `fopen`/`fclose`/`fread`/
  `fwrite`/`fseek`+`ftell`/`fflush`.
- **`__rw_fflush` for stdio sync:** even though standard streams use
  raw fds on Linux, `__rw_fflush` recognizes `cout`/`wcout` (flushing
  `stdout`) and `cerr`/`clog`/`wcerr`/`wclog` (flushing `stderr`) so
  `sync_with_stdio (true)` stays coherent with `printf`.

### 3.2 Openmode translation

[src/file.cpp](../../src/file.cpp) masks `openmode` (excluding `ate`
and `_RWSTD_IOS_STDIO`) into a 5-bit index (`0..31`) into
`__rw_io_modes[]` and `__rw_stdio_modes[]`. Valid combinations match
C++03 Table 92 plus LWG 596 (`app` and `in | app`, with or without
`binary`); invalid combinations (`0`, `binary`, `trunc`, `in | trunc`,
`app | trunc`) map to `-1` / `""` and fail `open ()`. On Linux
`_BINARY` is `0`. When `ate` is set, `open ()` seeks to `end` after
opening and closes the file if the seek fails.

### 3.3 `codecvt` conversion, positioning, and unshifting

Every read and write in [include/fstream.cc](../../include/fstream.cc)
fetches `codecvt<char_type, char, state_type>` from `_C_getloc ()`:

- **Writes (`_C_write`, `_C_flush`):** snapshot `_C_beg_pos =
  _C_cur_pos`. If `always_noconv ()`, `_C_write_noconv` writes raw
  bytes directly via `__rw_fwrite` and advances `_C_cur_pos`.
  Otherwise, `_C_write_conv` converts into a fixed 512-byte stack
  buffer (`char __xbuf[512]`, zero heap allocation), writes converted
  bytes, and updates `_C_cur_pos` and its `mbstate_t`. If a call to
  `codecvt::out` consumes nothing and produces nothing, `_C_write_conv`
  fails immediately rather than looping or growing the buffer (a
  documented departure in [manual.md](../manual.md)). On partial flush,
  `_C_flush` shifts unwritten characters to the front of the put area
  with `traits_type::move`.
- **Reads (`underflow`):** clears the put area, preserves up to
  `min (_C_putback_avail (), 4)` putback characters at the start of
  `_C_buffer`, saves `_C_beg_pos = _C_cur_pos`, and reads either
  directly (`always_noconv ()`) or through a 512-byte stack buffer
  with `codecvt::in` (bounding each external read by the remaining
  internal buffer space so bytes are never over-read past what fits).
  On `codecvt_base::error`, any already-converted prefix stays in the
  get area while `underflow` returns `eof ()`.
- **Unshifting (`_C_unshift`):** for state-dependent encodings
  (`encoding () < 0`), emits the unshift sequence into a 64-byte stack
  buffer and writes it out. Called by `close ()` (with LWG 622
  exception cleanup that still closes the descriptor and resets
  pointers before rethrowing) and by `seekoff ()` after `sync ()` when
  `_C_out_last ()` is true.
- **`sync ()` and seeking:** flushing a put area calls `overflow (eof ())`
  (and `__rw_fflush` under `_RWSTD_IOS_STDIO`). Syncing a get area
  recomputes `_C_cur_pos` from `_C_beg_pos` — multiplying consumed
  characters by `encoding ()` for fixed-width encodings, or re-running
  `codecvt::out` over the consumed prefix to count external bytes and
  recover the shift state for variable-width encodings — then seeks
  the OS file back to `_C_cur_pos` and empties the unread get area
  while keeping the putback characters. `seekoff` rejects non-zero
  offsets when `encoding () <= 0`.

### 3.4 Buffering, `setbuf (0, 0)`, and the `xsputn` fast path

- **`setbuf (0, 0)`** sets `_C_set_unbuffered (true)` for output while
  retaining `_C_buffer` for input/putback (it asserts `_C_buffer != 0`
  on exit). In unbuffered mode, `overflow (c)` writes each character
  directly via `_C_write`; in buffered mode, `overflow` lazily sets
  `setp (_C_buffer, _C_buf_end ())` on first write and flushes when
  full.
- **`xsputn (buf, n)`** copies directly into the put area if `n` fits
  in `epptr () - pptr ()`; otherwise it flushes any pending put-area
  data via `_C_flush ()` and writes `buf..buf+n` straight to the file
  via `_C_write`, avoiding extra copies through `_C_buffer`.
