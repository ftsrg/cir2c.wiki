# Operational models of libc++

The operational models ([cir2c#15](https://github.com/ftsrg/cir2c/pull/15), `libcxx-om/c++/v1/`)
replace the parts of libc++ that are heavy to verify. How to enable them is on
[Pipeline](Pipeline#operational-models-of-libc). This page records two versions:

- **The current models** shadow only what is heavy or compiled into the library, inside libc++'s
  own namespace and with its template parameters. Everything else stays real libc++.
  `OM_DESIGN.md` in the repository describes each model and what it does not preserve.
- **The first version** (`872657b`) was a self-contained `namespace std` beside libc++. The
  measurements below are of that version, and they are why it was replaced.

## Current models

| | real libc++ | models |
|---|---:|---:|
| Agent TUs that compile (of 47) | 47 | 47 (first version: 0) |
| Functions in the merged Agent C | 14,109 | 8,160 |
| Lines in the merged Agent C | 503,089 | 359,752 |
| cir2c on all Agent TUs | 3 min | 21 s |

Checked by running translated code against native builds:

| Program | Result |
|---|---|
| tinyxml2 `xmltest`, its own test suite, per-TU C linked with gcc | 517 passed, 0 failed; output the same as native, apart from a timing line |
| `test/om/containers.cpp`: all containers, smart pointers, `function`, streams, a thread, exceptions | the same as native |
| LLVM SingleSource with the models | 17 mismatches, all tests that compare what they print to `cout`/`cerr`, which the models discard by design |

With the models jsoncpp's four TUs merge, which they do not with real libc++ (see
[Pipeline](Pipeline#what-cir-merge-accepts)). The models avoid virtual inheritance in the stream
classes, since cir2c did not lower construction tables (VTTs) before commit `48be3ff` (on
`icse27-camera-ready`).

## First version: what it changed

| Technique | Where | Effect on the output |
|---|---|---|
| Arrays instead of node, tree and hash structures | `map`, `set` (fixed 64 elements), `unordered_*`, `list`, `deque` | no node allocation; linear search loops |
| Growable heap array with `malloc`/`free` | `vector`, `string` | one `reserve` and one store per `push_back` |
| Raw pointers as iterators | `vector`, `string`, `map`, `array` | pointer arithmetic instead of iterator classes |
| No exceptions | all | no `__cir_exc_active` checks |
| No inline ABI namespace | all | `std::vector<…>` instead of `std::__1::vector<…>[abi:…]` |
| No-op I/O | `iostream`, `iomanip`, `fstream`, `sstream` | `cout << x` is an empty call |
| `assert` → `std::__VERIFIER_error()` | `cassert` | lowered to `abort()`, which Theta treats as a normal end |

### One program: ESBMC `vector/vector13`

Two `std::vector<char>`, 15 `push_back`, `front`, `swap`, two `assert`s.

| Metric | real libc++ | models | ratio |
|---|---:|---:|---:|
| CIR lines | 3,728 | 595 | 0.16 |
| `cir.func` (definitions and declarations) | 113 | 11 | 0.10 |
| C lines | 2,553 | 327 | 0.13 |
| `__cir_exc_active` checks | 73 | 0 | — |
| `extern` declarations | 9 | 3 | — |

With real libc++, `push_back` is the entry of the chain `emplace_back` → `__emplace_back_slow_path`
→ `__split_buffer` → `__relocate`, with an exception check after every call, and the C keeps
bodiless externs from the compiled libc++ (`_ZTVSt12length_error`, the `logic_error` and
`bad_array_new_length` constructors). With the models the only externs are `abort`, `malloc` and
`free`.

### 470 ESBMC STL tests

`regression/esbmc-cpp/{vector,map,list,algorithm}`, both modes, 120 s each.

| Outcome | Tests |
|---|---:|
| both translate | 126 |
| only real libc++ translates | 322 |
| only the models translate | 7 |
| neither | 15 |

On the 126 tests that translate both ways, the models cut CIR to a median of 8.8 % of the lines
and C to 7.4 %, and remove all 15,102 exception checks.

The 322 failures with the models were coverage: `<list>` did not compile (80 tests), constructors
were missing (62), free names (61), members (36), `map` iterators were key pointers (14), and the
C-library wrappers used a `__builtin_nondet_*` that Clang does not have (11). Mixing a model with
a real header that includes a modelled one failed too, for example `<queue>` with the model
`<deque>`.

Semantic problems found in that version: `lower_bound` did not terminate; `list`/`deque` dropped
insertions after 64 elements; `map`/`set` wrote past their 64-element arrays. On five small
`reach_error()` programs Theta 8.3.3 finished in seconds with the models where real libc++ timed
out, but gave one false Unsafe.

These problems are what the current models fix: they are in libc++'s namespace, so they mix with
real headers, and the containers have no fixed capacity.
