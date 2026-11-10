# cir2c Multi-TU C++ Memory-Safety Verification

This wiki documents experiments that verify **memory-safety properties of
multi–translation-unit C++ programs** through the **cir2c** toolchain.

```
per-TU C++  --clang++ -emit-cir-->  CIR (.mlir)  --cir-merge-->  one CIR module
            --cir2c-->  C  --verifier-->  Safe / Unsafe (+ witness)
```

cir2c lowers ClangIR to C so that off-the-shelf C memory-safety verifiers
(**Theta**, **CPAchecker**) can analyse C++. For several TUs, **cir-merge**
first merges the per-TU CIR modules into one; it is conservative and rejects
inputs outside its supported subset with a diagnostic rather than merging
approximately. The textual C-level merge (`--merge c`) is **not** used here.

Preferred verifier: **Theta** (ftsrg). CPAchecker is used as a more capable
fallback where Theta cannot yet handle the translated code.

## Experiments

- [Experiment 1 — Multi-TU C++ use-after-free, caught by Theta](Experiment-1-Multi-TU-UAF-via-Theta)
- [Experiment 2 — Multi-TU C++ heap out-of-bounds, caught by CPAchecker](Experiment-2-Multi-TU-OOB-via-CPAchecker)
- [Experiment 3 — cir-merge's supported subset (and where jsoncpp falls outside it)](Experiment-3-cir-merge-Supported-Subset)
- [Experiment 4 — A Theta memory-safety soundness gap (theta#656)](Experiment-4-Theta-Memsafety-Soundness)
- [Experiment 5 — Larger real-project corpus (in progress)](Experiment-5-Real-Project-Corpus)
- [Experiment 6 — Operational models of the C++ standard library (PR #15)](Experiment-6-Operational-Models)
- [Experiment 7 — A real multi-TU STL project through Theta's frontend (XCFA dumps, no verification)](Experiment-7-Multi-TU-STL-XCFA)
- [Experiment 8 — Theta proves a memory-safety property of tinyxml2, per TU and cross-TU](Experiment-8-Theta-Memsafety-tinyxml2)
- [Experiment 9 — Theta CEGAR with explicit values, without inlining (tinyxml2, Micro XRCE-DDS Agent)](Experiment-9-Theta-CEGAR-Explicit-No-Inlining)
- [Experiment 10 — Library verification of the Micro XRCE-DDS Agent (library mode, DSS, k-induction)](Experiment-10-Theta-Library-Mode-Agent)

## Results & reference

- [Results Summary](Results-Summary)
- [Witness Traces](Witness-Traces)
- [Function contracts from Safe proofs](Function-Contracts-from-Safe-Proofs)
- [Toolchain Setup](Toolchain-Setup)
- [Toolchain Limitations](Toolchain-Limitations)
- [Backlog](Backlog)
- [Future work: contract-based library verification](Future-Work-Contract-Based-Library-Verification)

## Links

- [cir2c](https://github.com/ftsrg/cir2c) · [discussion #14](https://github.com/ftsrg/cir2c/discussions/14)
- [Theta](https://github.com/ftsrg/theta) · [CPAchecker](https://cpachecker.sosy-lab.org/)
- [SV-COMP benchmarks](https://github.com/sosy-lab/sv-benchmarks)

> **Status (2026-10-27):** rewritten to cover the multi-TU `cir-merge` pipeline.
> Earlier single-file "inlined project" experiments were removed; items still to
> run are marked **TODO** on the pages below and in the [Backlog](Backlog).

> **Status (2026-11-05):** Micro XRCE-DDS Agent (47 C++ TUs) parses in Theta through both
> multi-TU pipelines; see [Experiment 7](Experiment-7-Multi-TU-STL-XCFA). Not verified yet.

> **Status (2026-11-07):** first non-vacuous Theta verdict on a sample project:
> tinyxml2's `StrPair::SetStr` is Safe per TU and cross-TU, and its mutants are Unsafe;
> see [Experiment 8](Experiment-8-Theta-Memsafety-tinyxml2).

> **Status (2026-11-08):** explicit-value CEGAR without inlining reproduces the tinyxml2 verdicts
> in seconds and exports function-entry invariants. The Micro XRCE-DDS Agent harness has no verdict yet.
> Its false alarms led to four Theta bugs, fixed on theta#648 (two of them gave wrong verdicts);
> see [Experiment 9](Experiment-9-Theta-CEGAR-Explicit-No-Inlining).

> **Status (2026-11-09):** library verification of the Agent: no Theta verdict, as a library
> (generated most general client) or with harnesses, using explicit-value CEGAR, DSS or k-induction.
> A real `get_raw_header` over-read in the library API is ASan-confirmed. The first library proof
> exists for a toy library. Two Theta wrong verdicts were fixed on the way; see
> [Experiment 10](Experiment-10-Theta-Library-Mode-Agent) and the
> [contract-based future work](Future-Work-Contract-Based-Library-Verification).

> **Status (2026-11-10):** a Safe library proof gives per-procedure contracts. On the toy library,
> the contract of `get` contains the class invariant `len <= cells(data)`; see
> [Function contracts from Safe proofs](Function-Contracts-from-Safe-Proofs).
