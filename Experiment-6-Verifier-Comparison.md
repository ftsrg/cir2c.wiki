# Experiment 6: CBMC, ESbmc, and Theta BMC Comparison

## Overview

Compared three additional verifiers on the cir2c OM-translated C code for cpp-httplib CVE-2026-77358.

## Tools

| Tool | Version | Installation |
|------|---------|-------------|
| CBMC | 6.8.0 | Extracted from `.deb` package |
| ESbmc | 8.6.0 | GitHub release `esbmc-linux.zip` |
| CPAchecker | 4.2 SMG | Zenodo release with MathSAT 5.6.11 |
| Theta BMC | 8.4.0 | Built from source with MathSAT 5.6.12 |

## Results

| Tool | Verdict | Details |
|------|---------|---------|
| **CBMC** | **VERIFICATION FAILED** | 119 of 159 properties failed; dead object dereference at `WebSocket::close()` |
| **ESbmc** | **VERIFICATION FAILED** | 10 of 95 properties failed; NULL pointer dereference at line 233 |
| **CPAchecker** | **FALSE** | valid-deref violation at line 233 |
| **Theta BMC** | **CRASH** | Monolithic adapter cannot handle function call labels |
| **AddressSanitizer** | **CONFIRMED** | heap-use-after-free at `WebSocket::close()` |

## CBMC Output

```
[WebSocket__close.pointer_dereference.4] line 233 dereference failure: dead object in t95->is_open_flag: FAILURE
[WebSocket__is_open.pointer_dereference.4] line 215 dereference failure: dead object in t95->is_open_flag: FAILURE

** 119 of 159 failed (16 iterations)
VERIFICATION FAILED
```

## ESbmc Output

```
  FAILED       [WebSocket__close.null-pointer-dereference.2]  line 233  dereference failure: NULL pointer

** 10 of 95 properties failed, 3 passed, 82 not checked
VERIFICATION FAILED
```

## Theta BMC Crash

```
Exception in thread "main" java.lang.IllegalArgumentException
  at XcfaSingleThreadToMonolithicAdapter.getMonolithicExpr(XcfaSingleThreadToMonolithicAdapter.kt:81)
```

The monolithic adapter requires all edge labels to be `StmtLabel` or `NopLabel`.
cir2c-generated C code contains function calls that produce other label types.

**Simple UAF test** (no function calls): Theta BMC works — `(SafetyResult Unsafe Trace length: 5)`
**cir2c output** (with function calls): Theta BMC crashes before analysis

## Conclusion

All three working tools independently confirm the same UAF bug. CBMC and ESbmc are
viable alternatives for verifying cir2c-translated C code. Theta BMC cannot handle
cir2c output due to monolithic adapter limitations with function calls.
