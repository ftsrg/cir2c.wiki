# Pipeline

## cir2c and cir-merge

- **cir2c** lowers ClangIR (CIR) to C.
- **cir-merge** merges the CIR modules of several TUs into one before translation. It is
  conservative: input outside its supported subset is rejected with a diagnostic, not merged
  approximately.
- Build against the ClangIR toolchain at `$CIR2C_LLVM_PREFIX`:
  ```bash
  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCIR2C_LLVM_PREFIX=/opt/cir
  cmake --build build --target cir2c cir-merge
  ```
  A prebuilt toolchain is the image `ghcr.io/ftsrg/cir2c-llvm:<revision in llvm-version.txt>`;
  build cir2c inside it.

### Two ways to translate several TUs

| Path | Command | Result |
|---|---|---|
| 1, per TU | `./run-cir2c.sh --tu-part ... tu.cpp tu.c` for each TU | C files that link: internal symbols are `static`, `linkonce`/`weak` become `__attribute__((weak))`, global constructors keep their attribute. Theta's multi-TU frontend (a `.yml` with several `input_files`) links them. |
| 2, merged | `./run-cir2c.sh --merge cir ... tu1.cpp tu2.cpp out.c` | clang emits unlowered CIR per TU, `cir-merge` merges it, the merged module is lowered once (calling convention), and cir2c emits one C file. |

```bash
CIR_MERGE_BIN=build/cir-merge CIR2C_BIN=build/cir2c \
  ./run-cir2c.sh --merge cir --include <header dir> file1.cpp file2.cpp out.c
```

Path 2 lowers after the merge because lowered modules do not compare equal: the temporaries of a
by-value parameter come in any order, and a class that is incomplete in one TU lowers another way.
Functions are named by their mangled symbols, since the readable names number overloads per
module and the same readable name could be another function in another TU.

The textual C merge (`--merge c`) is not used anywhere on these pages.

### What cir-merge accepts

Among other things, the merger:
- identifies clang's per-TU `anon.N` records by structure and renumbers them consistently;
- keeps one of several equivalent `linkonce_odr` / `weak_odr` / `available_externally`
  definitions;
- renames colliding TU-local symbols and their string-named references;
- adapts incomplete-array and no-prototype declarations to their definitions;
- treats RTTI and vtable placeholders, `cold` declarations and parameter hints as compatible
  with their definitions.

A real ODR divergence, such as a `linkonce_odr` function with different bodies in two TUs, is
rejected. jsoncpp was rejected for this reason with real libc++ (`std::string operator+`), and
merges with the operational models.

## Operational models of libc++

`libcxx-om/c++/v1/` ([cir2c#15](https://github.com/ftsrg/cir2c/pull/15)) holds replacement
headers for the parts of libc++ that are heavy to verify or that are compiled into the library
rather than defined in headers.

```bash
./run-cir2c.sh --std c++17 --no-externalize-std --include libcxx-om/c++/v1 input.cpp out.c
```

- `--include` becomes `-I`, and libc++ is passed as `-isystem`. A header with a model resolves to
  the model; every other header is real libc++.
- `--no-externalize-std` is required. Otherwise cir2c replaces the calls into the models with
  nondeterministic values.
- The models live in libc++'s own namespace with its template parameters, so they mix with real
  libc++ headers. `OM_DESIGN.md` in the repository describes each model and what it does not
  preserve.
- The release archive has no `libcxx-om/`; the models need a source checkout.

The first version of the models, and why it was replaced, is on
[Operational models](Operational-Models).

## Theta

Theta is the preferred verifier. The pages use two builds:

- **Theta 8.4.0**, the SV-COMP distribution, for the [small cases](Small-Multi-TU-Cases):
  ```bash
  java -Xss120m -Xmx4g -jar theta.jar --input out.i --svcomp --portfolio STABLE \
    --property valid-memsafety.prp --architecture LP64 --smt-home solvers
  ```
- **Theta 8.9.x** from the multi-TU branch [theta#648](https://github.com/ftsrg/theta/pull/648)
  and the PRs on top of it, for the real projects. Each page gives the configuration it used.
  It is built with `./gradlew :theta-xcfa-cli:shadowJar` (JDK 21).

Dump an XCFA without verifying:

```bash
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar --input-type C --input in.c --backend NONE \
  --enable-xcfa-serialization --output-directory out --architecture LP64 --no-inlining
```

The input can be a `.yml` whose `input_files` lists several C files, which the frontend links.
With `--use-cir2c` the files can be C++ sources, and Theta runs cir2c itself; `--cir2c-merge`
selects path 2, and `--cir2c-args` passes arguments to `run-cir2c.sh`.

## CPAchecker

CPAchecker 4.2.2 with the SMG memory-safety configuration is the second verifier:

```bash
cpachecker --config svcomp27--memorysafety.properties --spec valid-memsafety.prp out.i
```

The SV-COMP configuration avoids valid-memtrack false alarms on cir2c output.

## Inputs

- The property is `valid-memsafety.prp` from sv-benchmarks: valid-deref, valid-free and
  valid-memtrack.
- cir2c output is preprocessed (gnu11) before it goes to a verifier.
- Ground truth is AddressSanitizer: on the original C++ (native g++) and, where noted, on the
  translated C.
