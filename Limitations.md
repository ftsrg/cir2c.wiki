# Limitations

Known limits of each tool in the pipeline, as seen on the programs of these pages.

## ClangIR and cir2c

- **No C standard library headers** in the CIR clang build. The translated C relies on explicit
  prototypes or `-resource-dir`; some cases add small stubs.
- **Calling-convention lowering of some by-value classes** fails on x86_64: `Json::Value` with its
  union member, a struct with a nested `std::string` in cpp-httplib. `--no-call-conv-lowering`
  gets past it and is **unsound**: an object with a move constructor is passed as a bitwise copy
  and destroyed twice.
- **Virtual inheritance.** Construction tables (VTTs) were not lowered before commit `48be3ff`
  (on `icse27-camera-ready`), so a program with a virtual base could not be translated on the
  earlier branches.
- **Sanitizers.** ASan is an LLVM pass and CIRGen drops the UBSan flags, so no sanitizer
  instrumentation reaches the C.

## cir-merge

- **Conservative subset.** Input outside it is rejected with a diagnostic, not merged
  approximately; a real ODR divergence is rejected too. See
  [Pipeline](Pipeline#what-cir-merge-accepts).
- Modules compiled with and without the operational models share no `std` symbol in the first
  version of the models, so they cannot be merged; the current models use libc++'s own names.

## Operational models

- Output to `cout`/`cerr` is discarded by design.
- What each model does not preserve is listed in `OM_DESIGN.md`.

## Theta frontend (8.9)

- Full inlining is exponential on a real call graph: use `--no-inlining` for large programs.
- Indirect calls dispatch over every function of the same arity (up to 347 candidates on the Agent).
- `pthread_create` needs a direct start routine, so real libc++'s wrapper is refused.
- The bytes memory model needs `--separate-float-cells` for floats.
- `_Thread_local` is refused in programs with threads.
- Witnesses from the multi-TU frontend name `tus.yml` instead of the TU's C file.

## Theta analyses (8.9.4 and the branches on these pages)

- **Heap proofs.** BMC with `--block-encoding` and CEGAR with explicit values (with
  `--deref-to-array --memory-init ZERO`) prove the tinyxml2 harness. CEGAR with predicates, CHC
  and k-induction gave no proof there. See [tinyxml2](tinyxml2#limits).
- **Bitvector-array interpolation** is unavailable in every solver Theta can use, which rules out
  predicate abstraction on bytes-model programs such as the Agent.
- **Size.** On the 22,897-line Agent harness only BMC, with the check restricted to one line, gave
  a verdict. See [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent#what-did-not-scale).
- `--backend BOUNDED` without `--no-induction` runs k-induction on legacy Z3, which hangs.
- A leak is reported Unknown under valid-memsafety: the check is memcleanup, which is stronger.
- A property file must be named `valid-memsafety.prp`: Theta selects the property by file name.

## Theta 8.4.0 (SV-COMP distribution)

- A constant-offset heap over-read is reported Safe:
  [theta#656](https://github.com/ftsrg/theta/issues/656).
- Some small cases (`ok-nv`, `oob-nv`) time out or crash in the Z3 back-transformation
  (`Unsupported function 'array-ext'/2`): tool failures, not verdicts.

## CPAchecker 4.2.2 (SMG)

- Use `svcomp27--memorysafety.properties` to avoid valid-memtrack false alarms on cir2c output.
- `IllegalArgumentException` on the bounds-checked `mtu-oob-fix` and on a null-based address
  (`&((char*)0)[0]`).
- Its `strlen` model misses an over-read of an unterminated array, and it raises a false alarm on
  the safe tinyxml2 harness. See [tinyxml2](tinyxml2#cwe-grid).
- On the Agent, "Symbolic handling of partial reads are not supported" makes most results UNKNOWN.
