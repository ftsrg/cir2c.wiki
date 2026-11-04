# Toolchain Setup

## cir2c + cir-merge

- **cir2c** lowers ClangIR (CIR) to C. **cir-merge** merges several TUs' CIR into
  one module before translation (conservative; rejects out-of-subset input).
- Build (CI method), against the ClangIR toolchain at `$CIR2C_LLVM_PREFIX`:
  ```bash
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCIR2C_LLVM_PREFIX=/opt/cir
  cmake --build build --target cir2c cir-merge
  ```
- Multi-TU run:
  ```bash
  CIR_MERGE_BIN=build/cir-merge CIR2C_BIN=build/cir2c \
    ./run-cir2c.sh --merge cir file1.cpp file2.cpp out.c
  ```
  (`--merge c`, the textual merge, is not used in these experiments.)
- One TU of several, for a linker or Theta's multi-TU frontend:
  ```bash
  ./run-cir2c.sh --tu-part --no-externalize-std --include libcxx-om/c++/v1 tu.cpp tu.c
  ```
- A prebuilt toolchain with everything is the image
  `ghcr.io/ftsrg/cir2c-llvm:<the revision in llvm-version.txt>`; build cir2c inside it.

## Dumping an XCFA

```bash
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar --input-type C --input in.c --backend NONE \
  --enable-xcfa-serialization --output-directory out --architecture LP64 --no-inlining
```

The input can be a `.yml` with several `input_files`, which the frontend links. See
[Experiment 7](Experiment-7-Multi-TU-STL-XCFA). Theta needs JDK 21 to build.

## Theta (preferred verifier)

- **Theta 8.4.0**, svcomp distribution (`theta.jar`, `lib/`, `solvers/`):
  ```bash
  java -Xss120m -Xmx4g -jar theta.jar --input out.i \
    --svcomp --portfolio STABLE --property valid-memsafety.prp \
    --architecture LP64 --smt-home solvers
  ```
  Winning config on the UAF case: **BMC-Z3:new-true**.

## CPAchecker (fallback)

- **CPAchecker 4.2.2**, SMG memory-safety config:
  ```bash
  cpachecker --config svcomp27--memorysafety.properties \
    --spec valid-memsafety.prp out.i
  ```

## Inputs

- Property: `valid-memsafety.prp` (valid-deref / valid-free / valid-memtrack),
  from sv-benchmarks.
- cir2c output is preprocessed (gnu11) before the verifier; some cases need
  small stubs (e.g. for `__builtin_*`) — see the case runners.
