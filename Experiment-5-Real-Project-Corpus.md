# Experiment 5 — Larger real-project corpus (in progress)

The cases in Experiments 1–2 are small by design, to isolate the multi-TU C++
pipeline. This page tracks running the **same cir-merge pipeline on larger real
projects**. Results below are **TODO**: each must be (re)produced with the
current `cir-merge` binary and a verifier before it is recorded here.

| Project | Lang | TUs | Status |
|---------|------|-----|--------|
| uriparser 0.9.5 (CVE-2021-46141, invalid free in `uriFreeUriMembers`/`uriMakeOwner`; fixed 0.9.6) | C | ~16 | **TODO** — re-run cir-merge + CPAchecker/Theta (ASan already reproduces the bad free on the translated C) |
| tinyxml2 10.1.0 | C++ | 2 | **TODO** — cir-merge succeeds (~23k lines) but the translated program segfaults; isolate whether this is a cir2c **translation** bug vs. a real fault |
| jsoncpp | C++ | 2 | merge rejected — see [Experiment 3](Experiment-3-cir-merge-Supported-Subset) |
| cpp-httplib | C++ | header-only | out of scope for multi-TU; full `httplib.h` currently exceeds cir2c (CIR x86_64 calling-convention lowering of a complex struct) |

Next corpora to add are tracked in the [Backlog](Backlog) (wolfSSH, Micro
XRCE-DDS Agent).

> Earlier wiki pages verified **hand-written single-file reimplementations** of
> some of these projects, not the projects themselves through the multi-TU
> merger. They were removed; this page replaces them with the real pipeline, run
> honestly as results land.
