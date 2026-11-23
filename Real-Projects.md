# Real projects through Theta's frontend

Real multi-TU C++ projects, translated by cir2c and parsed by Theta into an XCFA, through both
multi-TU paths of the [Pipeline](Pipeline). This page is about the frontend: the programs parse
and the XCFA was checked by hand against the source. Verification of two of them is on
[tinyxml2](tinyxml2) and [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent).

## Corpus

| Project | Language | TUs | Status |
|---|---|---:|---|
| [Micro XRCE-DDS Agent](https://github.com/eProsima/Micro-XRCE-DDS-Agent) v3.0.2 + Fast-CDR | C++ | 47 | parses through both paths; a real bug verified on an 8-TU part, see [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent) |
| tinyxml2 10.1.0 | C++ | 2 | parses through both paths; its test suite passes translated; Safe proof of `StrPair::SetStr`, see [tinyxml2](tinyxml2) |
| jsoncpp | C++ | 4 | parses only with the unsound `--no-call-conv-lowering`, see [Limits](#limits) |
| uriparser 0.9.5 (CVE-2021-46141) | C | 15 | not run yet, see [Next steps](Next-Steps#uriparser-095) |
| cpp-httplib | C++ | header only | out of scope for multi-TU; `httplib.h` exceeds the CIR calling-convention lowering |

## XCFA sizes

Theta: `--backend NONE --enable-xcfa-serialization --no-inlining --separate-float-cells
--memory-model bytes --arithmetic bitvector`, heap 8 GB, operational models on.

| Project | Path | C lines | Procedures | Locations | Edges | Dump time |
|---|---|---:|---:|---:|---:|---:|
| Agent + Fast-CDR | 1 | 459,225 | 6,441 | 267,441 | 330,562 | 11 min |
| Agent + Fast-CDR | 2 | 359,752 | 6,444 | 268,386 | 331,942 | 12 min |
| tinyxml2 | 1 | 24,026 | 493 | 6,468 | 7,620 | 2 min |
| tinyxml2 | 2 | 23,166 | 493 | 6,468 | 7,620 | 2 min |
| jsoncpp ⚠️ | 1 | 61,991 | 776 | 11,822 | 14,596 | 31 s |
| jsoncpp ⚠️ | 2 | 53,841 | 777 | 11,824 | 14,597 | 42 s |

About 199,000 of the Agent's 324,000 lines in function bodies are the Agent and Fast-CDR, not the
library models.

## What was checked

- **Linking.** The 47 per-TU C files of the Agent compile and link with gcc without a duplicate
  symbol. The 90 undefined symbols left are libc, sockets, pthreads and a few runtime symbols
  (`steady_clock::now`, `this_thread::sleep_for`, `terminate`, RTTI of `std`). The linked Agent
  was not run against a native build: it needs sockets and a clock that have no body here.
- **Execution.** tinyxml2's translated test suite and the model tests match native runs, see
  [Operational models](Operational-Models#current-models). A 2-TU test of statics with the same
  name, cross-TU exceptions, vtables and constructors matches native too.
- **The XCFA, by hand:**
  - `main` first calls the 36 `_GLOBAL__sub_I_*` constructors, then
    `AgentInstance::getInstance`, `create(argc, argv)` and `run`, as `microxrce_agent.cpp` says.
    Each call is followed by a branch on `__cir_exc_active`.
  - Path 1 linkage: on the 2-TU test, `static int counter` of each TU has its own memory cell,
    and their `bump` functions are `_ZL4bumpv__tu0` and `__tu1`. 284 Agent procedures are renamed
    apart this way. Exception state and external globals are shared.
  - `FramingIO::update_crc` has the expected zero extensions and `bvxor`; `SeqNum` operators
    receive coerced `u16` arguments.
  - 17 thread `start` labels, each with a real start routine. Mutexes are in Theta's symbolic form.
  - About 470 of 84,000 calls are unknown functions that become havocs: `poll`, `bind`,
    `recvfrom`, `sendto`, `tcgetattr`, `__dynamic_cast`, `__cxa_atexit` and so on.
  - The two paths: 6,299 of about 6,440 procedures have the same edge count in both, and the
    others are close (2554 against 2566), from lowering per TU against lowering once. On tinyxml2
    the totals are identical.
- **Regression suites** (cir2c CI on [cir2c#13](https://github.com/ftsrg/cir2c/pull/13)):
  LLVM SingleSource 1003 passed, 1 timeout (before: 1002 and 8); integration 50 of 53;
  `cir-merge` tests 74 of 74. Theta's `MultiTranslationUnitTest` 9 of 9.

## What it took

### Theta ([theta#648](https://github.com/ftsrg/theta/pull/648))

`FunctionVisitor.visitTranslationUnits` links the units the way a linker does:
- one file-scope name table, so an external name is one variable, initialised by the unit that
  defines it;
- internal names that also occur in another unit are renamed on the tokens, before any visitor
  runs;
- struct tags and typedefs per unit, as units can give a tag different members; a call reads the
  return type from the calling unit's own declaration;
- reachability from `main` across all units;
- a strong definition wins over weak ones, otherwise the first;
- `__attribute__((constructor))` functions run on entry to `main`, by priority and then in unit
  order.

CLI: `--use-cir2c`, `--cir2c-merge`, `--cir2c-args`, `--no-inlining`, `--separate-float-cells`.
A failing `run-cir2c.sh` now stops Theta.

Frontend: `__builtin_{add,sub,mul}_overflow`, `clz`/`ctz`, `ceil`/`floor`/`trunc`, casts to
`__builtin_va_list`, `_Thread_local` (single-threaded only), hexadecimal `long double` constants,
`&(p->buf)[i]` through width-preserving casts.

Speed: several passes walked the whole program once per procedure. `SimplifyExprsPass`,
`StringLiteralInitPass`, `UnusedVarPass`, `InlinedProcedureRemovalPass` and the mutex passes now
scan once per phase. The Agent dump went from being killed at 13 GB to 12 minutes in 8 GB.

### cir2c ([cir2c#13](https://github.com/ftsrg/cir2c/pull/13))

`--tu-part` output that links, `--merge cir` on unlowered CIR, and functions named by their
mangled symbols (see [Pipeline](Pipeline)). Bugs found by running real code, each of which
silently changed behaviour:

| Bug | Effect |
|---|---|
| an exception caught by a `try` ran the destructors of objects outside the `try` too | use after free and double free after every caught exception |
| a `return` in a nested scope consumed the cleanups of the path that does not return | missing destructors |
| a virtual call took the vtable from the first argument, which is a hidden result pointer when the function returns a class | crash |
| `", const"` was removed from the whole input, string literals included | wrong strings |

Also: `cir.atomic.*` (to `__atomic_*`), `cir.is_fp_class`, `cir.modf`; indirect calls through a
function pointer variable, which Theta can dispatch on; guards of function-local statics; a
quadratic print on every operation (900 s → 35 s on one TU).

## Limits

- **Agent configuration.** `UAGENT_FAST_PROFILE=OFF` (CED middleware only), no logger, P2P or
  SocketCAN, so Fast DDS and spdlog are not in the program. `Root.cpp` includes a Fast DDS header
  unconditionally and gets a small stub of it.
- **`--no-inlining`.** Full inlining is exponential on this call graph.
- **Indirect calls dispatch by arity.** A virtual call wrapper of the Agent has up to 347
  candidates: sound and imprecise.
- **`--memory-model bytes`** is required: Fast-CDR views `short` through `char*`.
  `--separate-float-cells` goes with it.
- **Calling-convention lowering.** ClangIR cannot lower some by-value classes yet, such as
  `Json::Value` with its union member. `--no-call-conv-lowering` gets past it and is **unsound**:
  an object with a move constructor is passed as a bitwise copy and destroyed twice. jsoncpp's
  translated test runner crashes on this, so its XCFAs are parse results only.
- **Real libc++ Agent, path 2.** Theta refuses `pthread_create` when the start routine is a
  variable, which libc++'s wrapper makes it.
- **Virtual inheritance.** Before commit `48be3ff` (on `icse27-camera-ready`), cir2c did not lower VTTs.
- **`_Thread_local`** in a program with threads is refused by Theta.

## Reproduce

```bash
# Sources: Agent v3.0.2, Fast-CDR 2.3.x
cmake -S Fast-CDR -B build-fastcdr -G Ninja -DCMAKE_INSTALL_PREFIX=$PWD/prefix \
  -DBUILD_SHARED_LIBS=OFF -DCMAKE_CXX_STANDARD=17 && cmake --build build-fastcdr --target install
cmake -S Micro-XRCE-DDS-Agent -B build-agent -G Ninja -DUAGENT_SUPERBUILD=OFF \
  -DUAGENT_FAST_PROFILE=OFF -DUAGENT_CED_PROFILE=ON -DUAGENT_P2P_PROFILE=OFF \
  -DUAGENT_DISCOVERY_PROFILE=ON -DUAGENT_LOGGER_PROFILE=OFF -DUAGENT_SOCKETCAN_PROFILE=OFF \
  -DUAGENT_BUILD_EXECUTABLE=OFF -DUAGENT_USE_SYSTEM_FASTCDR=ON -DCMAKE_PREFIX_PATH=$PWD/prefix \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DBUILD_SHARED_LIBS=OFF
```

The TUs are the 36 of `build-agent/compile_commands.json`, `microxrce_agent.cpp`, and the 10 of
`Fast-CDR/src/cpp` (`Cdr`, `CdrSizeCalculator`, `FastBuffer`, `FastCdr`, `exceptions/*`,
`helpers/memory_helpers`). Their `-I` flags go to `--cflag`.

```bash
OM="--std c++17 --no-externalize-std --include libcxx-om/c++/v1"
FLAGS="--no-inlining --separate-float-cells --memory-model bytes --arithmetic bitvector"
DUMP="--input-type C --backend NONE --enable-xcfa-serialization --output-directory out --architecture LP64"

# Path 1: one TU at a time, then list the C files in tus.yml as input_files
./run-cir2c.sh $OM --tu-part --cflag -I... tu.cpp tu.c
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar $DUMP --input tus.yml $FLAGS

# Path 2
./run-cir2c.sh $OM --merge cir --cflag -I... tu1.cpp tu2.cpp ... merged.c
java -Xss512m -Xmx8g -jar theta-xcfa-cli-all.jar $DUMP --input merged.c $FLAGS
```

`--use-cir2c` (with or without `--cir2c-merge`) runs every TU with one set of arguments. It was
run on the 2-TU test, where both forms give the same 148 procedures, 895 locations and 927 edges;
the Agent's TUs need their own flags and were translated with the commands above.
