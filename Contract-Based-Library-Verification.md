# Contract-based library verification (design)

**Not implemented.** Theta's library mode (`--library api.yml`, see
[Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent#library-mode-verifying-without-a-harness)) generates a
*most general client* as `main`. This page describes the intended replacement: verify a library
procedure by procedure with inferred function contracts, without generating any client code.

## Goal

For a library with no `main`, decide one of:

- **Safe:** every public entry point is free of internal memory-safety errors for every valid
  use. The proof consists of one contract (precondition) per procedure and one invariant per API
  class. These are exported as function contracts.
- **Unsafe:** there is a valid sequence of public calls that causes a memory error inside library
  code. It comes with a concrete call sequence and arguments, from which a C++ client is written
  and confirmed natively (ASan).

Client mistakes are not bugs. Examples: leaks of blocks the client still holds, passing a
dangling pointer, using an object after destroying it.

## Algorithm

1. **Violation conditions per procedure, bottom-up over the call graph.** For each procedure P,
   compute the condition at P's entry, over parameters, globals and memory, under which P can
   reach a memory-safety error.
   - A call to Q inside P is replaced by `assert(contract_Q)` followed by Q's summarized effect
     (its postcondition, or a havoc of what Q may write).
   - P's contract candidate is the negation of its violation condition. It starts as `true`
     (no violation known) and is strengthened as violations are found.
2. **Call-site obligations, propagated upward.** A call site of Q must satisfy `contract_Q` in
   the caller's reachable states.
   - If the caller cannot guarantee it, the missing condition becomes part of the caller's own
     violation condition at its entry. The caller's contract is strengthened, and the obligation
     moves on to the caller's call sites.
   - This repeats until each obligation is either refuted or reaches a public entry point.
3. **Public entry points: decide bug or proof.** At a public entry E, check satisfiability of
   `VC_E ∧ Boundary_E ∧ Inv_C`:
   - `VC_E` is E's violation condition after propagation.
   - `Boundary_E` holds the assumptions about valid callers (see below).
   - `Inv_C` is the invariant of the class E belongs to, if E is a method.

   If the formula is satisfiable, it is a bug, and the model gives the arguments and the object
   state. If it is unsatisfiable for every E and every class invariant is inductive, the library
   is Safe.
4. **Class invariants.** Object state is created by the library, not passed in by the client.
   So each API class C needs an invariant `Inv_C` over its fields:
   - every constructor establishes it: `post(ctor) ⇒ Inv_C`;
   - every method and the destructor preserve it, given valid arguments.

   `Inv_C` starts from the constructor's postcondition, the states an object can have right after
   construction. It is widened by method postconditions until it is inductive, using
   interpolation or abstraction for convergence. A satisfiable check against an under-approximate
   invariant (for example after constructor and k method calls) is already a real bug. A proof
   needs the inductive invariant.

## Boundary assumptions (what "valid caller" means)

Without assumptions at public entries, almost every function with a pointer parameter has a
trivial violation (`p == NULL`, or `p` pointing at a 1-byte block). The assumptions are the same
rules the generated client encodes today, stated as preconditions instead of code:

- **Pointer parameters:** a pointer parameter points to a live block. When followed by a length
  parameter, the block is at least that many elements long. A pointer to a non-API struct (for
  example a C++ reference) points to one complete object.
- **`this`:** points to a live object of the class that satisfies `Inv_C`.
- **No other constraints:** buffer contents are arbitrary, and scalar parameters are unconstrained
  unless they are length parameters.

Internal (non-public) procedures get no boundary assumptions: their contracts come from
inference alone.

## Worked example: Micro XRCE-DDS Agent `InputMessage::get_raw_header`

```cpp
InputMessage(uint8_t* buf, size_t len) : buf_(new uint8_t[len]), len_(len), ... {
    memcpy(buf_, buf, len);
    valid_xrce_message_ = deserialize(header_);   // may fail for short messages
    ...
}
uint8_t get_raw_header(std::array<uint8_t, 8>& buf) {
    if (128 > header_.session_id()) { memcpy(buf.data(), buf_, 8); return 8; }
    else                            { memcpy(buf.data(), buf_, 4); return 4; }
}
```

- **Violation condition of `get_raw_header`:**
  `session_id < 128 ∧ size(buf_) < 8  ∨  session_id ≥ 128 ∧ size(buf_) < 4`.
- **`Boundary`:** `buf` is one `std::array<uint8_t,8>`, so the destination is always large
  enough. The condition is about `buf_`, which is library state.
- **Constructor postcondition:** contains `size(buf_) = len_ = len`. For `len < 8` header
  deserialization fails, and `session_id` keeps the default 0, or the first byte if at least one
  was read.
- **Result:** the check for `len < 8, session_id < 128` is satisfiable. This is a bug with a
  one-call client: construct from a 4-byte message, then call `get_raw_header`. ASan confirms it
  (`heap-buffer-overflow READ of size 8`, `InputMessage.hpp:214`).

The Agent itself only calls `get_raw_header` on processed messages, so it is not reachable through
the Agent's own packet handling. At the library API it is unguarded.

## Reusable Theta pieces

| Piece | Where | Role |
|---|---|---|
| Per-procedure analysis without inlining | `--no-inlining` (CEGAR) | Analyze P alone with havoced inputs |
| Exact violation conditions (weakest preconditions) | `WpState.wep`, DSS `analysis/ViolationConditions.kt` | `VC_P` for loop-free code; per-path conditions for loops |
| Pre/postcondition message passing | DSS actors (`dss/actor`) | The same protocol with blocks = procedures and API calls |
| Function-entry invariants | `--function-entry-invariants`, `FunctionEntryInvariants.kt` | Export of contracts from a proof |
| Memory-safety instrumentation | `MemsafetyPass`, ghost arrays `__theta_ptr_size`, `__theta_obj_extent` | Violation conditions over block sizes and liveness |
| Boundary rules | `LibraryClient.kt` (current library mode) | Source of the valid-caller assumptions |

## Expected difficulties

- **Loops.** The fastcdr deserializer loops over buffer bytes.
  - Exact weakest preconditions don't exist for loops.
  - Per-path violation conditions under-approximate, which is fine for bugs.
  - Proofs need loop invariants from interpolation, as in DSS.
- **Byte-level memory.**
  - The Agent needs `--memory-model bytes`, hence bitvectors.
  - No solver available to Theta interpolates bitvector arrays reliably today: MathSAT gives
    "uncolorable Array proof" / "can't build ie-local interpolant", cvc5 doesn't support it, and
    SMTInterpol has no bitvectors.
  - This blocks the inductive class invariant and loop invariants, though not exact violation
    conditions.
- **C++ exceptions** (cir2c's `__cir_exc_*` flags): contracts must cover the exceptional exit, and
  a throwing constructor leaves no live object.
- **Termination.** Strengthening contracts, like DSS, has no termination guarantee.

## Relation to current work

Until this exists, the most general client is the only way to verify a library in Theta without a
hand-written harness. DSS (`--backend DSS`) was tried on the programs that have no verdict and converged on none, not even
the toy library; see [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent#library-mode-verifying-without-a-harness).
