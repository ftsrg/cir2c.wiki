# tinyxml2: a Safe proof on real code, and its mutants

Theta proves `tinyxml2::StrPair::SetStr` memory-safe on a harness over the unmodified tinyxml2
10.1.0 sources, per TU and cross-TU, with two different engines. Mutants of the same harness are
Unsafe, each matching ASan, so the Safe verdict is not vacuous: the checks it passes are present
and fire. A grid of CWE mutants extends this to ten bug kinds.

Files: [`artifacts/tinyxml2-setstr/`](Artifacts#tinyxml2) and
[`artifacts/cwe-grid/`](Artifacts#cwe-grid).

Theta: [theta#648](https://github.com/ftsrg/theta/pull/648) (Theta 8.9.4 and the commits of this
page). cir2c: [cir2c#13](https://github.com/ftsrg/cir2c/pull/13) and
[cir2c#15](https://github.com/ftsrg/cir2c/pull/15), operational models on.

## Harness

[`setstr0.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/setstr0.cpp):

```cpp
#define private public
#include "tinyxml2.cpp"   // per TU; the cross-TU form includes "tinyxml2.h" instead
int main() {
  tinyxml2::StrPair p;
  p.SetStr("");                        // Reset(), strlen, new char[len+1], memcpy
  return p._start[0] == 0 ? 0 : 1;     // ~StrPair → Reset() → delete[]
}
```

| Variant | Change | ASan |
|---|---|---|
| [`setstr0`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/setstr0.cpp) | — | clean |
| [`setstr_oob0`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/setstr_oob0.cpp) | reads `_start[1]` of the 1-byte buffer | heap-buffer-overflow |
| [`setstr_df0`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/setstr_df0.cpp) | `delete[] p._start;` before the destructor | attempting double-free |
| [`setstr_leak0`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/setstr_leak0.cpp) | `p._start = 0;` before the destructor | LeakSanitizer: memory leaks |

The cross-TU forms are
[`x_setstr0.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/x_setstr0.cpp)
and [`x_setstr_oob0.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/harness/x_setstr_oob0.cpp),
each its own TU beside `tinyxml2.cpp`.

The translated per-TU C is 13,286 lines: all of `tinyxml2.cpp` and the models. The exact files
Theta ran on:
[`setstr0.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/c/setstr0.c),
[`setstr_oob0.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/c/setstr_oob0.c),
[`setstr_df0.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/c/setstr_df0.c),
[`setstr_leak0.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/c/setstr_leak0.c).

## Engine 1: BMC, inlined

```
theta-xcfa-cli --input-type C --input <file> --property valid-memsafety.prp --architecture LP64 \
  --memory-model flat --arithmetic bitvector \
  --backend BOUNDED --no-induction --no-interpolation --block-encoding \
  --bmc-solver generic:msateager          # MathSAT 5.6.19, -theory.bv.eager=true
```

BMC proves Safe once no loop-free path of the current length is left. The XCFA is inlined from
`main` (44 locations, 72 edges, 27 dereferences): the monolithic BMC encoding needs one procedure.
Heap 3 GB.

| Form | Input | `setstr0` | `setstr_oob0` | `setstr_df0` | `setstr_leak0` |
|---|---|---|---|---|---|
| per TU | one C file | **Safe**, 31 iterations, 680 s | **Unsafe** valid-deref, trace 24, 427 s | **Unsafe** valid-free, trace 30, 332 s | Unknown (leak, see below), 2,613 s |
| cross-TU, path 1 | `tus.yml` of per-TU C | **Safe**, 31 iterations, 774 s | **Unsafe** valid-deref, trace 24, 756 s | — | — |
| cross-TU, path 2 | merged C | **Safe**, 31 iterations, 613 s | — | — | — |

Wall-clock times, three or four runs in parallel on 8 cores.

Witnesses:
[`setstr_oob0.witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/bmc/setstr_oob0.witness.yml)
(trace: [`setstr_oob0.trace-c.plantuml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/bmc/setstr_oob0.trace-c.plantuml)),
[`setstr_df0.witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/bmc/setstr_df0.witness.yml)
(trace: [`setstr_df0.trace-c.plantuml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/bmc/setstr_df0.trace-c.plantuml)).

- **Out of bounds.** The target is `setstr_oob0.c:11153:18`, `char t6328 = *ptr6327;`, the read of
  `_start[1]` of `new char[1]`. This is a constant-offset heap read, the shape Theta 8.4.0 missed
  ([theta#656](https://github.com/ftsrg/theta/issues/656)).
- **Double free.** The target is `setstr_df0.c:305:36`,
  `void operator_delete__(void* p0) { free(p0); }`, reached the second time from `~StrPair` →
  `Reset()`, which frees `_start` because its `NEEDS_DELETE` flag is still set.
- **Leak.** BMC finds a path of length 30 to `__THETA_lost`, Theta's check that every allocation
  is freed at exit. That is valid-memcleanup, which is stronger than valid-memtrack: memory still
  reachable at exit fails it without leaking. So under valid-memsafety Theta answers Unknown.
  The same check makes a Safe verdict cover memtrack.

## Engine 2: CEGAR with explicit values, not inlined

```
theta-xcfa-cli --input-type C --input <file> --property valid-memsafety.prp --architecture LP64 \
  --memory-model flat --arithmetic bitvector \
  --backend CEGAR --domain EXPL --no-inlining --deref-to-array --memory-init ZERO \
  --abstraction-solver mathsat:5.6.19 --refinement-solver mathsat:5.6.19 --refinement NWT_WP \
  --search ERR --function-entry-invariants
```

- `--no-inlining`: one procedure per C function; CEGAR explores calls with an abstract call stack.
- `--deref-to-array`: dereferences become one global memory array per type. Without it the
  explicit domain cannot track memory (965 iterations without progress).
- `--memory-init ZERO`: memory starts as zeros, so these verdicts hold for zero-initialised
  memory. With unconstrained memory CEGAR did not converge.
- `NWT_WP`: MathSAT's sequence interpolation fails on arrays ("proof splitting not supported").

| Form | `setstr0` | `setstr_oob0` | `setstr_df0` | `setstr_leak0` |
|---|---|---|---|---|
| per TU | **Safe**, 12 iterations, 12 s | **Unsafe** valid-deref, trace 48, 30 s | **Unsafe** valid-free, trace 71, 36 s | Unknown (leak), 9 s |
| cross-TU, path 1 | **Safe**, 12 iterations, 9 s | — | — | — |
| cross-TU, path 2 | **Safe**, 12 iterations, 13 s | — | — | — |

Same verdicts as BMC, in 9–36 s instead of 330–2,600 s. The XCFA has 8 procedures; the traces are
longer than BMC's since every call and return is a step.

Witnesses:
[`setstr_oob0.witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/cegar/setstr_oob0.witness.yml),
[`setstr_df0.witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/cegar/setstr_df0.witness.yml),
each with a `.trace-c.plantuml` beside it, and the Safe proof's
[correctness witness](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/cegar/setstr0.correctness-witness.yml).

### Function-entry invariants of the Safe proof

With `--function-entry-invariants`, a Safe CEGAR result writes
[`function-entry-invariants.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/tinyxml2-setstr/cegar/setstr0.function-entry-invariants.yml):
for each procedure, the proof states at its entry, projected to its parameters and the C globals.
Rewritten with C parameter names and hex constants (Theta writes SMT terms over the translated
names):

```yaml
- function: 'tinyxml2__StrPair__SetStr'      # SetStr(this, str, flags)
  invariant: 'this == 0x1008 && str == 0x1002 && flags == 0'
- function: 'operator_new__'
  c_expression: '(((unsigned long long)p0) == 1ULL)'   # new char[strlen("") + 1]
- function: 'operator_delete__'
  invariant: 'p0 == 0x100c'                            # the block new[] returned
- function: 'tinyxml2__StrPair__Reset'                 # also ~StrPair, StrPair()
  invariant: 'this == 0x1008'
- function: 'main'
  invariant: 'true'
```

The addresses are Theta's object ids: `0x1008` is `main`'s `StrPair`, `0x1002` the `""` literal,
`0x100c` the heap buffer. A concrete harness gives point contracts like these; contracts over all
clients are on [Function contracts](Function-Contracts).

## CWE grid

Injected mutants of the same harness, each named after the CWE it plants
([harnesses](Artifacts#cwe-grid)). Theta uses Engine 2. CPAchecker is 4.2.2 with
`--svcomp27`, memsafety, LP64.

| Mutant | CWE | ASan | Theta | CPAchecker |
|---|---|---|---|---|
| safe0 | none | clean | **Safe** ✓ | FALSE ✗ (false alarm, valid-deref line 11153) |
| safe1 | none: `Set` adopts a heap buffer | clean | **Safe** ✓ | TRUE ✓ |
| cwe121 | 126, `strlen` over an unterminated stack array | stack-buffer-overflow | Unsafe ✓ | TRUE ✗ (missed) |
| cwe122 | 787, heap over-write | heap-buffer-overflow | Unsafe ✓ | FALSE ✓ |
| cwe124 | 124, buffer under-write | heap-buffer-overflow | Unsafe ✓ | FALSE ✓ |
| cwe125 | 125, heap over-read | heap-buffer-overflow | Unsafe ✓ | FALSE ✓ |
| cwe401 | 401, leak | LeakSanitizer | Unknown (leak check, see above) | FALSE memtrack ✓ |
| cwe415 | 415, double free | double-free | Unsafe ✓ | FALSE valid-free ✓ |
| cwe416 | 416, use after free | heap-use-after-free | Unsafe ✓ | FALSE valid-deref ✓ |
| cwe476 | 476, null dereference | SEGV | Unsafe ✓ | crash (`IllegalArgumentException`) |
| cwe590 | 590, free of a stack array | free-on-non-malloc | Unsafe ✓ | FALSE valid-free ✓ |
| cwe761 | 761, free of an interior pointer | double-free | Unsafe ✓ | FALSE valid-free ✓ |

Raw results: [Theta](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cwe-grid/tinyxml2/theta-results.txt),
[CPAchecker](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cwe-grid/tinyxml2/cpachecker-results.txt).

Theta gives no wrong verdict: 9 Unsafe, 2 Safe, and Unknown on the leak. CPAchecker gets 9 right,
misses cwe121, raises a false alarm on safe0 and crashes on cwe476. Each of the three is reduced to
a small C file in
[`cwe-grid/cpachecker-reproducers/`](Artifacts#cwe-grid):

- `strlen_unterminated.c`: `strlen` on an unterminated array gives TRUE; its `strlen` model
  returns a length without checking that the scan stays in bounds.
- `null_index_crash.c`: `char *p = &((char*)0)[0];` crashes in
  `SMGCPAExpressionEvaluator.createAddress`.
- `safe_false_alarm.c`: `strlen("") + 1` bytes are allocated, copied and read, and CPAchecker
  answers FALSE valid-deref.

## What it took

- **cir2c `b024b9b`**: a pointer passed to a `void*` parameter was first cast to `void*`, so
  Theta's flat model could not see the element type of a `memcpy` argument and fell back to the
  bytes model. The argument now keeps its own type.
- **cir2c `7bddc3b`**: the throwing `operator new` returned `malloc`'s result, which can be null,
  so every harness was Unsafe on the null path. It now aborts on allocation failure, as
  `std::bad_alloc` would end the program; the `nothrow` forms still return null.
- **Theta `bc6f27c98f`**: a solver diagnostic on stderr (Bitwuzla's `[bzla] warning: ...`) was
  read as the response to the pending command. Diagnostics are now dropped.
- The CEGAR runs needed the Theta fixes listed on [Theta defects found](Theta-Defects-Found)
  (abstract call-stack covering, struct return by value, typed indirect calls) and the new
  `--deref-to-array`.

## Limits

- **Scope.** One method and its callees (`Reset`, `strlen`, `operator new[]`, `memcpy`,
  `operator delete[]`) with a fixed argument.
- **Memory model.** The multi model refuses to store a mid-object pointer (`_end = _start + len`),
  so the flat model is used.
- **Witness file name, path 1.** The witness names `tus.yml` instead of the TU's C file. Theta's
  C metadata records line and column but not the file: in the path-1 out-of-bounds witness the
  target, line 28 column 15, is in the harness TU `x_setstr_oob0.c` (`char t9 = *ptr8;`).
- **Engines that did not work here:**
  - BMC without `--block-encoding`: iteration 29 of about 50 on `SetStr("a")`, then 1,800 s and
    5.4 GB in one MathSAT query.
  - k-induction: no proof by iteration 17.
  - CHC backend: `Incomplete dereferences` (since fixed, see
    [Theta defects found](Theta-Defects-Found)).
  - CEGAR with predicates: interpolation over the memory arrays fails in Z3, MathSAT and Bitwuzla.
  - cvc5 1.3.4: "write-chains connecting two different constant arrays" at iteration 14.
  - `--backend BOUNDED` without `--no-induction` runs k-induction on legacy Z3, which hangs.
