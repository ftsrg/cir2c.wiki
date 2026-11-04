# Experiment 7 — A real multi-TU STL project through Theta's frontend

**Result (2026-11-05).** Theta parses [Micro XRCE-DDS Agent](https://github.com/eProsima/Micro-XRCE-DDS-Agent)
v3.0.2 with Fast-CDR, 47 C++ translation units that use the STL, and dumps an XCFA
through both pipelines. **Nothing was verified.** This experiment is about the frontend:
it says the program parses and that the XCFA looks right, not that any verdict can be
obtained from it.

| Path | Pipeline |
|---|---|
| 1 | cir2c on each TU with `--tu-part` → Theta's multi-TU C frontend links the C files |
| 2 | clang per TU (unlowered CIR) → `cir-merge` → one calling-convention lowering → cir2c → Theta's regular C frontend |

Branches: [theta#648](https://github.com/ftsrg/theta/pull/648),
[cir2c#13](https://github.com/ftsrg/cir2c/pull/13),
[cir2c#15](https://github.com/ftsrg/cir2c/pull/15). Operational models: on.

## Results

Theta: `--backend NONE --enable-xcfa-serialization --no-inlining --separate-float-cells --memory-model bytes --arithmetic bitvector`, heap 8 GB.

| Project | Path | C lines | Procedures | Locations | Edges | Dump time |
|---|---|---:|---:|---:|---:|---:|
| Agent + Fast-CDR (47 TUs) | 1 | 459,225 | 6,441 | 267,441 | 330,562 | 11 min |
| Agent + Fast-CDR (47 TUs) | 2 | 359,752 | 6,444 | 268,386 | 331,942 | 12 min |
| tinyxml2 10.1.0 (2 TUs) | 1 | 24,026 | 493 | 6,468 | 7,620 | 2 min |
| tinyxml2 10.1.0 (2 TUs) | 2 | 23,166 | 493 | 6,468 | 7,620 | 2 min |
| jsoncpp (4 TUs) ⚠️ | 1 | 61,991 | 776 | 11,822 | 14,596 | 31 s |
| jsoncpp (4 TUs) ⚠️ | 2 | 53,841 | 777 | 11,824 | 14,597 | 42 s |

⚠️ jsoncpp needs the unsound `--no-call-conv-lowering`, see [Limits](#limits). It shows
that it parses, and nothing about its behaviour.

Effect of the models on the Agent, path 2:

| | real libc++ | models |
|---|---:|---:|
| Functions in the merged C | 14,109 | 8,160 |
| Lines in the merged C | 503,089 | 359,752 |
| cir2c on all TUs | 3 min | 21 s |

The Agent's own code and Fast-CDR are about 199,000 of the 324,000 lines in function
bodies with the models, so that part is the program and not the library.

## What was checked, and how

**Execution against native builds** (per-TU C, linked with gcc):

| Program | Result |
|---|---|
| tinyxml2 `xmltest`, its own test suite | Pass 517, Fail 0; output the same as native, apart from a timing line |
| `test/om/containers.cpp`, the models across all containers, smart pointers, `function`, streams, a thread, exceptions | same as native |
| A 2-TU test of statics with the same name, cross-TU exceptions, vtables, constructors | same as native |

**Linking the Agent.** The 47 per-TU C files compile and link with gcc without a duplicate
symbol. The 90 undefined symbols left are libc, sockets, pthreads and a few runtime
symbols (`steady_clock::now`, `this_thread::sleep_for`, `terminate`, RTTI of `std`).

**The Agent was not executed against a native build.** The linked binary ends with exit
code 1 on `--help`, without a crash, and that is all that was run: most of the program
needs sockets and a clock that have no body here.

**Regression suites**, cir2c CI on #13 against the PR's earlier baseline:

| Suite | Baseline | Now |
|---|---|---|
| LLVM SingleSource, passed / timed out | 1002 / 8 | 1003 / 1 |
| LLVM SingleSource no-externalize-std, passed / timed out | 1004 / 6 | 1004 / 1 |
| LLVM MultiSource, CIR merge, passed | 8 of 10 | 8 of 10 |
| LLVM MultiSource, C merge, failed | 4 | 4 (same count; `--merge c` is not used here) |
| Integration, passed | 47 of 50 | 50 of 53 (3 new tests) |

The LLVM SingleSource suite with the models has 17 mismatches, all of them tests that compare
what they print to `cout` or `cerr`, which the models discard by design (see `OM_DESIGN.md`).

`cir-merge` tests: 74 of 74, with 3 new ones. Theta: Linux, macOS and Windows tests pass;
new `MultiTranslationUnitTest` 9 of 9.

### Manual inspection of the XCFA

Read by hand on the dumps, against the source:

- **`main`** first calls the 36 `_GLOBAL__sub_I_*` constructors of the TUs that have them,
  then `AgentInstance::getInstance`, `create(argc, argv)` and `run`, as
  `microxrce_agent.cpp` says. Each call is followed by a branch on `__cir_exc_active`.
- **Linkage (path 1).** On the 2-TU test, `static int counter` of each TU has its own cell:
  `bump` of one TU is `(deref 0 222) += 10`, of the other `(deref 0 152) += 1`, as in the
  source. Their `bump` functions are `_ZL4bumpv__tu0` and `__tu1`. 284 procedures of the Agent
  are renamed apart in this way. Exception state and external globals are shared.
- **Bit-level code.** `FramingIO::update_crc` has the expected zero extensions and `bvxor`.
- **By-value classes.** `SeqNum` operators receive coerced `u16` arguments, written to
  temporaries and read back as the class.
- **Threads.** 17 `start` labels, all with a real start routine, among them
  `create_agent_thread` for each transport. Mutexes are lowered to Theta's symbolic form.
- **Unknown calls** that end up as havocs: `poll`, `bind`, `recvfrom`, `sendto`, `tcgetattr`,
  `__dynamic_cast`, `__assert_fail`, `__cxa_atexit` and so on, about 470 sites of 84,000
  calls. This list is the surface a verification run would over-approximate.
- **The two paths against each other.** 6,299 of about 6,440 procedures have the same edge
  count in both. The sizes that differ are close (2554 against 2566, 1327 against 1333), from
  lowering each TU separately against lowering once. On tinyxml2 the totals are identical.

## What had to change

### Theta ([#648](https://github.com/ftsrg/theta/pull/648))

The PR parsed each file on its own and combined the results. That cannot work for real
code: each file had to have a `main`, what each file uses was pruned per file, and a global
shared between files became separate variables, so that references to it dangled.

`FunctionVisitor.visitTranslationUnits` now does what a linker does:

- One file-scope name table, so an external name is one variable, initialised by the unit
  that defines it (`extern` declarations leave its type alone).
- Internal names that also occur in another unit are renamed on the tokens, before any
  visitor runs: every occurrence of the identifier in that file, which cannot change the
  meaning of the file.
- Struct tags and typedefs per unit, as units can give a tag different members; a call
  reads the return type from the calling unit's own declaration.
- What is used is computed across all units, from `main`.
- A strong definition wins over weak ones, otherwise the first one. A unit can still refer
  to its definition that lost.
- `__attribute__((constructor))` functions are called on entry to `main`, by priority and
  then in unit order.

CLI: a `.yml` with several `input_files`; `--use-cir2c` then runs cir2c per TU, and
`--cir2c-merge` uses `cir-merge` instead; `--cir2c-args`; `--no-inlining`;
`--separate-float-cells`. A failing `run-cir2c.sh` now stops Theta, its exit code used to be
ignored.

Frontend: `__builtin_{add,sub,mul}_overflow`, `clz`/`ctz`, `ceil`/`floor`/`trunc`, casts to
`__builtin_va_list`, `_Thread_local` (single-threaded only, as for `__thread`), hexadecimal
`long double` constants, `&(p->buf)[i]` through width-preserving casts.

Speed: many passes walked the whole program once per procedure. With thousands of
procedures that dominated, and it was also what ran out of memory. `SimplifyExprsPass`,
`StringLiteralInitPass`, `UnusedVarPass`, `InlinedProcedureRemovalPass` and the mutex passes
now scan once per phase or per program, and `SimplifyExprsPass` keeps no per-edge copy of
every constant. The dump went from being killed at 13 GB to 12 minutes at 8 GB.

### cir2c ([#13](https://github.com/ftsrg/cir2c/pull/13))

`--tu-part` makes output that really links: internal symbols are `static`, `linkonce` and
`weak` are `__attribute__((weak))`, global constructors have the attribute, exception state
is shared, and constructor aliases and explicit instantiations are kept for other units.
**Functions are named by their mangled symbols**: the readable names number overloads per
module (`X__X_2`), so the same name could be another function in another TU.

`--merge cir` merges unlowered CIR and lowers the merged module once. Lowered modules do not
compare equal: the temporaries of a by-value parameter come in any order, and a parameter
class that is incomplete in one TU lowers another way.

`cir-merge`: RTTI and vtable placeholders against their definition, `cold` declarations, and
parameter hints no longer count as an ODR difference.

Bugs found by running real code, all of which silently changed behaviour:

| Bug | Effect |
|---|---|
| An exception caught by a `try` ran the destructors of objects outside the `try` too | use after free and double free after every caught exception |
| A `return` in a nested scope consumed the cleanups of the path that does not return | missing destructors |
| A virtual call took the vtable from the first argument, a hidden result pointer when the function returns a class | crash |
| `", const"` was removed from the whole input, also from string literals | wrong strings |

Also: handlers for `cir.atomic.*` (to `__atomic_*`), `cir.is_fp_class`, `cir.modf`; indirect
calls go through a function pointer variable, which Theta can dispatch on; guards of
function-local statics; a quadratic print on every operation (900 s → 35 s on one TU).

### Operational models ([#15](https://github.com/ftsrg/cir2c/pull/15))

The models of [Experiment 6](Experiment-6-Operational-Models) failed on real projects. They
lived in `namespace std` beside libc++, so mixing them with any libc++ header broke (0 of 47
Agent TUs compiled), and 64-element arrays made `map` unsound. They are rewritten: they are
in libc++'s own namespace with its template parameters, shadow only what is heavy or
compiled, and everything else stays libc++. See `OM_DESIGN.md` in the repository for each
model and for what it does not preserve. Now 47 of 47 Agent TUs compile, in 21 s.

## Limits

- **Agent configuration.** `UAGENT_FAST_PROFILE=OFF` (CED middleware only), no logger, P2P or
  SocketCAN. So Fast DDS and spdlog are not in the program. `Root.cpp` includes a Fast DDS
  header unconditionally, so it gets a small stub of it.
- **`--no-inlining`.** Procedures stay separate: full inlining is exponential on this call
  graph. It is untested which analyses can work on such an XCFA; this is the first question
  for verification.
- **Indirect calls dispatch by arity only.** A virtual call wrapper has up to 347 candidates.
  Sound, and imprecise; a filter by signature would help verification a lot.
- **`--memory-model bytes` is required.** Fast-CDR views `short` through `char*`.
  `--separate-float-cells` is needed with it: a float then does not alias the bytes that
  overlap it, which Theta otherwise refuses for good reason.
- **Calling-convention lowering.** ClangIR cannot lower some by-value classes yet, for
  example `Json::Value` with its union member. `--no-call-conv-lowering` gets past it and is
  **unsound**: an object with a move constructor is passed as a bitwise copy, so the caller
  destroys it too. jsoncpp's translated test runner crashes on this, so its XCFAs above are
  parse results only. The real-libc++ Agent hits the same limit.
- **Real libc++ Agent, path 2.** Theta refuses `pthread_create` when the start routine is a
  variable, which libc++'s wrapper makes it. The models call it directly.
- **Virtual inheritance.** cir2c does not lower construction tables (VTTs): such a program
  crashes when translated. The Agent has none; the stream models avoid it.
- **Per-TU lowering (path 1).** If a by-value parameter's class is incomplete in a TU, the
  prototype there differs. This is harmless, as that TU cannot call the function, only name
  it in a vtable.
- **`_Thread_local`** in a program with threads is refused by Theta. The Agent with the models
  has none.
- **Machine.** The 16 GB memory limit is shared with other jobs. Several runs were OOM-killed
  when others used it, which says nothing about the tools.

## Reproduce

```bash
# Toolchain and tools: see Toolchain Setup. Sources: Agent v3.0.2, Fast-CDR 2.3.x.
cmake -S Fast-CDR -B build-fastcdr -G Ninja -DCMAKE_INSTALL_PREFIX=$PWD/prefix \
  -DBUILD_SHARED_LIBS=OFF -DCMAKE_CXX_STANDARD=17 && cmake --build build-fastcdr --target install
cmake -S Micro-XRCE-DDS-Agent -B build-agent -G Ninja -DUAGENT_SUPERBUILD=OFF \
  -DUAGENT_FAST_PROFILE=OFF -DUAGENT_CED_PROFILE=ON -DUAGENT_P2P_PROFILE=OFF \
  -DUAGENT_DISCOVERY_PROFILE=ON -DUAGENT_LOGGER_PROFILE=OFF -DUAGENT_SOCKETCAN_PROFILE=OFF \
  -DUAGENT_BUILD_EXECUTABLE=OFF -DUAGENT_USE_SYSTEM_FASTCDR=ON -DCMAKE_PREFIX_PATH=$PWD/prefix \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DBUILD_SHARED_LIBS=OFF
```

The TUs are the 36 of `build-agent/compile_commands.json`, `microxrce_agent.cpp`, and the 10
of `Fast-CDR/src/cpp` (`Cdr`, `CdrSizeCalculator`, `FastBuffer`, `FastCdr`, `exceptions/*`,
`helpers/memory_helpers`). Their `-I` flags go to `--cflag`, and a stub directory with
`fastdds/dds/domain/DomainParticipantFactory.hpp` is added for `Root.cpp`.

```bash
OM="--std c++17 --no-externalize-std --include libcxx-om/c++/v1"
FLAGS="--no-inlining --separate-float-cells --memory-model bytes --arithmetic bitvector"
DUMP="--input-type C --backend NONE --enable-xcfa-serialization --output-directory out --architecture LP64"

# Path 1, one TU at a time, then list the C files in tus.yml as input_files
./run-cir2c.sh $OM --tu-part --cflag -I... tu.cpp tu.c
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar $DUMP --input tus.yml $FLAGS

# Path 2
./run-cir2c.sh $OM --merge cir --cflag -I... tu1.cpp tu2.cpp ... merged.c
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar $DUMP --input merged.c $FLAGS

# Both from Theta: a .yml that lists the C++ sources
java ... $DUMP --input src.yml $FLAGS --use-cir2c --cir2c-dir CIR2C --cir2c-args "$OM"
java ... $DUMP --input src.yml $FLAGS --use-cir2c --cir2c-merge --cir2c-dir CIR2C --cir2c-args "$OM"
```

The two `--use-cir2c` forms were run on the 2-TU test (the same 148 procedures, 895 locations
and 927 edges from both), not on the Agent, whose TUs were translated with their own flags.

`--use-cir2c` runs every TU with one set of arguments, so per-file flags need the first form.

## Next

1. Run an analysis on one of these XCFAs: which backends take a non-inlined XCFA of this size?
2. Filter indirect call candidates by signature.
3. Run the Agent's translation against a native build, with models of the clock and sockets.
4. Teach Theta `pthread_create` through a variable, for real libc++.
5. VTTs in cir2c, then a shared `basic_ios` in the stream models.
