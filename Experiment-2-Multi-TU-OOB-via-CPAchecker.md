# Experiment 2 — Multi-TU C++ heap out-of-bounds, caught by CPAchecker

A two-TU C++ program with a user-defined buffer class and a constant-offset
out-of-bounds **read** is translated by cir2c (`cir-merge`) and the violation is
caught by **CPAchecker** (SMG). Theta misses it — see
[Experiment 4](Experiment-4-Theta-Memsafety-Soundness).

## Program (`cases/mtu-oob-vuln`, 2 TUs)

No STL, no anonymous types; the class is declared in a header, defined in one TU,
and used from another.

`buf.h`
```cpp
class Buf {
  int* data;
  int len;
public:
  void init(int n);
  void set(int i, int v);
  int get(int i);
  void done();
};
```

`buf.cpp`
```cpp
void Buf::init(int n) { data = (int*)malloc((unsigned long)n * sizeof(int)); len = n; }
void Buf::set(int i, int v) { data[i] = v; }
int  Buf::get(int i) { return data[i]; }   // VULN: no bounds check
void Buf::done() { free(data); }
```

`main.cpp`
```cpp
int main() {
  Buf b;
  b.init(4);
  b.set(0, 7);
  int x = b.get(10);        // out-of-bounds read: len == 4
  b.done();
  return x;
}
```

`cir-merge` merges the two TUs rc = 0; cir2c emits `struct Buf { ... }
__attribute__((packed))` with `Buf__init / set / get / done`.

## Results

| Tool | Verdict | Detail |
|------|---------|--------|
| **CPAchecker 4.2.2** (SMG) | **FALSE** `valid-deref` | invalid dereference at the translated `get(10)` |
| AddressSanitizer (original & translated) | heap-buffer-overflow | ground truth |
| Theta 8.4.0 | Safe *(miss)* | constant-offset OOB-read soundness gap → [theta#656](https://github.com/ftsrg/theta/issues/656) |

**Control** `cases/mtu-oob-fix` adds bounds checks. CPAchecker currently throws
an `IllegalArgumentException` on the fixed variant — a separate frontend issue
on that shape (see [Toolchain Limitations](Toolchain-Limitations)), not a
soundness problem.

## Why it matters

Multi-TU C++ with a user-defined class is verifiable end to end, and the heap
OOB is caught — by CPAchecker. That Theta reports **Safe** on the very same
translated C is what motivated the soundness finding in
[Experiment 4](Experiment-4-Theta-Memsafety-Soundness).

## Reproduce

Translate as in [Experiment 1](Experiment-1-Multi-TU-UAF-via-Theta), then:

```bash
cpachecker --config svcomp27--memorysafety.properties --spec valid-memsafety.prp merged.i
# => Verification result: FALSE. Property violation (valid-deref) ...
```
