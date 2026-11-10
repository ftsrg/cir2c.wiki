# Experiment 9 — Theta CEGAR with explicit values, without inlining (tinyxml2, Micro XRCE-DDS Agent)

**Result (2026-11-08).**
- **tinyxml2:** CEGAR with the explicit-value domain on the non-inlined XCFA gives the same verdicts as
  BMC did in [Experiment 8](Experiment-8-Theta-Memsafety-tinyxml2), in 9–36 s instead of 600–2,600 s.
  The Safe proof exports an invariant at the entry of every function.
- **Micro XRCE-DDS Agent:** no verdict yet. A harness over the Agent's message parser runs through
  CEGAR, and its first false alarms led to four Theta bugs. They are fixed now, including two that
  gave wrong verdicts. The next alarm is open (see below).

Branch: [theta#648](https://github.com/ftsrg/theta/pull/648) at `72e362f90f` (Theta 8.9.4 plus the
commits listed at the end). The cir2c side is the same as in Experiment 8.

## Configuration

```
theta-xcfa-cli --input-type C --input <file> --property valid-memsafety.prp --architecture LP64 \
  --memory-model flat --arithmetic bitvector \
  --backend CEGAR --domain EXPL --no-inlining --deref-to-array --memory-init ZERO \
  --abstraction-solver mathsat:5.6.19 --refinement-solver mathsat:5.6.19 --refinement NWT_WP \
  --search ERR --function-entry-invariants
```

- `--no-inlining`: one XCFA procedure per C function. CEGAR explores calls with an abstract call
  stack and covers a call that has already been explored in another calling context ("pop"). The
  BMC runs of Experiment 8 were *inlined* (`procedures: 1`); the monolithic BMC encoding needs a
  single procedure.
- `--deref-to-array` (new): rewrites dereferences into one global memory array per type
  (`DereferenceToArrayPass`). Without it the explicit domain cannot track memory at all: its
  precision has no place for a dereference, so refinement made no progress (965 iterations).
- `--memory-init ZERO`: memory starts as zeros. With unconstrained memory, an explicit value
  domain has no value for any cell, and CEGAR did not converge (885 iterations). So these verdicts
  hold for zero-initialized memory.
- `NWT_WP` refinement; MathSAT's sequence interpolation fails on arrays ("proof splitting not
  supported"). `UNSAT_CORE` is faster under the bytes model.

## Results (tinyxml2, harness of Experiment 8)

| Form | `setstr0` | `setstr_oob0` | `setstr_df0` | `setstr_leak0` |
|---|---|---|---|---|
| per TU | **Safe**, 12 iterations, 12 s | **Unsafe** valid-deref, trace 48, 30 s | **Unsafe** valid-free, trace 71, 36 s | Unknown (leak check), 9 s |
| cross-TU, path 1 (`tus.yml`) | **Safe**, 12 iterations, 9 s | — | — | — |
| cross-TU, path 2 (merged C) | **Safe**, 12 iterations, 13 s | — | — | — |

The XCFA has 8 procedures. The traces are longer than BMC's (24 and 30 steps), since every call and return is a step.

### Function-entry invariants of the Safe proof

For contracts over memory from a predicate-abstraction proof, see
[Function contracts from Safe proofs](Function-Contracts-from-Safe-Proofs).

With `--function-entry-invariants`, a Safe CEGAR result writes `function-entry-invariants.yml`.
For each procedure it takes the proof states at the entry location, after the arguments are bound,
and projects them to the function's input parameters and the C globals. Dropping a conjunct only
weakens a state, so the join is still an invariant of the entry. (Since 2026-11-10, the memory and
ghost arrays are kept and the other variables are eliminated by quantifier elimination; on these
explicit-value proofs the output is unchanged.) Excerpt for `setstr0`. Most invariants are
rewritten here, with C parameter names and hex constants; Theta writes SMT terms over the
translated names, e.g. `(= tinyxml2__StrPair__SetStr::v40 #b0…01000000001000)`:

```yaml
- function: 'tinyxml2__StrPair__SetStr'      # SetStr(this, str, flags)
  parameters: ['v40', 'v41', 'v42']
  states: 1
  invariant: 'this == 0x1008 && str == 0x1002 && flags == 0'
- function: 'operator_new__'
  parameters: ['p0']
  invariant: '(= operator_new__::p0 #x...01)'
  c_expression: '(((unsigned long long)p0) == 1ULL)'   # new char[strlen("") + 1]
- function: 'operator_delete__'
  invariant: 'p0 == 0x100c'                            # the block new[] returned
- function: 'tinyxml2__StrPair__Reset'                 # also ~StrPair, StrPair()
  states: 2
  invariant: 'this == 0x1008'
- function: 'main'
  invariant: 'true'
```

The addresses are Theta's object ids: `0x1008` is `main`'s `StrPair`, `0x1002` the `""`
literal, `0x100c` the heap buffer. Only an integer fact prints as C (`c_expression`): a pointer
equal to an object id has no C counterpart.

## Micro XRCE-DDS Agent

Harness over the Agent's message parser. It parses a 12-byte `CREATE_CLIENT` message, and is
ASan-clean natively. An `_oob` mutant passes `sizeof raw + 4`, which ASan reports as a
stack-buffer-overflow in the `InputMessage` constructor's `memcpy`.

```cpp
#include <uxr/agent/message/InputMessage.hpp>
int main() {
  uint8_t raw[12] = {0x81, 0, 0, 0,  0x00, 0x01, 0x04, 0x00,  0, 0, 0, 0};
  eprosima::uxr::InputMessage msg(raw, sizeof raw);
  return msg.is_valid_xrce_message() ? 0 : 1;
}
```

- **Input:** 8 TUs: the harness, `InputMessage`, `MessageHeader`, `SubMessageHeader`, and Fast-CDR's
  `Cdr`, `FastBuffer`, `Exception`, `BadParamException`, `NotEnoughMemoryException`. They are merged
  through path 2 into 22,385 lines of C.
- **XCFA:** 238 procedures, 9,346 locations, 11,106 edges, 947 calls. It needs `--memory-model bytes`:
  the flat model rejects a `short` viewed through a `char *`.
- **Settings:** `UNSAT_CORE` refinement and `--initprec ALLVARS`.
- **Cost of the first ARG:** about 20 minutes. Most of it is the static initialization of the iostream
  objects, about 5,300 steps that are repeated in each of the four TUs that include `<iostream>`.

Each first ARG reached a `valid-deref` error on the safe harness, so each was a false alarm.
Following them led to four Theta bugs:

| # | Alarm | Cause in Theta | Fix |
|---|---|---|---|
| 1 | every non-inlined CEGAR run: no convergence (feasible trace, then "spurious" forever) | `noPop` matched states by data, not by call stack, and was dropped when the inner precision was refined | match call stacks; keep `noPop` across refinement |
| 2 | the copy of `FastBuffer::begin()`'s result in the `Cdr` constructor | **a struct returned by value was the callee's local**, whose lifetime ends at the return. So every read of a struct result was a use-after-return. The minimal case `struct S{long a,b;} mk(void){struct S s; ...; return s;}` was **Unsafe**: a wrong verdict, in every memory model, inlined or not | copy the result into a fresh object at `return` (mirror of the by-value argument copy) |
| 3 | `this` unknown in the `InputMessage` constructor, so its first store looked out of bounds | **abstract stack covering popped only the location stack**, so the callee's variable lookup stayed on top. The caller's later labels were then renamed to the callee's variables, and the caller's own values were lost. This shows only after a covered call, here the static initializers | pop the whole frame |
| 4 | crash (`ClassCastException`) on a call through a vtable | indirect-call dispatch matched candidates by arity only, so it bound an `int` result to a `long` function | match the result and argument types too |

Also found and fixed while getting there:
- a missing `__cxa_atexit` stub;
- quadratic `ArgNode.properAncestors` on deep ARGs;
- the slot-witness assumption, which pushed the whole object table into every explicit
  solver query;
- the explicit transfer function, which passed the whole valuation to the solver fallback.

**Open.** With these fixed, the first ARG has 7,704 nodes, and its alarm comes from
`FastBuffer_iterator::operator++(int)` called on `&cdr->offset_`. That is an interior pointer: under the bytes model a
nested struct is a region of its parent, not an object of its own. So the check goes through the
nondeterministic `__theta_slot` witness, which the explicit domain cannot pin down. The trace
check of a 7,000-step trace does not finish in 30 minutes. This is where predicate abstraction or
a smaller harness would be the next step.

No local precision was tried: Theta's XCFA CEGAR has one precision for all locations (only the
CFA analysis has a per-location precision).

## Theta commits (theta#648)

| Commit | Change |
|---|---|
| `8c46133e95` | Fix abstract call-stack covering of non-inlined CEGAR (bugs 1 and 3) |
| `c3b7d54d47` | Copy a struct returned by value out of the callee's local (bug 2; fixtures `struct_return_by_value.c`, `struct_return_address_kept.c`) |
| `fe9f9c2e16` | Dispatch an indirect call only to functions of its type (bug 4) |
| `e486db5bfc` | Add `--deref-to-array` to CEGAR |
| `72e362f90f` | Export function-entry invariants of safe CEGAR proofs |
| `ca837b6f3d`, `c29d2d5390`, `459d90b5bd`, `a7e3cd6324`, `dd41fa11a4` | explicit solver fallback, lazy ARG ancestors, direct-path witness, `__cxa_atexit` stub, trace-end logging |

The fixture suite gives the same results as before these commits, except for the two new fixtures, which pass.
The suite's 10 other failures fail on the base commit as well: `ptr_recursive_*`,
`lifetime_goto_into.c`, and the missing `nested_mutex_alias.c`. The two new fixtures time out under
the bytes model within the suite's 180 s portfolio limit, so they are pinned to the default and
flat models.
