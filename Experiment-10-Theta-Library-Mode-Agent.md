# Experiment 10 — Library verification of the Micro XRCE-DDS Agent (library mode, DSS, k-induction)

**Status (2026-11-09):** no Theta verdict on the Agent. A real internal memory bug in the library
API (`InputMessage::get_raw_header`) was found by analysis and confirmed natively with ASan; Theta
did not find it. A first library *proof* exists only for a toy library. Several Theta defects were
found and fixed on the way, two of which gave wrong verdicts. The fixes and library mode are on
Theta's `multi-tu-verification` (theta#648). The static COI fix is a placeholder on a side branch
(theta#802).

**Update (2026-11-11):** the concrete `cwe125` harness still has no verdict, after CEGAR, BMC and OC.
Every attempt hit the size of the model. See
[what was tried](#concrete-harness-cwe125-what-was-tried-2026-11-09-to-2026-11-11).

**Update (2026-11-12): Theta verifies the bug.** On the `cwe125` harness, BMC answers **Unsafe
valid-deref** with a concrete counterexample that ends in the 8-byte `memcpy` of `get_raw_header`,
reading `buf_` of a 4-byte object. See [the verdict](#verdict-on-cwe125-2026-11-12).

## Goal

Verify the Agent's message-parsing cluster (`InputMessage` + Fast-CDR `Cdr`/`FastBuffer` +
`MessageHeader`/`SubMessageHeader`) as a *library*: no hand-written harness. The result is either a
proof (with invariants or contracts) or a non-spurious internal memory error, confirmed by a
synthesized C++ client under ASan.

## Library mode (`--library api.yml`)

Theta generates the *most general client* as `main` from a spec listing the API classes:
constructors, destructor and public methods. The client keeps a pool of objects and calls the
constructors, methods and destructor in an endless nondeterministic loop. Client mistakes, such as
using an object after destroying it, are excluded by abort-assumes.

| Spec key | Effect |
|---|---|
| `max_buffer: N` | buffer sizes and lengths are counted up from 0 by nondet booleans, at most N; concrete values for the explicit domain |
| `max_actions: K` | K loop iterations, then `while(1){}` |
| `nondet_contents: false` | zero buffer contents; an under-approximation, for bug finding only |
| `initializers` | static initializers to call first |

Network peers are not modelled separately. The bytes of a received packet are the constructor's
buffer argument, so the client plays both the local application and the remote sender. Sockets,
the server loop, sessions and the processor are out of scope.

## Results

| Target | Configuration | Result |
|---|---|---|
| Toy library (`Buf`, same shape as the Agent bug) | PRED_CART, integer, flat, SMTInterpol | **Safe** / **Unsafe**, both correct: first library proof |
| Toy library | EXPL | bug found in 12 s; no proof (the allocation counter grows) |
| Agent API ctor+`get_raw_header`+dtor, `max_buffer` 4 | EXPL, bytes | no verdict: abstract alarms (fixed below), then OOM / timeout |
| Agent concrete harness `cwe125` (4-byte message) | EXPL, bytes, no inlining | no verdict: first ARG not complete after 35 min |
| Agent concrete harness `cwe125` | BMC, bytes, segments, block encoding, the `memcpy` line checked | **Unsafe valid-deref**, counterexample ends in the 8-byte `memcpy` ([verdict](#verdict-on-cwe125-2026-11-12)) |
| Agent harnesses and CWE grid, small libraries t2/t3, toy | DSS | no verdict on any (timeouts) |
| Agent `cwe125` harness | k-induction (`BOUNDED --no-interpolation`), inlined, ± `--block-encoding` | no verdict: Theta runs out of heap building the formula |
| Toy library, t2, t3 (unbounded buffer) | k-induction, MathSAT, ± `--block-encoding` | no verdict (bound 3–8 in 600 s) |

### The bug: `InputMessage::get_raw_header` (CWE-125)

```cpp
uint8_t get_raw_header(std::array<uint8_t, 8>& buf) {
    if (128 > header_.session_id()) { memcpy(buf.data(), buf_, 8); return 8; }
    else                            { memcpy(buf.data(), buf_, 4); return 4; }
}
```

`buf_` holds `len` bytes. For a message shorter than 8 bytes with `session_id < 128`, 8 bytes are
read. Client: `uint8_t raw[4] = {1,0,0,0}; InputMessage m(raw, 4); std::array<uint8_t,8> h;
m.get_raw_header(h);` gives ASan `heap-buffer-overflow READ of size 8` at
`InputMessage.hpp:214`. The Agent itself calls it only on messages it has already processed, so a
remote peer cannot reach it through the Agent's packet handling. At the library API it is
unguarded.

## Why there is no verdict on the Agent

- **Byte-level memory is required.** Fast-CDR has 282 `char*` casts, so the Agent needs
  `--memory-model bytes`, which means bitvectors. The configuration that proves the toy (flat
  memory, integer arithmetic) refuses these byte views.
- **No bitvector-array interpolation.** MathSAT gives "uncolorable Array proof", and with
  `-theory.arr.mode=2` "can't build ie-local interpolant". cvc5 doesn't support it, and SMTInterpol
  has no bitvectors. This rules out predicate abstraction and loop invariants.
  - The predicates needed are simple and independent of the buffer size: `size(buf_) = len_`,
    `cur ≤ begin + len`, `session_id < 128 ∧ len < 8`.
  - So a predicate proof for unbounded `len` should exist; only learning the predicates fails.
- **The explicit domain enumerates.** It tracks concrete values, so a buffer size must be bounded
  (`max_buffer`). One unknown byte makes the whole memory array unknown, and interior pointers'
  slot witnesses must be enumerated.
- **DSS** (`--backend DSS`, port of CPAchecker's distributed summary synthesis) analyses about 410
  blocks per minute but converges on nothing. That includes the 3-function toy library.
- **k-induction** needs no interpolation, but on the inlined harness (7,640 locations, 10,027 edges)
  the solver never receives the formula.
  - A thread dump showed Theta's `ExprSimplifier` and SMT-LIB transformer filling the 7 GB heap:
    35–55 full GCs, while the Bitwuzla processes stayed idle.
  - On the toy library BMC reaches bound 7–8 in 600 s, too short for the bug path.
  - Bitwuzla 0.9.1 answered "unknown" at the first check.

## Concrete harness `cwe125`: what was tried (2026-11-09 to 2026-11-11)

**Do not rerun any of these without first shrinking the model.** Each one hits a size wall that
reruns, larger heaps or other solvers do not remove.

**Input.** The harness is `mtu/cwe/ag/h/cwe125.cpp`: a 4-byte message `{1,0,0,0}`, then
`get_raw_header` into a `std::array<uint8_t,8>`. It is linked with the Agent's 8 parsing TUs:
`InputMessage`, `MessageHeader`, `SubMessageHeader`, Fast-CDR `Cdr`, `FastBuffer` and 3 exceptions.
- It uses the **operational models** (`libcxx-om`), not raw libc++.
- Built with cir-merge (path 2) and call-conv lowering. The merged C, `mtu/cwe/ag/p2/cwe125/nosi.c`,
  has 22,897 lines.
- Common options: `--memory-model bytes --arithmetic bitvector --memory-init ZERO`.
- Correct verdict: Unsafe valid-deref, ending in the 8-byte `memcpy`.

**The size of the model.**
- Inlined, it is 7,640 locations and 10,027 edges.
- `main`'s initialization edge alone has 541 constant assignments, 422 of them ghost-array literals
  (`__theta_ptr_size`, `__theta_obj_extent`, up to about 180 bv129 entries each).
- Abstract counterexamples are 5,200–5,300 steps long.
- The bv129 ghost memory has 4× as many writes as the byte memory.

| Approach | Configuration | What stopped it |
|---|---|---|
| CEGAR, predicates | `--no-inlining`, PRED_CART, BW_BIN_ITP, MathSAT; full memsafety | iterations 1–4: every cex (5,247 steps) ends at `__THETA_lost` (memtrack); iteration 4 trace check > 15 min |
| CEGAR, predicates | the same with the abstraction solver MathSAT or Z3:new | iteration 1 hangs in the first abstraction check. Cause: the init edge. Z3's `SimpleSolver` gives unknown after 120 s; with the presolve tactics (`Z3:new-presolve`) it is sat in 0.0 s |
| — | a `.prp` named `valid-deref.prp` | **invalid "Safe"**: Theta picks the property by file name and falls back to no memsafety checks. Theta cannot check valid-deref alone |
| CEGAR, EXPL_PRED_STMT | ALLVARS, maxenum 1, Z3:new-presolve / MathSAT | ARG of 5,288 nodes; MathSAT "can't build ie-local interpolant" |
| the same | refinement solver Z3:new-presolve (Horn) | ALLVARS: "Precision did NOT change", loops. `--initprec EMPTY`: Horn interpolation returns nothing in iteration 2 |
| CEGAR, EXPL | maxenum 1, UNSAT_CORE | cex 5,232 steps on an exception path; crash "refutation with empty set of variables" (the core has only memory terms) |
| CEGAR, `--deref-to-array` | EXPL_PRED_STMT EMPTY, or PRED_CART; Z3 / MathSAT / cvc5 | 30 min (EXPL_PRED) and 4 h (PRED_CART) timeouts in the iteration 3 trace check; cexs end at `__THETA_lost` on the exception path |
| CEGAR, initial precision `__cir_exc_active == 0` | PRED_CART ± `--deref-to-array`, BenchCloud | stopped without a verdict |
| BMC | inlined, `--force-unroll 5`, block encoding, MathSAT via JavaSMT / SMT-LIB, BenchCloud 128 GB, 4 h | JavaSMT: BMC iteration 9, 97.6 GB; SMT-LIB: still in iteration 1 |
| OC (`--ptr-size-in-memory`, unroll 5) | as pushed | about 3.0e9 rf candidates (bv129 ghosts 2.2e9, bytes 0.8e9): OOM at 7, 24, 30 and 99 GB |
| OC + forward value analysis (uncommitted) | IDL / propagator, BenchCloud 128 GB, 4 h | 68,844 events, **1.59M rf candidates**, built in 3 min. IDL: the closed-po encoding was O(N²) (2.4e9 clock constraints), now direct edges only; timed out anyway. Propagator: dense N×N matrix |
| OC, IDL FR (from-read) constraints | counted with a debug jar | **2.14e10 clauses** after dropping those implied by program order. bv129 ghosts: 46,466 writes × 1.4M rfs → 2.12e10. A syntactic guard-exclusivity filter removes none |

Not applicable: Dartagnan has no out-of-bounds checks; EXPL CEGAR, DSS and k-induction are in the
table above.

**What to shrink first, before any rerun:**
1. **Ghost traffic of `--ptr-size-in-memory`.** Write the bv129 ghost only for stores that can hold
   a pointer, not for every byte. This dominates the init edge, the OC candidates and the FR count.
2. **The exception paths.** Most CEGAR cexs end at `__THETA_lost` through
   `__cir_exc_active != 0`. Slice them away or keep them out from the start.
3. **The code.** Slice the 8 TUs down to what the constructor and `get_raw_header` reach.

The Theta changes from this round are not committed (on `multi-tu-verification`): OC forward values,
IDL po edges, FR enumeration. The multi-threaded part is written up for another agent in
`/data/shared/handoff/oc-forward-values-multithreaded.md`.

## Verdict on `cwe125` (2026-11-12)

**Result.** `false(valid-deref)` (BenchExec: correct). The counterexample is 12 BMC steps (block
boundaries). It ends in `get_raw_header` at `nosi.c:22829`, `memcpy(r10568, t10569, 8)`:

- the session-id byte is `1`, so `128 > session_id` holds and the 8-byte branch is taken;
- `buf_` (`t10569`) is `0xBB000000`, the start of its segment, and the size ghost there holds 5
  (size + 1), so the object is 4 bytes;
- the 8-byte read covers offsets 0 to 7, and offsets 4 to 7 are past the object.

This matches the ASan report ([Witness Traces](Witness-Traces#experiment-10--micro-xrce-dds-agent-inputmessageget_raw_header)).

**Configuration** (BenchCloud, 16 cores, 128 GB, 4 h limit; one run):

```
--memory-model bytes --arithmetic bitvector --memory-init ZERO --memory-segments --prove-stack-accesses
--backend BOUNDED --force-unroll 5 --block-encoding --no-induction --no-interpolation
--bmc-solver JavaSMT:MATHSAT5 --cex-solver JavaSMT:MATHSAT5 --check-derefs-at-lines 22829
--property valid-memsafety.prp
```

`--check-derefs-at-lines 22829` checks only the dereferences on that line and no frees or leaks.
An Unsafe verdict then still means an invalid dereference, and the counterexample shows it is the
targeted one. Checking every dereference timed out at BMC step 14.

**Cost.** BMC found the counterexample in about 1,680 s (backend time). An earlier run of the same
BMC with an older jar peaked at 104 GB. Concretization replayed the BMC model without a solver.
Wall time 1,918 s, CPU time 1,446 s.

**What it took.** Each item was a blocker on the way:

| Problem | Effect | Fix |
|---|---|---|
| cir2c matched `catch` clauses by exact type only | an exception caught by a base class escaped, and every trace went down the exception path | match base classes through the typeinfo bases (cir2c#19) |
| cir2c virtual calls were generic unknown calls | Theta's indirect-call dispatch had every same-arity function as a target, which blew up the model | closed-world devirtualization: a direct dispatch over the classes that are constructed (uncommitted) |
| Theta's typed indirect-call filter (branch only, fe9f9c2e16) | calls to `void`, `long` and pointer functions were dropped under bitvector arithmetic: **wrong Safe verdicts** | dispatch by arity again, with explicit argument and return conversions (uncommitted) |
| Theta's JavaSMT model extraction for arrays | `ClassCastException` while building the counterexample; cvc5 constant arrays not translated | evaluate and simplify the array term; translate `(as const ...)` (uncommitted) |
| Theta's concretizer solved the trace again from scratch | the interpolating check crashed (legacy Z3) or ran past 4 h | replay the backend's model: havoc values and states come from the BMC model (theta#822) |
| BenchCloud result collection | no trace file came back | one `<resultfiles>` pattern (the vcloud client takes only one) |

## Theta defects found and fixed

Pushed to `multi-tu-verification` (theta#648), each with a test, unless noted. `fixtureTest`: 561
of 561 pass.

| Defect | Effect | Fix |
|---|---|---|
| Bump allocator unbounded under integer arithmetic | **wrong verdict**: `malloc(2^64-8)` succeeded and the next block wrapped onto a live object (safe toy → Unsafe) | `AllocationUtils.bumpAllocate`: assume the counter stays below `2^ptrwidth` (823aa052c6; guarded by `XcfaCliLibraryTest`) |
| Static COI ran before the memory-safety checks were added | **wrong verdict**: `p=malloc(4); free(p);` → Unsafe; unused OOB/UAF reads dropped | placeholder, not merged: `StaticCoiPass` moved after `MemsafetyPass`/`OverflowDetectionPass` (branch `static-coi-after-checks`, theta#802) |
| Static COI did not finish on the Agent (> 25 min) | — | same branch: relevant variables computed once by a backward worklist: seconds; removes 1 of 37,670 labels, as the checks read almost every variable |
| `ExplStmtTransFunc`: solver flag stuck after one failed enumeration | spurious alarms | reset after fallback (unit test) |
| `ExplStmtTransFunc`: joint enumeration of the rest of an edge dropped a uniquely pinned slot witness | spurious alarm in `FastBuffer_iterator::operator++(int)` | enumerate the failing statement alone, then continue (unit test; 70c438cf4b, with the row above) |
| SMTInterpol back-translation: flattened `+`/`*`, `@diff` UF | exceptions | n-ary ADD/MUL; register the UF in the symbol table (03898f77b6) |
| DSS: raw dereferences; legacy Z3 hard-coded | crash; "theory not supported by interpolation" | `DereferenceToArrayPass` before decomposition; `--dss-solver` option (0988fc7377); non-convergence: theta#806 |

| CHC backend: raw dereferences in the monolithic encoding | crash ("Incomplete dereferences") | `DereferenceToArrayPass` before encoding (b3ed347de4) |
| Library-mode witness named the library input, with line numbers of the generated client | invalid witness | the witness names the generated client, written to the result folder (9b201967ea, with `--library`) |

Open Theta issues from this experiment: static COI (#802), BMC proof when no longer path exists
(#803, branch `bmc-no-longer-path`), Bitwuzla `unknown` (#804), BMC formula exhausts the heap (#805),
DSS non-convergence (#806), Newton `_wp_` predicates (#807).

cir2c defect found on the way: a defaulted `std::array` member (`std::array<uint8_t,4> h{}`) was
initialized by a 1-byte `memcpy`, leaving the other bytes as found. Fixed on cir2c
`multi-tu-verification` (67a3b3e) and merged into `operational-models`, with an integration test.

## Side questions

- **Clang sanitizers in ClangIR?** No. ASan is an LLVM pass, so its instrumentation appears only
  after lowering. UBSan checks are not implemented by CIRGen, which silently drops the flags. Theta
  cannot pick up sanitizer exits from CIR.
- **Contracts from the toy proof:** the Safe toy proof yields per-procedure contracts, including
  the class invariant `len <= cells(data)`. See
  [Function contracts from Safe proofs](Function-Contracts-from-Safe-Proofs).
- **Contract-based modular verification** (no client at all): designed, not implemented. See
  [Future work: contract-based library verification](Future-Work-Contract-Based-Library-Verification).

## Next steps

1. Supply the size and offset predicates as an initial precision instead of learning them. A
   closed ARG is a proof regardless of where the predicates came from.
2. A memory model with integer offsets and sizes but byte contents, so that the predicates live in
   theories SMTInterpol can interpolate.
3. The contract-based approach from the future-work page.
4. An environment model of the Agent's receive path (transport stubs returning arbitrary packets),
   to verify the Agent as a program rather than as a library.
