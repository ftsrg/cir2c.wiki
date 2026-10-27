# Experiment 1 — Multi-TU C++ use-after-free, caught by Theta

**Headline result.** A two-translation-unit C++ program whose only fault is a
use-after-free *through a virtual call* is translated to C by cir2c (with
`cir-merge` joining the two TUs), and the memory-safety violation is caught by
**Theta itself** — the preferred verifier — end to end.

## Program (`cases/uaf-virt`, 2 TUs)

Abstract base with a pure virtual method, a derived type in an anonymous
namespace, heap allocation through a factory, and a use-after-free via a virtual
call after `delete`. The object's life crosses the TU boundary.

`shape.h`
```cpp
#pragma once
struct Shape {
  virtual ~Shape();
  virtual int area() const = 0;
};
Shape *make_square(int side);
```

`square.cpp`
```cpp
#include "shape.h"
Shape::~Shape() {}
namespace {
struct Square : Shape {
  int s;
  explicit Square(int s) : s(s) {}
  int area() const override { return s * s; }
};
}
Shape *make_square(int side) { return new Square(side); }
```

`main.cpp`
```cpp
#include "shape.h"
int main() {
  Shape *sq = make_square(3);
  int a = sq->area();
  delete sq;
  return a + sq->area() == 18 ? 0 : 1;  // use after free: virtual call on a freed object
}
```

The `Square` is constructed in `square.cpp` (`make_square`) and freed then
re-used in `main.cpp`; the second `sq->area()` dispatches through the vtable of
a destroyed, freed object.

## Pipeline

```
square.cpp ─┐ clang++ -emit-cir
main.cpp  ─┘        │
                    ▼
          two CIR modules ──cir-merge──▶ one CIR module ──cir2c──▶ merged.c ──Theta──▶ Unsafe
```

`cir-merge` merges the two TUs with **rc = 0**: the anonymous-namespace
`Square`, its vtable, and the cross-TU `make_square` / `Shape::~Shape`
references are all inside its supported subset.

## Results

| Tool | Verdict | Detail |
|------|---------|--------|
| **Theta 8.4.0** (svcomp, STABLE) | **Unsafe** `(Property valid-deref)` | trace length 28, winning config **BMC-Z3:new-true**, ~34 s, deterministic (re-confirmed) |
| AddressSanitizer (original C++) | heap-use-after-free | ground truth |
| AddressSanitizer (cir2c-translated C) | heap-use-after-free | translation preserves the fault |

**Control** `cases/ok-virt` is identical except `main` does not use `sq` after
`delete`; Theta reports **Safe** — no false alarm.

## Why it matters

- Genuinely **multi-TU** (the object's lifetime crosses the TU boundary) and
  genuinely **C++** (abstract base, pure virtual, `override`,
  anonymous-namespace derived type, `new` / `delete`, virtual dispatch).
- The **preferred** verifier (Theta), not only the CPAchecker fallback, catches
  it — with both the Unsafe case and the Safe control correct.

## Reproduce

```bash
# build cir2c + cir-merge (CI method; needs the ClangIR toolchain at $CIR2C_LLVM_PREFIX)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCIR2C_LLVM_PREFIX=/opt/cir
cmake --build build --target cir2c cir-merge

# translate the 2 TUs with the CIR merger
CIR_MERGE_BIN=build/cir-merge CIR2C_BIN=build/cir2c \
  ./run-cir2c.sh --merge cir --include cases/uaf-virt \
  cases/uaf-virt/square.cpp cases/uaf-virt/main.cpp merged.c

# preprocess (gnu11) and run Theta (preferred)
theta.jar --input merged.i --svcomp --portfolio STABLE \
  --property valid-memsafety.prp --architecture LP64 --smt-home solvers
# => (SafetyResult Unsafe Trace length: 28) (Property valid-deref)   [BMC-Z3:new-true]

# ground truth
g++ -fsanitize=address cases/uaf-virt/*.cpp -o orig && ./orig   # heap-use-after-free
```
