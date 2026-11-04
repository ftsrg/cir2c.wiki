# Experiment 5 — Larger real-project corpus (in progress)

The cases in Experiments 1–2 are small by design, to isolate the multi-TU C++
pipeline. This page tracks running the **same cir-merge pipeline on larger real
projects**. Results below are **TODO**: each must be (re)produced with the
current `cir-merge` binary and a verifier before it is recorded here.

| Project | Lang | TUs | Status |
|---------|------|-----|--------|
| uriparser 0.9.5 (CVE-2021-46141, invalid free in `uriFreeUriMembers`/`uriMakeOwner`; fixed 0.9.6) | C | ~16 | **TODO** — re-run cir-merge + CPAchecker/Theta (ASan already reproduces the bad free on the translated C) |
| tinyxml2 10.1.0 | C++ | 2 | translated per TU, its test suite passes 517 of 517 with the same output as native; parses through both pipelines — see [Experiment 7](Experiment-7-Multi-TU-STL-XCFA) |
| jsoncpp | C++ | 4 | merges and parses with the models, needs the unsound `--no-call-conv-lowering` — see [Experiment 7](Experiment-7-Multi-TU-STL-XCFA) |
| Micro XRCE-DDS Agent v3.0.2 + Fast-CDR | C++ | 47 | parses through both pipelines, not verified — see [Experiment 7](Experiment-7-Multi-TU-STL-XCFA) |
| cpp-httplib | C++ | header-only | out of scope for multi-TU; full `httplib.h` currently exceeds cir2c (CIR x86_64 calling-convention lowering of a complex struct) |

## uriparser 0.9.5 — preparation notes (2026-10-27, not yet translated)

Groundwork for the uriparser row above. The cir-merge / verifier run itself is
**still TODO** — no translation or verification was performed yet; only the
source was fetched and characterised.

- **Source:** tag `uriparser-0.9.5`, 15 C translation units under `src/`
  (`UriCommon.c`, `UriParse.c`, `UriMemory.c`, `UriResolve.c`, …).
- **Build shape (matters for staging):**
  - Each `.c` self-includes once per character width, compiling an ANSI and a
    Unicode pass in the *same* TU (`URI_PASS_ANSI` / `URI_PASS_UNICODE`, driven by
    `<uriparser/UriDefsConfig.h>`). So 15 files, but each defines both the `…A`
    and `…W` symbols — the merge sees the doubled symbol set.
  - Only `UriMemory.c` has an **unguarded** `#include <config.h>`. A minimal
    generated header (`#define PACKAGE_VERSION "0.9.5"`, with `HAVE_REALLOCARRAY`
    and `HAVE_WPRINTF` left undefined) satisfies it; leaving `HAVE_REALLOCARRAY`
    undefined selects uriparser's portable `reallocarray` emulation and avoids a
    glibc dependency.
  - Public API is `<uriparser/*.h>` (needs `-I <checkout>/include`); the five
    private headers are quote-included from `src/`.
- **Staging recipe for `bin/run_case.sh`:** copy the 15 `src/*.c`, the five
  private `src/*.h`, and a minimal `config.h` into one case dir, add a driver
  `main.c`, and pass `--cflag -I<checkout>/include`. The runner compiles every
  `*.c` in the dir as the TU set and merges with the current `cir-merge`.
- **Open question — exact CVE trigger:** CVE-2021-46141 (invalid free, fixed in
  0.9.6) must be reproduced by a driver that first confirms the fault under ASan,
  before any verifier verdict is recorded. Take the precise trigger from NVD / the
  upstream 0.9.6 fix commit. ⚠️ Do **not** conflate it with the repo `ChangeLog`
  entry *"Use-after-free in out-of-memory code of uriMakeOwner"* — that is the
  **2015, v0.8.3** bug (SF.net #28), a separate and much older issue.

Next corpora to add are tracked in the [Backlog](Backlog) (wolfSSH, Micro
XRCE-DDS Agent).

> Earlier wiki pages verified **hand-written single-file reimplementations** of
> some of these projects, not the projects themselves through the multi-TU
> merger. They were removed; this page replaces them with the real pipeline, run
> honestly as results land.
