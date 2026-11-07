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

## Experiment 8 — Theta, tinyxml2 `StrPair::SetStr` mutants

```
setstr_oob0: (SafetyResult Unsafe Trace length: 24)  (Property valid-deref)
  target setstr_oob0.c:11153:18   char t6328 = *ptr6327;   // _start[1] of new char[1]
setstr_df0:  (SafetyResult Unsafe Trace length: 30)  (Property valid-free)
  target setstr_df0.c:305:36      void operator_delete__(void* p0) { free(p0); }
```

The double free is reached the second time from `~StrPair` → `Reset()`. YAML excerpts
are on the [experiment page](Experiment-8-Theta-Memsafety-tinyxml2#witnesses).

## Experiment 2 — CPAchecker, `mtu-oob` (heap OOB read)

```
Verification result: FALSE. Property violation (valid-deref: invalid pointer
dereference in line 57) found by chosen configuration.
```

The counterexample ends at the translated `Buf::get(10)`, dereferencing
`data[10]` of a 4-element allocation.
