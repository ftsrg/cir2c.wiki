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
**Location:** `/data/cloud-home/cir2c-om/`
**Purpose:** Alternative C++ to C mapping with operational semantics models

**Pipeline:**
```
C++ → clang++ (CIR clang, cir2c-om) -emit-cir → cir2c (OM branch) → C → Verifier
```

**Usage:**
```bash
cd /data/cloud-home/cir2c-om
CIR2C_BIN=/data/cloud-home/cir2c-om/build/cir2c \
  ./run-cir2c.sh input.cpp output.c
```

**Limitations:** Same as main cir2c release, plus the CIR clang calling convention issue for complex structs.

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

## CBMC

**Version:** 6.8.0
**Installation:** Extract from `.deb` package (`cbmc_6.8.0_amd64.deb`)

**Usage:**
```bash
cbmc --default-unwind 16 input.c
```

## ESbmc

**Version:** 8.6.0
**Installation:** GitHub release `esbmc-linux.zip`

**Usage:**
```bash
esbmc input.c
```
