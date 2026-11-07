# Toolchain Limitations

Observed while running the multi-TU cases. *Observed* = seen this round on the
cases named; *inherited* = reported by earlier runs, plausible, not re-checked.

## cir2c / CIR clang

- **No C standard library headers** in the CIR clang build — translated C relies
  on explicit prototypes / `-resource-dir`; some cases add small stubs.
  *(observed)*
- **Complex-struct calling convention**: CIR cannot lower `cir.func` for some
  by-value classes on x86_64 (`Json::Value` with its union member, a
  nested-`std::string` struct in cpp-httplib). `--no-call-conv-lowering` gets past
  it, and is unsound: an object with a move constructor is then destroyed twice.
  *(observed)*
- **Virtual inheritance**: construction tables (VTTs) are not lowered, and such a
  program crashes when translated. *(observed)*

## cir-merge

- **Conservative subset**: out-of-subset inputs are rejected with a diagnostic,
  not merged approximately. jsoncpp is rejected (unclassified `cold` attribute;
  divergent `linkonce_odr std::string operator+`). *(observed —
  [Experiment 3](Experiment-3-cir-merge-Supported-Subset))*

## Theta, frontend (8.9, large programs)

- Full inlining is exponential on a real call graph: use `--no-inlining` to dump. *(observed)*
- Indirect calls dispatch over every function of the same arity (347 candidates on
  the Agent). *(observed)*
- `pthread_create` needs a direct start routine, so real libc++'s wrapper is
  refused. *(observed)*
- Floats in the bytes memory model need `--separate-float-cells`. *(observed)*

## Theta, memsafety (8.9.4)

- Proofs over the heap need BMC with `--block-encoding`; CEGAR (EXPL, PRED), CHC and
  k-induction gave no verdict. Details in [Experiment 8](Experiment-8-Theta-Memsafety-tinyxml2#limits). *(observed)*
- Witnesses from the multi-TU frontend name `tus.yml` instead of the TU's C file. *(observed)*
- `--backend BOUNDED` without `--no-induction` runs k-induction on legacy Z3, which hangs. *(observed)*
- A leak is reported Unknown under valid-memsafety: the check is memcleanup. *(by design)*

## Theta (8.4.0, svcomp)

- **Soundness gap**: a constant-offset heap-OOB **read** is reported Safe
  (valid-deref) — [theta#656](https://github.com/ftsrg/theta/issues/656).
  *(observed)*
- Some non-virtual / array-shaped cases (`ok-nv`, `oob-nv`) **time out** or hit a
  Z3 back-transform crash (`Unsupported function 'array-ext'/2`). Tool failures,
  not verdicts. *(observed)*
- Theta **does** handle cir2c output containing ordinary function calls: the
  `uaf-virt` case (cross-TU calls, virtual dispatch) is solved as Unsafe under
  `--portfolio STABLE`. Earlier reports of a monolithic-adapter crash on *any*
  call were with a specific BMC backend, not the svcomp portfolio. *(observed)*

## CPAchecker (4.2.2, SMG)

- Use the svcomp memory-safety config (`svcomp27--memorysafety.properties`) to
  avoid valid-memtrack false positives on cir2c output. *(inherited / observed)*
- Throws `IllegalArgumentException` on the `mtu-oob-fix` (bounds-checked)
  variant — a frontend issue on that shape, not a soundness problem.
  *(observed)*
