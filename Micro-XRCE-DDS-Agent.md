# Micro XRCE-DDS Agent: a real bug, verified

Theta verifies an out-of-bounds read in the Micro XRCE-DDS Agent v3.0.2:
`InputMessage::get_raw_header` copies 8 bytes from a message that can be shorter. On a harness
linked with the Agent's 8 message-parsing TUs, BMC answers **Unsafe valid-deref**. The
counterexample ends in the faulty `memcpy` and matches ASan's report on the native build.

This page also records the attempts that did not scale, the library mode used to look for
bugs without a hand-written harness, and the CWE grid on the Agent.

Files: [`artifacts/agent/`](Artifacts#micro-xrce-dds-agent).

## The bug: `InputMessage::get_raw_header` (CWE-125)

```cpp
uint8_t get_raw_header(std::array<uint8_t, 8>& buf) {
    if (128 > header_.session_id()) { memcpy(buf.data(), buf_, 8); return 8; }
    else                            { memcpy(buf.data(), buf_, 4); return 4; }
}
```

`buf_` holds `len` bytes. For a message shorter than 8 bytes whose `session_id` is below 128, 8
bytes are read. The Agent itself calls `get_raw_header` only on messages it has already processed,
so a remote peer cannot reach it through the Agent's packet handling. At the library API it is
unguarded.

Harness, [`cwe125.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe-harnesses/cwe125.cpp):

```cpp
#include <uxr/agent/message/InputMessage.hpp>
using eprosima::uxr::InputMessage;
int main() {
  uint8_t raw[4] = {0x01, 0x00, 0x00, 0x00};
  InputMessage msg(raw, sizeof raw);
  std::array<uint8_t, 8> h;
  return msg.get_raw_header(h);
}
```

ASan on the native build:

```
ERROR: AddressSanitizer: heap-buffer-overflow
READ of size 8 at 0x7b59be7e0010 thread T0
    #0 in eprosima::uxr::InputMessage::get_raw_header(std::array<unsigned char, 8ul>&) InputMessage.hpp:214
    #1 in main h/cwe125.cpp:8
0x7b59be7e0014 is located 0 bytes after 4-byte region [0x7b59be7e0010,0x7b59be7e0014)
allocated by thread T0 here:
    #0 in operator new[](unsigned long)
    #1 in eprosima::uxr::InputMessage::InputMessage(unsigned char*, unsigned long) InputMessage.hpp:34
```

### Input to Theta

- The harness and 8 TUs: `InputMessage`, `MessageHeader`, `SubMessageHeader`, and Fast-CDR's
  `Cdr`, `FastBuffer`, `Exception`, `BadParamException`, `NotEnoughMemoryException`.
- Operational models on; merged with `cir-merge` (path 2) and lowered once.
- The result is 22,897 lines of C:
  [`cwe125_nosi.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe125/cwe125_nosi.c),
  byte for byte the file Theta ran on (its SHA-256 is the one in the witness).
- Inlined, the XCFA has 7,640 locations and 10,027 edges.

### Theta's verdict

```
--memory-model bytes --arithmetic bitvector --memory-init ZERO --memory-segments --prove-stack-accesses
--backend BOUNDED --force-unroll 5 --block-encoding --no-induction --no-interpolation
--bmc-solver JavaSMT:MATHSAT5 --cex-solver JavaSMT:MATHSAT5 --check-derefs-at-lines 22829
--property valid-memsafety.prp
```

Result `false(valid-deref)`, which BenchExec scores correct. BenchCloud, 16 cores, 128 GB, 4 h
limit, one run. BMC found the counterexample in about 1,680 s; wall time 1,918 s, CPU time 1,446 s.

- `--check-derefs-at-lines 22829` checks only the dereferences on that line, and no frees or
  leaks. An Unsafe verdict still means an invalid dereference, and the counterexample shows it is
  the targeted one. With every dereference checked, BMC timed out at step 14.
- `--memory-segments` and `--check-derefs-at-lines` are on a Theta branch that is not yet in a
  pull request.

The counterexample is 12 BMC steps (block boundaries). It ends at line 22829,
`void* r10571 = memcpy(r10568, t10569, c10570);` with `c10570 = 8`, in
`eprosima__uxr__InputMessage__get_raw_header`:

| Variable | Value | Meaning |
|---|---|---|
| `t10564` | `1` | the session-id byte |
| `c10566` | `1` | `128 > session_id`: the 8-byte branch |
| `t10569` | `0xBB000000` | `buf_`, the start of its segment |
| `__theta_ptr_size[0xBB000000]` | `5` | size + 1: a 4-byte object |

The 8-byte read covers offsets 0 to 7 of `buf_`; offsets 4 to 7 are past the object.

Files:
- [`witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe125/witness.yml): violation witness 2.1.
- [`witness.graphml.xz`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe125/witness.graphml.xz): GraphML witness, xz.
- [`trace-c.plantuml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe125/trace-c.plantuml): the concrete trace over C statements.
- [`trace.plantuml.xz`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe125/trace.plantuml.xz): the full trace, xz.

### What it took

Each item blocked the verdict until it was fixed:

| Problem | Effect | Fix |
|---|---|---|
| cir2c matched `catch` clauses by exact type only | an exception caught by a base class escaped, and every trace went down the exception path | match base classes through the typeinfo bases ([cir2c#19](https://github.com/ftsrg/cir2c/pull/19)) |
| cir2c virtual calls were generic unknown calls | Theta's indirect-call dispatch had every same-arity function as a target | closed-world devirtualization over the classes that are constructed (cir2c, not yet in a pull request) |
| Theta's typed indirect-call filter | calls to `void`, `long` and pointer functions were dropped under bitvector arithmetic: **wrong Safe verdicts** | dispatch by arity with explicit argument and return conversions ([theta#825](https://github.com/ftsrg/theta/pull/825)) |
| Theta's JavaSMT model extraction for arrays | `ClassCastException` while building the counterexample; cvc5 constant arrays not translated | evaluate and simplify the array term, translate `(as const ...)` ([theta#825](https://github.com/ftsrg/theta/pull/825)) |
| Theta's concretizer solved the trace again from scratch | the interpolating check crashed (legacy Z3) or ran past 4 h | replay the backend's model ([theta#822](https://github.com/ftsrg/theta/pull/822)) |
| BenchCloud result collection | no trace file came back | a single `<resultfiles>` pattern |

### What did not scale

The other configurations on the same harness, with `--memory-model bytes --arithmetic bitvector
--memory-init ZERO`. Each hit the size of the model: `main`'s initialization edge alone has 541
constant assignments, 422 of them ghost-array literals (`__theta_ptr_size`, `__theta_obj_extent`,
up to about 180 bv129 entries each); abstract counterexamples are 5,200–5,300 steps; the bv129
ghost memory has four times as many writes as the byte memory.

| Approach | Configuration | What stopped it |
|---|---|---|
| CEGAR, predicates | `--no-inlining`, PRED_CART, BW_BIN_ITP, MathSAT | every counterexample (5,247 steps) ends at `__THETA_lost` (memtrack); the iteration-4 trace check takes over 15 min |
| CEGAR, predicates | abstraction solver MathSAT or Z3 | iteration 1 hangs in the first abstraction check on the init edge. Z3's `SimpleSolver` gives unknown after 120 s; with presolve tactics it is sat in 0.0 s |
| CEGAR, EXPL_PRED_STMT | ALLVARS, maxenum 1 | MathSAT "can't build ie-local interpolant"; with Z3 Horn interpolation the precision does not change |
| CEGAR, EXPL | maxenum 1, UNSAT_CORE | crash "refutation with empty set of variables" (the core has only memory terms) |
| CEGAR, `--deref-to-array` | EXPL_PRED_STMT or PRED_CART; Z3, MathSAT, cvc5 | 30 min and 4 h timeouts in the iteration-3 trace check |
| CEGAR, EXPL, `--no-inlining` | | first ARG not complete after 35 min |
| BMC | inlined, `--force-unroll 5`, block encoding, 128 GB, 4 h, older jar | JavaSMT: iteration 9 at 97.6 GB; SMT-LIB: still in iteration 1 |
| k-induction | inlined, ± `--block-encoding` | out of heap while building the formula: Theta's `ExprSimplifier` and SMT-LIB transformer fill 7 GB with the solver idle |
| OC | `--ptr-size-in-memory`, unroll 5 | about 3.0e9 read-from candidates: out of memory at 7–99 GB |
| OC + forward value analysis | IDL and propagator, 128 GB, 4 h | 1.59M rf candidates, built in 3 min; 2.14e10 from-read clauses; timed out |
| DSS | | no convergence |

A property file named `valid-deref.prp` gave an **invalid Safe**: Theta picks the property by file
name and falls back to no memory-safety checks. Theta cannot check valid-deref alone.

What would shrink the model, in order: write the bv129 ghost only for stores that can hold a
pointer; slice away the exception paths, where most CEGAR counterexamples end; slice the 8 TUs to
what the constructor and `get_raw_header` reach.

## The message parser harness

An earlier harness parses a 12-byte `CREATE_CLIENT` message and is ASan-clean natively
([`im.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/inputmessage/im.cpp)).
Its mutant passes `sizeof raw + 4`, a stack-buffer-overflow in the constructor's `memcpy`
([`im_oob.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/inputmessage/im_oob.cpp)).

```cpp
#include <uxr/agent/message/InputMessage.hpp>
int main() {
  uint8_t raw[12] = {0x81, 0, 0, 0,  0x00, 0x01, 0x04, 0x00,  0, 0, 0, 0};
  eprosima::uxr::InputMessage msg(raw, sizeof raw);
  return msg.is_valid_xrce_message() ? 0 : 1;
}
```

Merged through path 2 it is 22,385 lines of C; not inlined, 238 procedures, 9,346 locations,
11,106 edges. CEGAR with explicit values (UNSAT_CORE, `--initprec ALLVARS`, bytes model) gave no
verdict, but each false alarm on the safe harness led to a Theta bug, two of which gave wrong
verdicts. They are on [Theta defects found](Theta-Defects-Found#from-the-agent-harnesses): the
call-stack covering of non-inlined CEGAR, the struct return by value, typed indirect calls, and
the explicit transfer function.

The alarm that stayed open comes from `FastBuffer_iterator::operator++(int)` on `&cdr->offset_`.
That is an interior pointer: under the bytes model a nested struct is a region of its parent, so
the check goes through the nondeterministic slot witness, which the explicit domain cannot pin
down. The first ARG has 7,704 nodes, and its 7,000-step trace check does not finish in 30 min.
Most of the first ARG's cost (about 20 min) is the static initialization of the iostream objects,
about 5,300 steps repeated in each of the four TUs that include `<iostream>`.

## CWE grid

Injected mutants of the `InputMessage` harness
([harnesses](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/agent/cwe-harnesses/cwe125.cpp),
all in [`agent/cwe-harnesses/`](Artifacts#micro-xrce-dds-agent)), 23,000 lines of merged C.

| Mutant | CWE | ASan | CPAchecker 4.2.2 | Theta |
|---|---|---|---|---|
| safe0, safe1 | none | clean | UNKNOWN | CEGAR EXPL: timeout (2,400 s) on safe0 |
| cwe121 | 126, constructor `memcpy` over-read (`len` > buffer) | stack-buffer-overflow | **FALSE** valid-deref, line 22499 ✓ | CEGAR EXPL: timeout (2,400 s) |
| cwe122 | 787, `get_raw_payload` over-write | heap-buffer-overflow | UNKNOWN | — |
| cwe125 | 125, `get_raw_header` over-read | heap-buffer-overflow | UNKNOWN | **Unsafe** valid-deref ✓ (BMC, above) |
| cwe401 | 401, leak | LeakSanitizer | UNKNOWN | — |
| cwe415 | 415, double free of `buf_` | double-free | UNKNOWN | — |
| cwe416 | 416, use of `buf` after the destructor | heap-use-after-free | UNKNOWN | — |
| cwe476 | 476, null source buffer | SEGV | UNKNOWN | — |

CPAchecker resolves only the constructor over-read; on the others it reports "Symbolic handling of
partial reads are not supported". Neither tool gives a wrong verdict. Raw results:
[Theta](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cwe-grid/agent/theta-results.txt),
[CPAchecker](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cwe-grid/agent/cpachecker-results.txt).

## Library mode: verifying without a harness

The goal is to verify the message-parsing cluster as a *library*: either a proof, with invariants
or contracts, or a real internal memory error, confirmed by a C++ client under ASan.

`--library api.yml` makes Theta generate the *most general client* as `main` from a spec of the
API classes: constructors, destructor and public methods. The client keeps a pool of objects and
calls them in an endless nondeterministic loop. Client mistakes, such as using an object after
destroying it, are excluded by assumptions.

| Spec key | Effect |
|---|---|
| `max_buffer: N` | buffer sizes and lengths are counted up from 0 by nondet booleans, at most N; concrete values for the explicit domain |
| `max_actions: K` | K loop iterations, then `while(1){}` |
| `nondet_contents: false` | zero buffer contents; an under-approximation, for bug finding only |
| `initializers` | static initializers to call first |

Network peers are not modelled separately: the bytes of a received packet are the constructor's
buffer argument, so the client plays both the local application and the remote sender.

| Target | Configuration | Result |
|---|---|---|
| Toy library `Buf`, the same shape as the Agent bug | PRED_CART, integer, flat, SMTInterpol | **Safe** and **Unsafe**, both correct: the first library proof, see [Function contracts](Function-Contracts) |
| Toy library | EXPL | bug found in 12 s; no proof (the allocation counter grows) |
| Agent: constructor, `get_raw_header`, destructor, `max_buffer` 4 | EXPL, bytes | no verdict: abstract alarms (fixed), then out of memory or timeout |
| Agent harnesses, small libraries, toy | DSS | no verdict on any |
| Toy library and small libraries, unbounded buffer | k-induction, MathSAT | no verdict (bound 3–8 in 600 s) |

Why there is no library verdict on the Agent:

- **Byte-level memory.** Fast-CDR has 282 `char*` casts, so the Agent needs
  `--memory-model bytes` and bitvectors. The configuration that proves the toy (flat memory,
  integers) refuses these byte views.
- **No bitvector-array interpolation.** MathSAT gives "uncolorable Array proof" (with
  `-theory.arr.mode=2`, "can't build ie-local interpolant"), cvc5 does not support it, and
  SMTInterpol has no bitvectors. This rules out predicate abstraction. The predicates needed are
  simple and independent of the buffer size (`size(buf_) = len_`, `cur ≤ begin + len`,
  `session_id < 128 ∧ len < 8`), so a predicate proof for unbounded `len` should exist; only
  learning the predicates fails.
- **The explicit domain enumerates.** Buffer sizes must be bounded, one unknown byte makes the
  whole memory array unknown, and slot witnesses of interior pointers must be enumerated.

## Side questions

- **Clang sanitizers in ClangIR?** No. ASan is an LLVM pass, so its instrumentation appears only
  after lowering, and CIRGen silently drops the UBSan flags. Theta cannot pick up sanitizer exits
  from CIR.
- **Contract-based modular verification**, without any client: designed, not implemented; see
  [Contract-based library verification](Contract-Based-Library-Verification).
