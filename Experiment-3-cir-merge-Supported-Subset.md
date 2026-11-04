# Experiment 3 — cir-merge's supported subset (and where jsoncpp falls outside it)

`cir-merge` is a **conservative** MLIR-based merger: it joins the per-TU CIR
modules only when they fall inside a supported subset, and otherwise **rejects
the input with a diagnostic** rather than merging approximately
(`cir-merge --help`: *"inputs outside the supported subset are rejected with a
diagnostic instead of being merged approximately"*). This page records what
merges and what does not.

## Merges cleanly (rc = 0)

- `cases/uaf-virt`, `cases/ok-virt` — abstract base + anonymous-namespace
  derived class + vtables + cross-TU factory ([Experiment 1](Experiment-1-Multi-TU-UAF-via-Theta)).
- `cases/mtu-oob-*` — a user-defined class split across header + TU
  ([Experiment 2](Experiment-2-Multi-TU-OOB-via-CPAchecker)).

Among other things the merger: identifies clang's per-TU `anon.N` records by
structure and renumbers them consistently across inputs; keeps one of several
equivalent `linkonce_odr` / `weak_odr` / `available_externally` definitions;
renames colliding TU-local symbols (and their string-named references); adapts
incomplete-array and no-prototype declarations to their definitions.

## Outside the subset today: jsoncpp (large, STL-heavy real C++)

`jsoncpp` (`Json::Value`, two TUs) is **rejected** by `cir-merge`. Each TU
translates fine on its own (single-TU cir2c rc = 0); only the merge stops, on
two genuine divergences:

- `@__assert_fail`'s `cold` attribute is **not in the merger's attribute
  classification**, so the duplicate declaration is rejected rather than silently
  dropped.
- `std::string operator+` is emitted `linkonce_odr` with **non-identical bodies**
  across the two TUs, which the merger rejects as a real ODR divergence instead
  of arbitrarily picking one.

These are deliberate conservative rejections, **not crashes**: the tool is
reporting that these inputs are outside what it can soundly merge. Extending the
subset to cover STL-heavy C++ like jsoncpp is future work (see
[Backlog](Backlog)).

> The textual C-level merge (`--merge c`) is **not** used in these experiments;
> the semantic `cir-merge` is the method throughout.

> **Update (2026-11-05).** `cold` is now classified, and with the models jsoncpp's four TUs merge.
> The merge now takes unlowered CIR. The Agent's 47 TUs merge too: see
> [Experiment 7](Experiment-7-Multi-TU-STL-XCFA).
