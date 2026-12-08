# Collecting TUs from a build

cir2c needs each TU with the preprocessor flags its build used (`-I`, `-D`, `-include`, `-std`).
CodeChecker's build logger records them from any build system, not only CMake: it preloads a
library into the build and logs every compiler call into a `compile_commands.json`.

```bash
pip install codechecker                       # 6.29.3 was used here
CodeChecker log -b "<the usual build command>" -o compile_commands.json
```

- It catches compilers called from scripts and wrappers (e.g. `x86_64-linux-gnu-g++-15` from a
  variable), and keeps `-U` and quoted defines (`-DTAG="x y"`).
- Response files (`@flags.rsp`) are logged unexpanded, and paths stay relative to the entry's
  `directory`.
- Log only the build step if possible: a logged CMake configure step adds its compiler probes
  (`CMakeFiles/.../CompilerId*`, `TryCompile-*`).
- Compilations that fail are still logged.
- Only compilations are logged. Which TUs are linked into which binary or library is not in the
  file; the TUs of one program still have to be chosen for the multi-TU paths.

## From the log to cir2c

[`ccdb2cir2c.py`](https://raw.githubusercontent.com/wiki/ftsrg/cir2c/artifacts/collect/ccdb2cir2c.py)
prints one `run-cir2c.sh` command per TU. It keeps `-I -isystem -iquote -idirafter -include -D -U`
and the TU's `-std`, expands response files, makes paths absolute, and skips CMake probes and
duplicates. Arguments after `--` go to every `run-cir2c.sh` call.

```bash
# in a cir2c checkout; path 1 with the operational models
python3 ccdb2cir2c.py compile_commands.json out --std c++17 \
  -- --tu-part --no-externalize-std --include libcxx-om/c++/v1 > translate.sh
sh translate.sh
```

- The operational models need C++17: `--std c++17` overrides the build's standard. Without the
  models (real libc++) the build's own standard can be kept.
- The flags are the build's, so a release build passes `-DNDEBUG` and its `assert`s are gone.
  `--drop-ndebug` keeps them.
- The C files of one program then go into a `tus.yml` (path 1), or the same flags go to
  `--merge cir` (path 2); see [Pipeline](Pipeline#two-ways-to-translate-several-tus).

## Micro XRCE-DDS Agent

The [Agent configuration](Real-Projects#reproduce) (Fast-CDR, then the Agent, both CMake with
Ninja) was built under `CodeChecker log`, with the Fast DDS stub as an extra `-I` in
`CMAKE_CXX_FLAGS`.

- The log has the Agent's 36 TUs, the same set as CMake's own `compile_commands.json`, and the
  10 Fast-CDR TUs, which [Real projects](Real-Projects) had listed by hand. The flags match
  CMake's, including the ones added through `CMAKE_CXX_FLAGS`.
- With `--std c++17` and the operational models, cir2c (`closed-world-devirtualization`,
  `047130d`) translates all 46 TUs with `--tu-part`.
- With the build's own standards (`gnu++11` for most TUs) and real libc++, 45 of 46 translate.
  `ProxyClient.cpp` fails on calling-convention lowering, see
  [Limitations](Limitations#clangir-and-cir2c). With the build's standards, the operational
  models fail on 43 TUs.
