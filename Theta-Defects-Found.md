# Theta defects found

Theta bugs found by running real translated C++ through it, with their fixes. **Wrong verdict**
marks the ones that gave a Safe or Unsafe answer that was not true.

## Upstream issues

| Issue | Defect |
|---|---|
| [theta#656](https://github.com/ftsrg/theta/issues/656) | 8.4.0: constant-offset heap over-read reported Safe (**wrong verdict**), see [Small multi-TU cases](Small-Multi-TU-Cases#theta-840-misses-a-constant-offset-heap-over-read-theta656) |
| [theta#802](https://github.com/ftsrg/theta/issues/802) | static COI removes memory-safety ghost writes and checks (**wrong verdict**, below) |
| [theta#803](https://github.com/ftsrg/theta/issues/803) | BMC: prove Safe when no path of the current length exists (branch `bmc-no-longer-path`) |
| [theta#804](https://github.com/ftsrg/theta/issues/804) | Bitwuzla 0.9.1 answers unknown at the first BMC check on byte-memory programs |
| [theta#805](https://github.com/ftsrg/theta/issues/805) | heap exhausted while simplifying the BMC formula of a large program |
| [theta#806](https://github.com/ftsrg/theta/issues/806) | DSS does not converge on small memory-safety programs |
| [theta#807](https://github.com/ftsrg/theta/issues/807) | Newton refinement keeps predicates over `_wp_` havoc constants |

## From the tinyxml2 harnesses

| Defect | Effect | Fix |
|---|---|---|
| a solver diagnostic on stderr (Bitwuzla's `[bzla] warning: ...`) was read as the response to the pending command | every later response misread | diagnostics are dropped (`bc6f27c98f`) |
| CHC backend: raw dereferences in the monolithic encoding | crash, `Incomplete dereferences` | `DereferenceToArrayPass` before encoding (`b3ed347de4`) |

## From the Agent harnesses

On [theta#648](https://github.com/ftsrg/theta/pull/648), each with a test unless noted.

| Defect | Effect | Fix |
|---|---|---|
| `noPop` matched states by data, not by call stack, and was dropped when the inner precision was refined | no non-inlined CEGAR run converged | match call stacks, keep `noPop` across refinement (`8c46133e95`) |
| abstract call-stack covering popped only the location stack | the caller's later labels were renamed to the callee's variables, losing the caller's values; spurious alarms after a covered call | pop the whole frame (`8c46133e95`) |
| a struct returned by value was the callee's local, whose lifetime ends at the return | every read of a struct result was a use after return: `struct S{long a,b;} mk(void){struct S s; ...; return s;}` was **Unsafe**, a **wrong verdict** in every memory model, inlined or not | copy the result into a fresh object at `return` (`c3b7d54d47`, fixtures `struct_return_by_value.c`, `struct_return_address_kept.c`) |
| indirect calls dispatched by arity only, binding an `int` result to a `long` function | `ClassCastException` | match result and argument types (`fe9f9c2e16`) |
| that typed filter, under bitvector arithmetic | calls to `void`, `long` and pointer functions were dropped: **wrong Safe verdicts** | dispatch by arity again, with explicit argument and return conversions ([theta#825](https://github.com/ftsrg/theta/pull/825)) |
| bump allocator unbounded under integer arithmetic | `malloc(2^64-8)` succeeded and the next block wrapped onto a live object: a safe toy library was **Unsafe**, a **wrong verdict** | assume the counter stays below `2^ptrwidth` (`823aa052c6`, `XcfaCliLibraryTest`) |
| static COI ran before the memory-safety checks were added | `p=malloc(4); free(p);` was **Unsafe**, a **wrong verdict**; unused out-of-bounds and use-after-free reads were dropped | run `StaticCoiPass` after `MemsafetyPass`/`OverflowDetectionPass`; relevant variables by one backward worklist, seconds instead of over 25 min on the Agent (branch `static-coi-after-checks`, not merged; [theta#802](https://github.com/ftsrg/theta/issues/802)) |
| `ExplStmtTransFunc`: the solver flag stuck after one failed enumeration | spurious alarms | reset after the fallback |
| `ExplStmtTransFunc`: joint enumeration of the rest of an edge dropped a uniquely pinned slot witness | spurious alarm in `FastBuffer_iterator::operator++(int)` | enumerate the failing statement alone, then continue (`70c438cf4b`) |
| the explicit transfer function passed the whole valuation to the solver fallback; the slot-witness assumption pushed the whole object table into every explicit query | slow explicit queries | `ca837b6f3d`, `459d90b5bd` |
| `ArgNode.properAncestors` was quadratic | slow on deep ARGs | lazy ancestors (`c29d2d5390`) |
| no `__cxa_atexit` stub | unknown call on every static object | stub (`a7e3cd6324`) |
| SMTInterpol back-translation: flattened `+`/`*`, `@diff` | exceptions | n-ary ADD/MUL, register the UF (`03898f77b6`) |
| DSS: raw dereferences; legacy Z3 hard-coded | crash; "theory not supported by interpolation" | `DereferenceToArrayPass` before decomposition, `--dss-solver` (`0988fc7377`) |
| library-mode witness named the library input, with line numbers of the generated client | invalid witness | the witness names the generated client, written to the result folder (`9b201967ea`) |
| JavaSMT model extraction for arrays | `ClassCastException` while building a counterexample; cvc5 constant arrays not translated | evaluate and simplify the array term, translate `(as const ...)` ([theta#825](https://github.com/ftsrg/theta/pull/825)) |
| the concretizer solved the trace again from scratch | the interpolating check crashed (legacy Z3) or ran past 4 h on the Agent | replay the backend's model ([theta#822](https://github.com/ftsrg/theta/pull/822)) |
| a property file named `valid-deref.prp` | **invalid Safe**: the property is chosen by file name and falls back to no memory-safety checks | open; use `valid-memsafety.prp` |

New options added on the way: `--deref-to-array` (`e486db5bfc`), `--function-entry-invariants`
(`72e362f90f`), `--library` (`9b201967ea`), `--dss-solver`.

## From the frontend work

See [Real projects](Real-Projects#theta-theta648): the multi-TU linker in `FunctionVisitor`, new
builtins, and passes that walked the whole program once per procedure.

## Not fixed in Theta

- Witnesses from the multi-TU frontend name `tus.yml` instead of the TU's C file.
- `pthread_create` with a start routine held in a variable is refused.
- `_Thread_local` in a program with threads is refused.
- A leak is Unknown under valid-memsafety, because the check is memcleanup (by design).
