# cir2c: verifying multi-TU C++ through C

cir2c translates ClangIR (CIR) to C, so that C verifiers can check C++ programs. These pages
record what happens when real multi-translation-unit (multi-TU) C++ goes through that pipeline
and on to Theta (the preferred verifier) and CPAchecker.

```
TU1.cpp ─┐  clang++ -emit-cir           cir-merge         cir2c
TU2.cpp ─┼──────────────────▶ CIR × N ───────────▶ CIR ─────────▶ C ──▶ Theta / CPAchecker
TUn.cpp ─┘   (+ libc++ operational models)
```

**Getting the TUs of a project:** run its build under `CodeChecker log` to get a
`compile_commands.json` with every TU and its flags, from any build system, then turn it into
per-TU or merged CIR with `scripts/compile-commands.py`: cir2c README,
[5.8](https://github.com/ftsrg/cir2c#58-translate-the-units-of-a-build) ([cir2c#36](https://github.com/ftsrg/cir2c/pull/36)). Results on the Agent:
[Collecting TUs](Collecting-TUs).

## Results in brief

- **A real bug, verified.** Theta proves an 8-byte over-read in the Micro XRCE-DDS Agent's
  `InputMessage::get_raw_header` (CWE-125). The input is 22,897 lines of C from 8 Agent and
  Fast-CDR TUs. The counterexample ends in the faulty `memcpy`, and ASan reproduces it natively.
  See [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent).
- **A real-code Safe proof.** Theta proves `tinyxml2::StrPair::SetStr` memory-safe on the
  unmodified tinyxml2 sources, per TU and cross-TU. Mutants of the harness are Unsafe, each
  matching ASan. On a grid of 10 CWE mutants and 2 safe variants Theta gives no wrong verdict:
  9 Unsafe, 2 Safe, and Unknown on the leak, by design. See [tinyxml2](tinyxml2).
- **Small multi-TU C++.** A use-after-free through a virtual call across two TUs is caught by
  Theta. A cross-TU heap over-read is caught by CPAchecker, and was missed by Theta 8.4.0
  ([theta#656](https://github.com/ftsrg/theta/issues/656)). See
  [Small multi-TU cases](Small-Multi-TU-Cases).
- **Scale of the frontend.** The Agent with Fast-CDR (47 TUs, about 360,000 lines of C) parses
  into an XCFA through both multi-TU paths. See [Real projects](Real-Projects).
- **Contracts.** A Safe proof of a library under a most general client gives per-function
  contracts, including the class invariant that makes the library safe. See
  [Function contracts](Function-Contracts).

Every verdict, with its configuration: [Results](Results).

## Pages

| Page | Content |
|---|---|
| [Collecting TUs](Collecting-TUs) | CodeChecker's `compile_commands.json` of the Agent, translated per TU and merged |
| [Pipeline](Pipeline) | building and running cir2c, cir-merge, the operational models, Theta and CPAchecker |
| [Results](Results) | all verdicts on one page |
| [Small multi-TU cases](Small-Multi-TU-Cases) | 2-TU use-after-free and out-of-bounds programs, the Theta 8.4.0 soundness gap |
| [Operational models](Operational-Models) | libc++ replacement headers: what they change, measured |
| [Real projects](Real-Projects) | tinyxml2, jsoncpp and the Agent through Theta's frontend; corpus status |
| [tinyxml2](tinyxml2) | Safe proof of `StrPair::SetStr`, mutants, CWE grid |
| [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent) | the `get_raw_header` bug, library mode, what did and did not scale |
| [Function contracts](Function-Contracts) | contracts from Safe proofs |
| [Contract-based library verification](Contract-Based-Library-Verification) | design for verifying a library without a client |
| [Theta defects found](Theta-Defects-Found) | Theta bugs found by this work, with their fixes |
| [Limitations](Limitations) | known limits of each tool in the pipeline |
| [Next steps](Next-Steps) | open work and candidate corpora |
| [Artifacts](Artifacts) | harnesses, translated C, witnesses and traces, as files |

## Artifacts

Harnesses, the exact C files the verifiers ran on, witnesses and traces are stored in this wiki's
repository under `artifacts/`. They do not show as wiki pages; each page links the files it
discusses, and [Artifacts](Artifacts) lists them all.
