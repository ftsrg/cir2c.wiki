# Toolchain Limitations

## cir2c / CIR Clang

1. **No C standard library headers** — CIR clang built without `climits`, `cstddef`, etc.
2. **`__builtin_mul_overflow`** — cir2c generates calls Theta doesn't recognize. Add stub manually.
3. **libc++ not available** — C++ code with `std::string`, `std::vector` cannot compile.
4. **Complex struct calling conventions** — CIR clang cannot lower `cir.func` for complex packed structs (nested `std::string`, `std::array`, bitfields). Example: `httplib::detail::NormalizedTarget` in cpp-httplib fails with `'cir.func' op x86_64 calling-convention lowering not yet implemented`.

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

## CBMC

| Limitation | Symptom | Workaround |
|------------|---------|------------|
| cir2c mangled names | Many spurious property failures | Filter results |
| `__attribute__((packed))` | Parser warnings | cir2c generates these |
| `__attribute__((aligned))` | Parser warnings | cir2c generates these |
| Large code (>1000 lines) | Many properties, slow | Reduce scope |

## ESbmc

| Limitation | Symptom | Workaround |
|------------|---------|------------|
| NOT CHECKED properties | Stops at first violation per property | Use `--full-counterexample` |
| cir2c output | Works but fewer properties than CBMC | Default settings |

## Theta BMC

| Limitation | Symptom | Workaround |
|------------|---------|------------|
| Function calls in cir2c output | **Crash** at `getMonolithicExpr:81` | Use simple code without function calls |
| Monolithic adapter | Only supports `StmtLabel`/`NopLabel` | Cannot verify cir2c output with calls |
| cir2c output | **Crash** before analysis | Use KIND or CEGAR instead |

**Theta BMC works for:** Simple code without function calls — `(SafetyResult Unsafe Trace length: 5)` on basic UAF.
**Theta BMC fails for:** Any cir2c output containing function calls (CallLabel, ReturnLabel, etc.).
