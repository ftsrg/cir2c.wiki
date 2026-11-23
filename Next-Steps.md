# Next steps

## Verification of the Agent

1. **Shrink the model.** Write the bv129 pointer-size ghost only for stores that can hold a
   pointer; slice away the exception paths; slice the TUs to what the API under test reaches. See
   [Micro XRCE-DDS Agent](Micro-XRCE-DDS-Agent#what-did-not-scale).
2. **Supply predicates instead of learning them.** The size and offset predicates are known
   (`size(buf_) = len_`, `cur ≤ begin + len`). A closed ARG is a proof regardless of where its
   predicates came from.
3. **A memory model with integer offsets and sizes but byte contents**, so that the predicates
   live in theories SMTInterpol can interpolate.
4. **An environment model of the receive path**: transport stubs that return arbitrary packets,
   to verify the Agent as a program rather than as a library.
5. **Contract-based verification**: [Contract-based library verification](Contract-Based-Library-Verification).

## Frontend and translation

1. Filter indirect-call candidates by signature, soundly under bitvector arithmetic.
2. Run the Agent's translation against a native build, with models of the clock and sockets.
3. Teach Theta `pthread_create` through a variable, for real libc++.
4. A shared `basic_ios` in the stream models. cir2c lowers VTTs from commit `48be3ff` on `icse27-camera-ready`.
5. Name the TU's C file in witnesses from the multi-TU frontend.

## Corpora

### uriparser 0.9.5

CVE-2021-46141, an invalid free in `uriFreeUriMembers`/`uriMakeOwner`, fixed in 0.9.6. ASan
already reproduces the bad free on translated C; cir-merge and a verifier have not been run.

- Source: tag `uriparser-0.9.5`, 15 C TUs under `src/`. Each `.c` includes itself once per
  character width (`URI_PASS_ANSI` / `URI_PASS_UNICODE`), so every TU defines both the `…A` and
  `…W` symbols.
- Only `UriMemory.c` has an unguarded `#include <config.h>`. A minimal header
  (`#define PACKAGE_VERSION "0.9.5"`, with `HAVE_REALLOCARRAY` and `HAVE_WPRINTF` undefined)
  satisfies it and selects uriparser's portable `reallocarray`.
- Staging: the 15 `src/*.c`, the five private `src/*.h`, the minimal `config.h` and a driver
  `main.c` in one directory, with `--cflag -I<checkout>/include`.
- The driver must reproduce the CVE under ASan before any verdict is recorded; take the trigger
  from NVD or the 0.9.6 fix. The repository `ChangeLog` entry "Use-after-free in out-of-memory
  code of uriMakeOwner" is a different, 2015 bug (0.8.3, SF.net #28).

### wolfSSH

A larger C corpus ([wolfSSL/wolfssh](https://github.com/wolfSSL/wolfssh)). It has published
CVEs, for example CVE-2024-2873 (server authentication bypass, fixed in 1.4.17), CVE-2025-11625
(client host authentication, up to 1.4.20) and CVE-2022-32073 (SFTP RMDIR integer overflow,
1.4.7), so it fits CVE reproduction rather than false-alarm resistance.

### Micro XRCE-DDS Agent CVEs

Two denial-of-service CVEs are reported against v3.0.1: CVE-2025-63547 (crafted packet through the
MTU-length field) and CVE-2025-63548 (invalid value in a Boolean field). Both may serve as
memory-safety reproduction targets once the receive path is modelled.
