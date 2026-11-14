# Small multi-TU cases

Three small programs, built to isolate the multi-TU C++ pipeline: a use-after-free through a
virtual call, a heap over-read in a user-defined class, and the minimal C program that came out of
the second. All are merged with `cir-merge` (path 2 of the [Pipeline](Pipeline)); cir-merge
accepts every one of them.

Files: [`artifacts/cases/`](Artifacts#small-multi-tu-cases).

## Use-after-free through a virtual call (`uaf-virt`)

An abstract base with a pure virtual method, a derived type in an anonymous namespace, allocation
through a factory in one TU, and a virtual call on the freed object in the other.

[`shape.h`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/shape.h)
```cpp
#pragma once
struct Shape {
  virtual ~Shape();
  virtual int area() const = 0;
};
Shape *make_square(int side);
```

[`square.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/square.cpp)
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

[`main.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/main.cpp)
```cpp
#include "shape.h"
int main() {
  Shape *sq = make_square(3);
  int a = sq->area();
  delete sq;
  return a + sq->area() == 18 ? 0 : 1;  // use after free: virtual call on a freed object
}
```

| Tool | Verdict |
|---|---|
| **Theta 8.4.0**, `--svcomp --portfolio STABLE` | **Unsafe**, valid-deref, trace length 28, config BMC-Z3:new-true, about 34 s, deterministic |
| ASan, original C++ | heap-use-after-free |
| ASan, translated C | heap-use-after-free |

The trace ends at the second `sq->area()`, the virtual call on the freed `Square`. The control
`ok-virt` is the same program without the use after `delete`; Theta reports **Safe**.

Translated C: [`merged.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/merged.c),
preprocessed input to Theta: [`merged.vf.i`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/merged.vf.i),
Theta's witness: [`witness.yml`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/uaf-virt/witness.yml).

```bash
CIR_MERGE_BIN=build/cir-merge CIR2C_BIN=build/cir2c \
  ./run-cir2c.sh --merge cir --include cases/uaf-virt \
  cases/uaf-virt/square.cpp cases/uaf-virt/main.cpp merged.c
# preprocess (gnu11), then
theta.jar --input merged.i --svcomp --portfolio STABLE \
  --property valid-memsafety.prp --architecture LP64 --smt-home solvers
```

## Heap over-read in a user-defined class (`mtu-oob-vuln`)

No STL and no anonymous types. The class is declared in a header, defined in one TU and used from
the other.

```cpp
// buf.h
class Buf {
  int* data;
  int len;
public:
  void init(int n);
  void set(int i, int v);
  int get(int i);
  void done();
};
// buf.cpp
void Buf::init(int n) { data = (int*)malloc((unsigned long)n * sizeof(int)); len = n; }
void Buf::set(int i, int v) { data[i] = v; }
int  Buf::get(int i) { return data[i]; }   // no bounds check
void Buf::done() { free(data); }
// main.cpp
int main() {
  Buf b;
  b.init(4);
  b.set(0, 7);
  int x = b.get(10);        // out-of-bounds read: len == 4
  b.done();
  return x;
}
```

| Tool | Verdict |
|---|---|
| **CPAchecker 4.2.2** (SMG) | **FALSE**, valid-deref, line 57 of the preprocessed input: the read in the translated `Buf::get` |
| ASan, original and translated | heap-buffer-overflow |
| Theta 8.4.0 | Safe: **wrong**, see below |

Files: [sources](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/buf.cpp)
([`buf.h`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/buf.h),
[`main.cpp`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/main.cpp)),
[`merged.vf.i`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/merged.vf.i)
(the verifier input), CPAchecker's
[witness](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/cpachecker-witness.graphml.gz)
(GraphML, gzip) and
[counterexample as C](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/mtu-oob-vuln/cpachecker-counterexample.c).

The control `mtu-oob-fix` adds bounds checks. CPAchecker throws `IllegalArgumentException` on it,
a frontend problem on that shape and not a verdict.

## Theta 8.4.0 misses a constant-offset heap over-read ([theta#656](https://github.com/ftsrg/theta/issues/656))

Theta 8.4.0 answered Safe on `mtu-oob-vuln`. Minimised, the reproducer is
[`oob.c`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/cases/theta-oob-mintest/oob.c):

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

Theta 8.4.0 (`--svcomp --portfolio STABLE`) answers **Safe**, deterministically, with
`--memory-model` multi or flat and any `--memory-init`. CPAchecker answers FALSE and ASan reports
a heap-buffer-overflow. With the same winning configuration, Theta does answer Unsafe on a null
dereference, a use-after-free and a free of a non-heap object. So the instrumentation works and
BMC explores; the bound check of an offset into a validly based heap pointer was not encoded.

It is distinct from the related issues: #551 is about bitvectors (this uses integers), #596
over-reports, and #570, #654 and #571 are other shapes.

Theta 8.9.4 with the flat memory model catches this shape: the tinyxml2 mutant `setstr_oob0`
on the [tinyxml2](tinyxml2) page is a constant-offset heap read.
