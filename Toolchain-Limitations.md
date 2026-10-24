# Toolchain Limitations

## cir2c / CIR Clang

1. **No C standard library headers** — CIR clang built without `climits`, `cstddef`, etc.
2. **`__builtin_mul_overflow`** — cir2c generates calls Theta doesn't recognize. Add stub manually.
3. **libc++ not available** — C++ code with `std::string`, `std::vector` cannot compile.

## Theta

| Limitation | Symptom | Workaround |
|------------|---------|------------|
| Pointer-to-pointer (`T **`) | Monolithic adapter crash | Avoid double pointers |
| `memset`/`memcpy` | ClassCastException | Replace with manual loops |
| `#define` macros | Parser errors | Use `enum` |
| While loops in malloc/free | TIMEOUT | Bounded for loops |
| Large arrays (>16) | TIMEOUT | Reduce sizes |
| Z3 legacy interpolation | "theory not supported" | Use MathSAT + bitvectors |
| CEGAR + MathSAT model parsing | AssertionError | Use BMC + bitvectors |

**Working patterns:** Simple malloc/free, no struct pointers, no loops, no memset/memcpy, no #define, no pointer-to-pointer, under 200 lines.

## CPAchecker

| Limitation | Symptom | Workaround |
|------------|---------|------------|
| cir2c function prototypes | valid-memtrack false positives | Use direct C code |
| `#define` macros | Not supported | Use `enum` |
| NULL representation | Parser issues | Use `(void*)0` |
| Large arrays (>256) | UNKNOWN | Reduce sizes |
| Stack buffer overflows | Hard to detect | SMG is heap-focused |

## Comparison: Theta vs CPAchecker

| Feature | Theta (BMC+MathSAT) | CPAchecker (SMG) |
|---------|---------------------|------------------|
| Pointer-to-pointer | ❌ | ✅ |
| memset/memcpy | ❌ | ✅ |
| While loops | ❌ | ✅ |
| Struct field access | ❌ | ✅ |
| Linked list traversal | ❌ | ✅ |
| #define macros | ❌ | ❌ |
| Large arrays (>16) | ❌ | ⚠️ UNKNOWN |
| C++ via cir2c | ✅ (simple) | ✅ (via cir2c→C) |
| Interpolation | ✅ KIND | ✅ CEGAR |
| Bitvector arithmetic | ✅ MathSAT | ✅ Built-in |
