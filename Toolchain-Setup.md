# Toolchain Setup

## cir2c

**Version:** eb2a332 release
**Download:** `https://github.com/ftsrg/cir2c/releases/download/eb2a332/cir2c-eb2a332.zip`

**Pipeline:**
```
C++ source → clang++ -emit-cir → CIR (.mlir) → cir2c → C output → Verifier
```

**run-cir2c.sh usage:**
```bash
# Single file
./run-cir2c.sh input.cpp output.c

# Multi-file (C-level merge)
./run-cir2c.sh --merge c file1.cpp file2.cpp output.c

# Multi-file (CIR-level merge)
./run-cir2c.sh --merge cir file1.cpp file2.cpp output.c
```

## cir2c Operational-Models Branch

**Branch:** `operational-models`
**Purpose:** Alternative C++ to C mapping with operational semantics models

## Theta

**Repository:** `ftsrg/theta`
**Binary:** `subprojects/xcfa/xcfa-cli/build/install/theta-xcfa-cli/bin/theta-xcfa-cli`

**Key configurations:**

| Backend | Solver | Flags | Use case |
|---------|--------|-------|----------|
| KIND | Z3 legacy | `--backend KIND --property-value MEMSAFETY` | Simple loop-free code |
| BMC | MathSAT + bitvectors | `--backend BMC --bmc-solver mathsat:latest --arithmetic bitvector` | Code with loops, arrays |
| CEGAR | MathSAT | `--backend CEGAR --abstraction-solver mathsat:latest --refinement-solver mathsat:latest` | Interpolation-based |

**MathSAT installation:** Download MathSAT 5.6.12, install at `~/.theta/mathsat/5.6.12/` with `solver-args.txt` and `solver-info.txt`.

## CPAchecker

**Version:** 4.2 (Zenodo release)
**Solver:** MathSAT 5.6.11 (bundled)

**Working configuration:**
```bash
cpachecker --config svcomp26--memorysafety.properties input.c
```

**Note:** Use `svcomp26--memorysafety.properties` to avoid valid-memtrack false positives on cir2c-generated code.
