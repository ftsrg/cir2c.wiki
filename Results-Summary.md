# Results Summary

## Across All Experiments

| Experiment | Verifier | Projects | Bugs Found | False Positives | Missed |
|------------|----------|----------|------------|-----------------|--------|
| 1: Theta KIND | Theta KIND + Z3 | 9 synthetic | 9/9 confirmed | 0 | 0 |
| 1b: MathSAT | Theta BMC + MathSAT | 9 synthetic | 4 Safe, 4 Unsafe, 3 TIMEOUT | 0 | 0 |
| 2: CPAchecker real code | CPAchecker SMG | 10 real projects | 0 (all Safe) | 0 | N/A |
| 3: SV-COMP | Theta + CPAchecker | 9 benchmarks | 4 Theta, 9 CPAchecker | 1 (Theta) | 2 (Theta) |
| 4: CVE reproduction | CPAchecker SMG | 4 CVEs | 4/4 confirmed | 0 | 0 |
| 5: C++ CVE via OM | CPAchecker SMG | 1 C++ CVE | 1/1 confirmed | 0 | 0 |

## Key Conclusions

1. **Theta KIND** works for simple patterns but is limited by Z3 legacy solver
2. **Theta BMC + MathSAT + bitvectors** extends to loops and arrays, but not pointer-to-pointer or memset
3. **CPAchecker SMG** is the most capable: handles pointer-to-pointer, while loops, memset/memcpy, struct fields, linked lists
4. **Well-tested projects are Safe**: jansson, mbedtls, pugixml, jwt-cpp, mosh, crc32c, libmemory, nanomsg
5. **CVEs are reproducible**: Both CPAchecker and ASan independently confirm known vulnerabilities
6. **C++ via cir2c OM** works for class-based UAF patterns without libc++ dependency

## Dead Ends to Avoid

- **CEGAR + MathSAT + bitvectors**: MathSAT eager BV solver doesn't support proof generation
- **CEGAR + MathSAT model parsing**: AssertionError at SmtLibItpSolver.extractModel for complex encodings
- **Theta + pointer-to-pointer**: Monolithic adapter crashes on `T **` types
- **Theta + memset/memcpy**: ClassCastException in MemoryFunctionsPass
- **cir2c + libc++ headers**: CIR clang built without system C headers
- **CPAchecker + cir2c output**: valid-memtrack false positives from prototype mismatches
