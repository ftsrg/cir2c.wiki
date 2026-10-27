# Witness Traces

Verifier verdicts from the current multi-TU experiments, re-confirmed
2026-10-27 on the current `cir-merge` binary. The full machine witness files
(GraphML / YAML) are emitted into each case's `out/` directory by the runner
(CPAchecker with `--option cpa.arg.compressWitness=false`; Theta emits a
violation witness).

## Experiment 1 — Theta, `uaf-virt` (use-after-free)

```
(SafetyResult Unsafe Trace length: 28)
(Property valid-deref)
success-result: BMC-Z3:new-true
```

The trace ends at the second `sq->area()` in `main.cpp` — the virtual call on
the freed `Square`.

## Experiment 2 — CPAchecker, `mtu-oob` (heap OOB read)

```
Verification result: FALSE. Property violation (valid-deref: invalid pointer
dereference in line 57) found by chosen configuration.
```

The counterexample ends at the translated `Buf::get(10)`, dereferencing
`data[10]` of a 4-element allocation.
