# Results Summary

All experiments use the multi-TU pipeline
`clang++ -emit-cir → cir-merge → cir2c → C → verifier`, property
**valid-memsafety** (valid-deref / valid-free / valid-memtrack), architecture
LP64. Preferred verifier Theta 8.4.0 (svcomp, portfolio STABLE); CPAchecker
4.2.2 (SMG) as the more capable fallback.

| # | Program | Lang / TUs | Verifier | Verdict | Ground truth (ASan) |
|---|---------|-----------|----------|---------|---------------------|
| 1 | uaf-virt (UAF via virtual call) | C++ / 2 | **Theta** | **Unsafe** (valid-deref, trace 28) | heap-use-after-free ✓ |
| 1 | ok-virt (control) | C++ / 2 | Theta | Safe ✓ | no fault |
| 2 | mtu-oob (heap OOB read) | C++ / 2 | **CPAchecker** | **FALSE** (valid-deref) | heap-buffer-overflow ✓ |
| 2 | mtu-oob, same C | C++ / 2 | Theta | Safe ✗ (miss) | → [#656](https://github.com/ftsrg/theta/issues/656) |
| 3 | jsoncpp | C++ / 2 | — | cir-merge rejected then; merges now, see below | n/a |
| 4 | theta-oob-mintest | C / 1 | Theta | Safe ✗ | heap-buffer-overflow ✓ → #656 |

Non-virtual buffer variants (`ok-nv`, `oob-nv`) currently trip Theta's BMC
(timeout; Z3 back-transform `array-ext` unsupported) — tool failures, not
soundness results; not chased.

## Verified on a sample project (Experiment 8)

Theta 8.9.4, BMC with `--block-encoding`, flat memory model, MathSAT eager.

| Program | Form | Verdict | Ground truth (ASan) |
|---|---|---|---|
| tinyxml2 `StrPair::SetStr("")` | per TU / cross-TU path 1 / path 2 | **Safe** (680 s / 774 s / 613 s) | clean ✓ |
| same, reads `_start[1]` | per TU / cross-TU path 1 | **Unsafe** valid-deref, trace 24 | heap-buffer-overflow ✓ |
| same, extra `delete[]` | per TU | **Unsafe** valid-free, trace 30 | double-free ✓ |
| same, drops `_start` | per TU | Unknown (leak trace found; Theta does not claim memtrack) | leak ✓ |

See [Experiment 8](Experiment-8-Theta-Memsafety-tinyxml2).

The same verdicts come from CEGAR with explicit values on the non-inlined XCFA
(`--domain EXPL --no-inlining --deref-to-array --memory-init ZERO`):
- Safe in 9–13 s, per TU and in both cross-TU forms;
- Unsafe valid-deref (trace 48) and valid-free (trace 71) in 30–36 s.

The Safe proof exports per-function entry invariants. The Micro XRCE-DDS Agent harness has no verdict yet.
See [Experiment 9](Experiment-9-Theta-CEGAR-Explicit-No-Inlining).

## Library verification of the Agent (Experiment 10)

No Theta verdict on the Micro XRCE-DDS Agent, as a library (generated most general client) or with
harnesses, using explicit-value CEGAR, DSS or k-induction. A real internal bug in the library API,
`InputMessage::get_raw_header` reading 8 bytes of a shorter message, is confirmed natively by ASan,
but Theta did not find it. The blocker is byte-level memory: no solver interpolates bitvector
arrays, and the monolithic formulas exhaust the heap. The first library proof is on a toy library
(predicate abstraction, integer arithmetic). Two Theta wrong verdicts were found and fixed on the
way (bump allocator wraparound, static COI). See
[Experiment 10](Experiment-10-Theta-Library-Mode-Agent).

## Frontend only, not verified

| # | Program | Lang / TUs | Result |
|---|---------|-----------|--------|
| 7 | Micro XRCE-DDS Agent + Fast-CDR | C++ / 47 | XCFA through both pipelines: about 6,440 procedures, 331,000 edges, 12 min |
| 7 | tinyxml2 | C++ / 2 | identical XCFA sizes through both; own test suite 517 of 517 when translated |
| 7 | jsoncpp | C++ / 4 | XCFA through both, with an unsound option; translated runner crashes |

See [Experiment 7](Experiment-7-Multi-TU-STL-XCFA).

## Conclusions

1. **Multi-TU C++ memory-safety violations are caught end to end** through
   cir2c + cir-merge + a verifier. The strongest case — a use-after-free through
   a virtual call, spanning two TUs — is caught by **Theta** (the preferred
   verifier); a heap OOB is caught by **CPAchecker**.
2. **Theta vs CPAchecker.** Theta handles the virtual-dispatch / UAF path
   cleanly (Unsafe and the Safe control both correct) but trips on some
   array / non-virtual shapes and has a **soundness gap on constant-offset
   heap-OOB reads** ([theta#656](https://github.com/ftsrg/theta/issues/656)).
   CPAchecker SMG is the more capable fallback and caught every violation here.
3. **cir-merge is conservative by design** — it merges its supported CIR subset
   and rejects out-of-subset inputs with a diagnostic (e.g. jsoncpp) rather than
   merging approximately.
4. The **textual C-level merge (`--merge c`) is not pursued**; the semantic
   `cir-merge` is used throughout.

## Operational models (Experiment 6)

[Experiment 6](Experiment-6-Operational-Models) compares the CIR and the C
output with and without the `libcxx-om` headers of
[PR #15](https://github.com/ftsrg/cir2c/pull/15), both with
`--no-externalize-std`. On the 126 ESBMC STL tests that translate in both
modes, the OMs shrink CIR to ~9% and C to ~7% of the lines (median) and remove
all exception checks and bodiless libc++ externs. But 322 of 470 tests
translate only with real libc++: several OM headers do not compile and common
API is missing.

## Honest limitations / open items

- Large STL-heavy C++ (jsoncpp) is outside cir-merge's subset today.
- tinyxml2 translates and merges, but the translated program segfaults — a
  suspected cir2c translation bug to isolate.
- Theta BMC can crash on cir2c output under some backends (monolithic adapter);
  note it does **not** crash on ordinary function calls under the svcomp
  portfolio — see [Toolchain Limitations](Toolchain-Limitations).
