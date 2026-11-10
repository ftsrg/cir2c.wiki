# Experiment 10 — Library verification of the Micro XRCE-DDS Agent (library mode, DSS, k-induction)

**Status (2026-11-09):** no Theta verdict on the Agent. A real internal memory bug in the library
API (`InputMessage::get_raw_header`) was found by analysis and confirmed natively with ASan; Theta
did not find it. A first library *proof* exists only for a toy library. Several Theta defects were
found and fixed on the way, two of which gave wrong verdicts. The fixes and library mode are on
Theta's `multi-tu-verification` (theta#648). The static COI fix is a placeholder on a side branch
(theta#802).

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
