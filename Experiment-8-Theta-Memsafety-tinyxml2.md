# Experiment 8 — Theta proves a memory-safety property of tinyxml2, per TU and cross-TU

**Result (2026-11-07).** Theta's memsafety configuration proves
`tinyxml2::StrPair::SetStr` **Safe** on a harness over the unmodified tinyxml2 10.1.0
sources, per TU and cross-TU. One-line mutants of the same harness are **Unsafe** for
valid-deref and valid-free, and each matches ASan. So the Safe verdict is not vacuous:
the checks it passes are present and do fire. A leak mutant reaches Theta's leak check
too, which Theta reports as Unknown by design (see below).

Branches: [theta#648](https://github.com/ftsrg/theta/pull/648) at `bc6f27c98f` (merged with
`theta-hackathon-2026-integration`, Theta 8.9.4),
[cir2c#13](https://github.com/ftsrg/cir2c/pull/13) at `7bddc3b`,
[cir2c#15](https://github.com/ftsrg/cir2c/pull/15) at `9403a82`. Operational models: on.
No slicing in Theta was needed.

## Harness

```cpp
#define private public
#include "tinyxml2.cpp"   // per TU; the cross-TU form includes "tinyxml2.h" instead
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");                        // Reset(), strlen, new char[len+1], memcpy
  return p._start[0] == 0 ? 0 : 1;     // ~StrPair → Reset() → delete[]
}
```

| Variant | Change | ASan (native, on the translated C) |
|---|---|---|
| `setstr0` | — | clean |
| `setstr_oob0` | reads `_start[1]` of the 1-byte buffer | heap-buffer-overflow |
| `setstr_df0` | `delete[] p._start;` before the destructor | attempting double-free |
| `setstr_leak0` | `p._start = 0;` before the destructor | LeakSanitizer: memory leaks |

The translated C is 13,286 lines (all of `tinyxml2.cpp` plus the models); after
inlining from `main`, Theta's XCFA has 44 locations, 72 edges and 27 dereferences in
all three forms below.

## Configuration

```
theta-xcfa-cli --input-type C --input <file> --property valid-memsafety.prp --architecture LP64 \
  --memory-model flat --arithmetic bitvector \
  --backend BOUNDED --no-induction --no-interpolation --block-encoding \
  --bmc-solver generic:msateager          # MathSAT 5.6.19 -theory.bv.eager=true
```

BMC proves Safe once no loop-free path of the current length is left. Heap 3 GB.
The XCFA is inlined from `main` (`procedures: 1`): the monolithic BMC encoding needs one
procedure. For the non-inlined XCFA, see CEGAR in [Experiment 9](Experiment-9-Theta-CEGAR-Explicit-No-Inlining).

## Results

| Form | Input to Theta | `setstr0` | `setstr_oob0` | `setstr_df0` | `setstr_leak0` |
|---|---|---|---|---|---|
| per TU | one C file | **Safe**, 31 iterations, 680 s | **Unsafe** valid-deref, trace 24, 427 s | **Unsafe** valid-free, trace 30, 332 s | Unknown: leak trace of length 30, see below; 2,613 s |
| cross-TU, path 1 | `tus.yml`: per-TU C (`--tu-part`), Theta's multi-TU frontend | **Safe**, 31 iterations, 774 s | **Unsafe** valid-deref, trace 24, 756 s | — | — |
| cross-TU, path 2 | `cir-merge` → one lowering → cir2c, one C file | **Safe**, 31 iterations, 613 s (alone; 2,700 s timeout with three in parallel) | — | — | — |

Times are wall clock with three or four runs in parallel on 8 cores. Path 2's C differs from the per-TU C only
in symbol names and declaration order, and its XCFA is the same size.

**The leak mutant.** BMC finds a path of length 30 to `__THETA_lost`, Theta's check that
every allocation is freed at exit. That is valid-memcleanup, which is stronger than
valid-memtrack: memory still reachable at exit fails it without leaking. So under the
memsafety property Theta does not claim a memtrack violation and answers Unknown
(`Uncertain MEMSAFETY result: __THETA_lost encountered`, `LtlPropertyFromTrace.kt`). It
is the same check, though, that makes a Safe verdict cover memtrack: the Safe harness
frees everything it allocates.

## Witnesses

Out-of-bounds read, per TU (`setstr_oob0.c`):

```yaml
specification: 'CHECK( init(main()), LTL(G valid-deref) )'
content:
- segment:
  - waypoint:
      type: 'target'
      location: { file_name: 'setstr_oob0.c', line: 11153, column: 18 }
```

```c
    tinyxml2__StrPair__SetStr(&p6321, cast6323, c6324);
    long c6325 = 1;
    char* t6326 = p6321._start;
    char* ptr6327 = &(t6326)[c6325];
    char t6328 = *ptr6327;            // line 11153: _start[1] of new char[1]
```

Double free, per TU (`setstr_df0.c`): the target is the `free` in the model of
`operator delete[]`, reached the second time from `~StrPair` → `Reset()`, which frees
`_start` because the `NEEDS_DELETE` flag is still set:

```yaml
specification: 'CHECK( init(main()), LTL(G valid-free) )'
content:
- segment:
  - waypoint: { type: 'assumption', constraint: { value: '1', format: 'c_expression' },
                location: { file_name: 'setstr_df0.c', line: 305, column: 36 } }
- segment:
  - waypoint: { type: 'target', location: { file_name: 'setstr_df0.c', line: 305, column: 36 } }
```

```c
void operator_delete__(void* p0) { free(p0); }   // line 305
```

This mutant is a constant-offset heap read, the shape that Theta 8.4.0 reported Safe in
[theta#656](https://github.com/ftsrg/theta/issues/656); 8.9.4 with the flat model catches it.

Out-of-bounds read, cross-TU path 1: the target is line 28, column 15 of the harness
TU `x_setstr_oob0.c` (`char t9 = *ptr8;`), but the witness names the file `tus.yml`; see
[Limits](#limits).

## What it took

Fixed on the branches during this experiment:

- **cir2c `b024b9b`**: a pointer passed to a `void*` parameter was cast to `void*`
  first, so Theta's flat model could not see the element type of a `memcpy` argument
  and fell back to the bytes model. The argument now keeps its own type.
- **cir2c `7bddc3b`**: the throwing `operator new` returned `malloc`'s result, so it
  could be null, and every harness was "Unsafe" on the null path. It now aborts on
  allocation failure, as `std::bad_alloc` would end the program; the `nothrow` forms
  still return null.
- **Theta `bc6f27c98f`**: a solver diagnostic on stderr (Bitwuzla's
  `[bzla] warning: ...`) was taken for the response to the pending command, and the
  next response was then misread. Diagnostics are now dropped.

## Limits

- **Witness file name, multi-TU frontend**: the YAML witness names the input
  `tus.yml` in `input_files` and in every `file_name`, not the TU's C file. Theta's C
  metadata records line and column but not the file, so the line is right and the file is not.
- **Engines that did not work here**, all on the same harnesses:
  - BMC without `--block-encoding` reached iteration 29 of an estimated 50 on `setstr1`
    (`SetStr("a")`) and then spent 1,800 s and 5.4 GB in one MathSAT query.
  - k-induction: no proof by iteration 17.
  - CHC backend: `IllegalStateException: Incomplete dereferences` (a dereference
    without a uniqueness index reaches the Z3 transformer).
  - CEGAR with EXPL: cannot track memory contents, so no proof.
  - CEGAR with PRED: interpolation over the memory arrays fails in Z3, MathSAT and
    Bitwuzla; the WP refinements reject `MemoryAssignStmt`.
  - cvc5 1.3.4: "write-chains connecting two different constant arrays" at
    iteration 14.
  - `--backend BOUNDED` without `--no-induction` runs k-induction on legacy Z3, which hangs.
- **Multi memory model**: rejects storing a mid-object pointer (`_end = _start + len`
  in `SetStr`), so the flat model is used.
- **Scope**: one method and its callees (`Reset`, `strlen`, `operator new[]`,
  `memcpy`, `operator delete[]`) with a fixed argument. jsoncpp and the
  Micro XRCE-DDS Agent were not verified.
