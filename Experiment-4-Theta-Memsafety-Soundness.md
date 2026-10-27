# Experiment 4 — A Theta memory-safety soundness gap (theta#656)

While running the multi-TU cases through Theta, the heap-OOB read of
[Experiment 2](Experiment-2-Multi-TU-OOB-via-CPAchecker) was reported **Safe** by
Theta but **FALSE** by CPAchecker and flagged by ASan. Minimising it produced a
self-contained reproducer, filed upstream as
**[ftsrg/theta#656](https://github.com/ftsrg/theta/issues/656)**.

## Reproducer (`cases/theta-oob-mintest/oob.c`)

```c
#include <stdlib.h>
int main() {
  int* p = (int*)malloc(4 * sizeof(int));
  if (!p) return 0;
  p[0] = 1;
  int x = p[10];   /* out-of-bounds read: only 4 ints allocated */
  free(p);
  return x;
}
```

Theta 8.4.0 (`--svcomp --portfolio STABLE --property valid-memsafety.prp
--architecture LP64`) → **(SafetyResult Safe)**, deterministic, independent of
`--memory-model` (multi and flat) and `--memory-init`. Ground truth is a
violation: CPAchecker → FALSE (invalid-deref); ASan → heap-buffer-overflow.

## It is a specific gap, not a dead analysis

With the **same** winning config (BMC-Z3:new-true) Theta correctly reports
**Unsafe** for the other three memsafety violation kinds:

| Violation | Theta |
|-----------|-------|
| null dereference | Unsafe ✓ |
| use-after-free | Unsafe ✓ |
| free of non-heap object | Unsafe ✓ |
| **constant-offset OOB read** | **Safe ✗** |

So instrumentation is wired and BMC does explore. The gap is specifically the
offset-exceeds-allocation check for a validly-based heap pointer: it is not
encoded, so for this loop-free program BMC sees no path to the error location
and declares Safe.

The same false negative appears on the non-minimal `cases/mtu-oob-vuln`
([Experiment 2](Experiment-2-Multi-TU-OOB-via-CPAchecker)), so it is not an
artifact of the tiny hand-written C.

## Distinct from existing issues (checked 2026-10-27)

- **#551** is bitvector-specific and states integer arithmetic is correct; this
  uses **integer** arithmetic (NONLIN_INT) and is still wrong.
- **#596** over-reports (false-alarm direction); this under-reports.
- **#570** (OC NULL), **#654 / #571** (false valid-deref alarms) are different.
