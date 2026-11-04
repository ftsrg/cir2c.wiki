# Experiment 6 — Operational models (OMs) of the C++ standard library

> **Superseded (2026-11-05).** This page measures the first version of the models, commit
> `872657b`. They have been rewritten since, and the failures in sections 4 and 5 no longer
> describe them: see [Experiment 7](Experiment-7-Multi-TU-STL-XCFA) and `OM_DESIGN.md`. The ESBMC
> sweep below has not been repeated on the new models.

[PR #15](https://github.com/ftsrg/cir2c/pull/15) adds `libcxx-om/c++/v1/`:
small replacement headers for libc++. This page records how they plug into the
pipeline, what they change in the CIR and the C output, and how large the
difference is on STL-heavy code.

All runs: `--no-externalize-std` in both modes, so the only difference is the
header set. Toolchain: release
[`20f26a3`](https://github.com/ftsrg/cir2c/releases/tag/20f26a3) (clang, cir2c,
libc++ headers); for multi-TU, cir2c and cir-merge from the PR #15 CI build
(`872657b`). Date: 2026-10-27.

## 1. How the OMs plug in

```
./run-cir2c.sh --include libcxx-om/c++/v1 --no-externalize-std input.cpp out.c
```

`--include` becomes `-I`; libc++ is passed as `-isystem`. Clang searches `-I`
first, so each `#include <name>` resolves as:

1. `libcxx-om/c++/v1/name` exists → the model.
2. otherwise → the real libc++ header (fallback).

`--no-externalize-std` is required: with the default `--externalize-std`, cir2c
replaces the calls into the models with nondet values again.

**The release archive does not contain `libcxx-om/`** (only the binaries,
Clang resource headers and real libc++), so OMs need a source checkout.

Note: in release `20f26a3` the bundled `clang++` looks for its resource headers
in `../lib/clang/24`, but the archive ships them in `include/24/`. The README
command fails with `'stddef.h' file not found`; adding
`-resource-dir <release>/include/24` fixes it. All runs below use that.

## 2. Modelling techniques used by the OMs

| Technique | Where | Effect on the output |
|---|---|---|
| Replace node/tree/hash structures with arrays | `map`, `set` (fixed `K[64]`/`V[64]`), `unordered_*`, `list`, `deque` (fixed 64) | no node allocation, no pointer chasing; linear search loops instead |
| Growable heap array with plain `malloc`/`free` | `vector`, `string` | one `reserve` + one store per `push_back`; no `__split_buffer`, no allocator traits |
| Raw pointers as iterators | `vector`, `string`, `map`, `array` | iterator operations become pointer arithmetic, no iterator classes |
| No exceptions | all | no `throw_length_error`, no `bad_array_new_length`; cir2c emits no `__cir_exc_active` checks |
| No inline ABI namespace | all | symbols are `std::vector<…>`, not `std::__1::vector<…>[abi:…]`; names in the C output are much shorter |
| No-op I/O | `iostream`, `iomanip`, `fstream`, `sstream` | `cout << x` is an empty call; no locale/facet externs |
| Nondet for library inputs | intended for `cstdlib`, `cstdio`, `random` | currently uses `__builtin_nondet_*`, which is not a Clang builtin (see §5) |
| Simple algorithms | `algorithm`, `numeric` | insertion sort, linear `find`, scan-based `lower_bound` |
| `assert` → `std::__VERIFIER_error()` | `cassert` | body is `__builtin_unreachable()`, which CIR/cir2c lower to `abort()` (see §5) |
| Fewer transitive includes | all | `<vector>` no longer drags in `<algorithm>`, `<string>`, locale, etc. |

## 3. Worked example: ESBMC `vector/vector13`

From the ESBMC C++ regression suite
(`regression/esbmc-cpp/vector/vector13/main.cpp`, expected
`VERIFICATION SUCCESSFUL`): two `std::vector<char>`, 15 `push_back`, `front`,
`swap`, two `assert`s.

| Metric | real libc++ | OMs | OM / real |
|---|---:|---:|---:|
| CIR lines | 3,728 | 595 | 0.16 |
| CIR bytes | 540,785 | 54,070 | 0.10 |
| `cir.func` (defs + decls) | 113 | 11 | 0.10 |
| `cir.call` | 210 | 29 | 0.14 |
| C lines | 2,553 | 327 | 0.13 |
| C bytes | 144,222 | 11,043 | 0.08 |
| C structs | 24 | 3 | 0.13 |
| `__cir_exc_active` checks | 73 | 0 | — |
| `extern` declarations | 9 | 3 | — |

The functions in the CIR module:

- **OMs (11):** `main`, `vector()`, `push_back(const char&)`, `front()`,
  `swap(vector&)`, `~vector()`, `reserve(unsigned long)`, `om_assert_impl`,
  `__VERIFIER_error`, `malloc`, `free`.
- **real libc++ (113):** the same public members, plus `emplace_back`,
  `__emplace_back_slow_path`, `__recommend`, `max_size`,
  `_ConstructTransaction`, `allocator_traits::construct`, `construct_at`,
  `__annotate_*` (ASan container annotations), `__vector_layout::*`, the
  `__split_buffer` and `__split_buffer_pointer_layout` members,
  `__throw_length_error`, the `length_error`/`bad_array_new_length` constructors,
  two lambdas of `emplace_back`, and so on.

`push_back` in the C output, OMs (complete function):

```c
void std__vector_char__std__allocator_char_____push_back(
    struct std__vector_char__std__allocator_char__* v59, char* v60) {
  ...
    unsigned long t65 = t64->size_;
    unsigned long t66 = t64->capacity_;
    _Bool c67 = ((t65 >= t66)) ? 1 : 0;
    if (c67) {
      /* new_cap = capacity == 0 ? 1 : capacity * 2 */
      ...
      std__vector_char__std__allocator_char_____reserve(t64, t77);
    }
  char t79 = *t78;
  unsigned long t80 = t64->size_;
  t64->size_ = t80 + 1;
  char* t82 = t64->data_;
  (t82)[t80] = t79;
  return;
}
```

`push_back` with real libc++ is only the entry of a call chain:

```c
void std____1__vector_char__std____1__allocator_char_____push_back_abi_nqe240000_(
    struct std____1__vector_char__std____1__allocator_char__* v62, char* v63) {
  ...
  char* r69 = char__std____1__vector_char__..._emplace_back_abi_nqe240000__char_(t67, t68);
  if (__cir_exc_active) {
    return;
  }
  return;
}
```

`emplace_back` → `__emplace_back_slow_path` → `__split_buffer` constructor →
`__relocate` → `__split_buffer` destructor, with an exception check after each
call. The real output also keeps bodiless externs that come from the compiled
libc++/libc++abi and not from the headers:

```c
extern void *_ZTVSt12length_error[];
extern void std__logic_error__logic_error(struct std__logic_error* p0, char* p1);
extern void std__bad_array_new_length__bad_array_new_length(struct std__bad_array_new_length* p0);
```

With OMs the only externs are `abort`, `malloc` and `free`.

Mapping differences that matter for verification:

- **Overload choice changes.** The OM has only `push_back(const T&)`, so
  `c.push_back('f')` binds to the `const&` overload; real libc++ binds to
  `push_back(T&&)`.
- **`assert` changes meaning.** Real: `__assert_fail(...)` (an extern). OM:
  `std__om_assert_impl(cond)` → `std____VERIFIER_error()` → `abort()`. Neither
  is `reach_error()`. Theta treats `abort()` as a normal program end, so a
  failing OM assert is reported **Safe**.
- **Symbol names change.** `std::` instead of `std::__1::…[abi:nqe240000]`. A TU
  compiled with OMs and a TU compiled without them do not share any `std`
  symbol, so they cannot be mixed in one `cir-merge`.

## 4. Sizes on STL-heavy code: ESBMC C++ regression suite

470 tests from `regression/esbmc-cpp/{vector,map,list,algorithm}`, each
translated in both modes (`--no-externalize-std`, 120 s limit).

| Outcome | Tests |
|---|---:|
| both translate | 126 |
| only real libc++ translates | 322 |
| only OMs translate | 7 |
| neither (clang rc 2 / cir2c rc 4 with real) | 15 |

| Directory | both | real only | OM only | neither |
|---|---:|---:|---:|---:|
| `vector` | 82 | 74 | 7 | 6 |
| `map` | 17 | 47 | 0 | 0 |
| `list` | 0 | 86 | 0 | 0 |
| `algorithm` | 27 | 115 | 0 | 9 |

Size ratio OM / real on the 126 tests where both translate:

| Metric | median | min | max | total real | total OM |
|---|---:|---:|---:|---:|---:|
| CIR lines | 0.088 | 0.046 | 1.15 | 825,500 | 75,336 |
| CIR bytes | 0.057 | 0.028 | 1.06 | | |
| C lines | 0.074 | 0.038 | 1.24 | 573,543 | 41,910 |
| C bytes | 0.043 | 0.015 | 1.03 | | |

| Total over the 126 tests | real | OMs |
|---|---:|---:|
| `cir.func` | 25,521 | 2,259 |
| `extern` declarations in C | 2,220 | 317 |
| `__cir_exc_active` checks | 15,102 | 0 |
| C structs | 6,282 | 330 |

Most common externs with real libc++ (count of tests): `_ZTVSt12length_error`
(vtable, 218 declarations), `bad_array_new_length` ctor (120), `logic_error`
ctor (111), and the locale/ios externs pulled in by `<iostream>`
(`locale::use_facet`, `ios_base::getloc`, `ios_base::clear`, ~97 each). With
OMs these disappear.

The ratio is above 1 only for programs that use almost no library code (e.g.
`vector/github_2771`: 55 → 68 C lines, because the OM `vector` always emits
`reserve`, `malloc` and `free`).

### Why OM translations fail

First Clang error of the 322 "real only" tests:

| Cause | Tests |
|---|---:|
| `<list>` OM does not compile (`no template named 'allocator'`) | 80 |
| missing constructors (`vector(n, v)`, `vector(first, last)`, initializer lists, `map(first, last)`) | 62 |
| missing free names (`partial_sort_copy`, `nth_element`, `ostream_iterator`, `std::fixed`, `ios`, …) | 61 |
| missing members (`vector::insert`/`assign`/`erase`/`rbegin`/`rend`, `map::rbegin`/`lower_bound`/`key_comp`) | 36 |
| `map`/`set` iterator is a key pointer, so `it->first`/`it->second` does not compile | 14 |
| no `reverse_iterator`/`const_reverse_iterator` typedefs | 12 |
| `<cstdio>`/`<cstdlib>`/`<cstring>` OM use `__builtin_nondet_*` | 11 |
| `<iterator>` OM does not compile (`ptrdiff_t`) | 7 |
| `<cmath>` OM redefines `fabs` | 6 |
| `tolower` ambiguous (OM `<cctype>` + C `ctype.h`) | 5 |
| C headers break under the OM `stddef.h` (`/usr/include/time.h`: no `size_t`) | 3 |
| other OM headers do not compile (`stdexcept`, `map` node, `deque`) | 5 |
| other API differences (comparison operators, `operator<<` for `string`, overloads) | 20 |

### Why 7 tests translate only with OMs

None is a ClangIR limit:

- 6 tests (`vector/algorithm1`, `3`, `18`, `27`, `33`, `35`) define their own
  `for_each`/`find_if`/`transform`/`remove`/`reverse`/`rotate` next to
  `using namespace std;`. Real `<vector>` includes `<algorithm>` transitively,
  so the call is ambiguous. The OM `<vector>` does not, so the user's function
  is the only candidate.
- `vector/vector69` uses an allocator without `value_type`. The OM ignores the
  allocator parameter.

## 5. Header combinations and the fallback in practice

Each OM header compiled alone (`#include <h>` + empty `main`, OM first, libc++
fallback):

- **compiles (17):** `algorithm`, `cassert`, `cctype`, `climits`, `cstddef`,
  `cstdint`, `exception`, `iomanip`, `iostream`, `limits`, `map`, `memory`,
  `set`, `stddef.h`, `string`, `utility`, `vector`
- **fails (22):** `array`, `bitset`, `cmath`, `complex`, `cstdio`, `cstdlib`,
  `cstring`, `ctime`, `deque`, `fstream`, `functional`, `iterator`, `list`,
  `numeric`, `optional`, `random`, `sstream`, `stdexcept`, `tuple`,
  `typeinfo`, `unordered_map`, `unordered_set`. Mostly they use a name from
  another OM (`std::move`, `allocator`, `size_t`, `hash`, `nullptr_t`) without
  including it.

Small probes (one header or a pair, real → OM):

| Probe | real | OM | OM failure |
|---|---|---|---|
| `<vector>` + `<memory>` | ok | rc 2 | `redefinition of 'allocator'` |
| `<vector>` + `<algorithm>` with `vector<int> v{3,1,2}` | ok | rc 2 | no `initializer_list` constructor |
| `<iostream>` + `<string>`, `cout << s` | ok | rc 2 | no `operator<<` for `string` |
| `<stdio.h>` / `<string.h>` + any OM | ok | rc 2 | OM `stddef.h` hides the C one (`unknown type name 'size_t'`) |
| `<span>` (fallback) | ok | rc 2 | real `__fwd/span.h` gets OM `<limits>`/`<stdexcept>` |
| `<string_view>`, `<variant>` (fallback) | ok | rc 2 | real header includes OM `<cstring>` |
| `<queue>`, `<stack>` (fallback) | ok | rc 2 | real header includes OM `<deque>` |
| `<map>` + `<string>` | ok | ok | |
| `<type_traits>` + `<vector>`, `<limits>` + `<climits>` | ok | ok | |

The fallback works only when the real header does not include anything that has
a model. In practice that rules out most of the remaining containers and
vocabulary types.

Semantic problems found in the models (native g++ run against the OM headers,
not the cir2c output):

- `lower_bound` (and so `binary_search`) never terminates: the inner `dist`
  counter is never reset.
- `test_om_smart_ptr.cpp` crashes (`om_assert_impl` → `__builtin_unreachable`),
  and does not compile with real libc++ (`shared_ptr::unique()` was removed in
  C++20).
- `list`/`deque` ignore insertions after 64 elements (under-approximation);
  `map`/`set` write past their 64-element arrays (false memory-safety alarms).
- The `test_om_*.cpp` tests are in `test/integration/input/`, and the
  integration suite does not pass `--include`, so they test real libc++, not
  the models.

## 6. Multi-TU: tinyxml2 10.1.0

`tinyxml2.cpp` + `xmltest.cpp`, `--no-externalize-std`. tinyxml2 uses no STL
containers; it includes `<cctype>`, `<climits>`, `<cstdio>`, `<cstdlib>`,
`<cstring>`, `<new>`, `<cstddef>`, `<cstdarg>` and `<stdint.h>`.

Per TU, real libc++ (`run-cir2c.sh --mlir`, release toolchain + PR #15 cir2c):

| TU | CIR lines | CIR bytes | C lines | C bytes |
|---|---:|---:|---:|---:|
| `tinyxml2.cpp` | 23,823 | 1,848,530 | 13,276 | 523,347 |
| `xmltest.cpp` | 20,930 | 1,863,861 | 10,705 | 481,773 |

| Merge | real libc++ | OMs (full set) | OMs without the broken C wrappers |
|---|---|---|---|
| `--merge c` | rc 0, 15,489 C lines (660,857 bytes), 77 s | rc 2 | rc 0, byte-identical to real |
| `--merge cir` | rc 0, 23,130 C lines (974,522 bytes), 160 s | rc 2 | rc 0, byte-identical to real |
| per-TU CIR and C | see above | rc 2 | byte-identical to real |

(An earlier `--merge cir` run exceeded 600 s only because the machine was
loaded by the ESBMC sweep.)

**With the full OM set, both TUs fail in Clang** (rc 2): the OM `<cstdio>`
uses `__builtin_nondet_int`, which is not a Clang builtin. tinyxml2 is a C-style
C++ project, so the only OMs it hits are the C-library wrappers.

The third column uses a copy of `libcxx-om/c++/v1` without `cstdio`, `cstdlib`,
`cstring`, `ctime`, `cmath` and `stddef.h` (the wrappers that do not compile),
so only `cctype`, `climits`, `cstddef` and `cstdint` are modelled and the rest
falls back to libc++. **The CIR of both TUs and both merged C outputs are
byte-identical to the real-libc++ run.** These four wrappers only re-include the
C headers, and tinyxml2 uses no STL containers, so the OMs change nothing.
For a project like tinyxml2, the OMs help only once the C-library wrappers
(`cstdio`, `cstdlib`, `cstring`) work and actually model `malloc`, `memcpy`,
`strlen`, `fopen` and so on.

## 7. Verification (secondary)

Five small `reach_error()` programs (the OM `assert` is not usable, §3);
Theta 8.3.3, `--backend PORTFOLIO --portfolio STABLE`, 300 s:

| Program | expected | real libc++ | OMs |
|---|---|---|---|
| vector: 2× `push_back`, check `size()==2 && v[1]==2` | Safe | timeout | **Unsafe** (wrong) |
| vector: same, `reach_error()` if `size()==2` | Unsafe | timeout | Unsafe (6 s) |
| map: `m[1]=5`, `reach_error()` if `find(1)!=end()` | Unsafe | timeout | Unsafe (5 s) |
| map: 2 inserts, check `size`/`find` | Safe | timeout | rc 2 (OM `find` returns a key pointer: `->second` does not compile) |
| string: `s += "c"`, check `size()==3` | Safe | Theta frontend error | timeout |

With OMs, Theta finishes in seconds where real libc++ times out, but the
answers are not trustworthy yet (a false Unsafe on the vector program).

## Summary

- The OM-first include order works as designed. With the OMs as they are now,
  the fallback to libc++ rarely works: a fallback header that includes an
  OM-shadowed header usually fails to compile.
- When a program translates in both modes, the OMs shrink CIR to ~9% and C to
  ~7% of the lines (median), remove all exception plumbing, and remove the
  bodiless libc++/libc++abi externs.
- Coverage is the limit: 322 of 470 ESBMC STL tests translate with real libc++
  and not with the OMs. `<list>` and the C-library wrappers do not compile;
  common constructors and members are missing.
- A list of the models that are available and missing goes into the cir2c
  README of [PR #15](https://github.com/ftsrg/cir2c/pull/15) (section 5.7).
