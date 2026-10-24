# Experiment 3: SV-COMP Benchmarks

## Overview

SV-COMP benchmarks from `sosy-lab/sv-benchmarks` with known expected verdicts.

## Configuration

- **Source:** `sv-benchmarks/c/memsafety/`
- **Theta:** BMC + MathSAT 5.6.12 + bitvectors, CEGAR + MathSAT
- **CPAchecker:** 4.2 SMG, svcomp26--memorysafety config

## Results

| # | Benchmark | Expected | Theta | CPAchecker | Notes |
|---|-----------|----------|-------|------------|-------|
| 1 | 960521-1-1 | FALSE | **Unsafe ✓** | FALSE ✓ | Invalid free of pointer arithmetic |
| 2 | lockfree-3.1 | FALSE | **Unsafe ✓** | FALSE ✓ | valid-deref violation |
| 3 | lockfree-3.2 | FALSE | **Unsafe ✓** | FALSE ✓ | valid-deref violation |
| 4 | lockfree-3.3 | FALSE | **Unsafe ✓** | FALSE ✓ | valid-deref violation |
| 5 | lockfree-3.0 | TRUE | Unsafe ✗ | UNKNOWN | **Theta false positive** |
| 6 | cmp-freed-ptr | FALSE | Safe ✗ | FALSE ✓ | Theta missed conditional double-free |
| 7 | 20020406-1 | FALSE | TIMEOUT | FALSE ✓ | Too complex for Theta |
| 8 | 20051113-1 | FALSE | TIMEOUT | FALSE ✓ | Too complex for Theta |
| 9 | test-0102-2 | FALSE | NotSolvable | FALSE ✓ | Loops + linked lists too complex |

## Summary

- **4 bugs confirmed** by both Theta and CPAchecker
- **1 false positive** from Theta (lockfree-3.0)
- **2 missed bugs** by Theta (cmp-freed-ptr, 20020406-1)

## Benchmark Source Code

### 960521-1-1 (invalid free)

```c
typedef unsigned long size_t;

void *malloc(size_t);
void free(void *);

int main() {
    int *a = malloc(128 * sizeof(*a));
    int *b = malloc(128 * sizeof(*b));
    int *b_orig = b;
    *b++ = 0;  // b is now incremented
    free(a);
    free(b);   // invalid free: b != b_orig
    return 0;
}

```

### cmp-freed-ptr (conditional double-free)

```c
typedef unsigned long size_t;
typedef long intptr_t;

void *malloc(size_t);
void free(void *);

int main() {
    struct T { struct T* next; };
    struct T* x = (void *)0;
    struct T* y = (void *)0;
    y = malloc(sizeof(*y));
    intptr_t adressY = (intptr_t) y;
    free(y);
    x = malloc(sizeof(*x));
    intptr_t adressX = (intptr_t) x;
    if (adressX == adressY) {
        free(x);
    }
    free(x);
    return 0;
}

```

### 20051113-1 (memtrack)

```c
typedef unsigned long size_t;

void *malloc(size_t);

typedef struct { int Count; } Struct3;

int main() {
    Struct3 *p = malloc(sizeof(int) + 3 * sizeof(int));
    p->Count = 3;
    p = (void *)0;  // memory leak
    return 0;
}

```

## Reproduction Steps

```bash
# Theta BMC + MathSAT + bitvectors
theta-xcfa-cli --input benchmark.c --backend BMC --bmc-solver mathsat:latest \
  --arithmetic bitvector --property-value MEMSAFETY

# CPAchecker
cpachecker --config svcomp26--memorysafety.properties benchmark.c
```
