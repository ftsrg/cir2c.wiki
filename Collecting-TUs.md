# Collecting TUs from a build

How to get a `compile_commands.json` with CodeChecker and turn it into per-TU or merged CIR is in
the cir2c README, [5.8 Translate the units of a build](https://github.com/ftsrg/cir2c#58-translate-the-units-of-a-build)
(`scripts/compile-commands.py`, `run-cir2c.sh --emit-cir`; [cir2c#36](https://github.com/ftsrg/cir2c/pull/36) until it is merged).

## Micro XRCE-DDS Agent

The [Agent configuration](Real-Projects#reproduce) (Fast-CDR, then the Agent, both CMake with
Ninja) was built under `CodeChecker log` 6.29.3, with the Fast DDS stub as an extra `-I` in
`CMAKE_CXX_FLAGS`.

- The log has the Agent's 36 TUs, the same set as CMake's own `compile_commands.json`, and the
  10 Fast-CDR TUs, which [Real projects](Real-Projects) had listed by hand. The flags match
  CMake's, including the ones added through `CMAKE_CXX_FLAGS`.
- Per TU, with the build's own standards (`gnu++11` for most TUs) and `--externalize-std`, 45 of
  46 translate. `ProxyClient.cpp` fails on calling-convention lowering, see
  [Limitations](Limitations#clangir-and-cir2c).
- Merged: the CIR of all 46 TUs merges (108 MB of CIR), and the lowering of the merged module
  fails on `ProxyClient` in the same way. Without it (Fast-CDR, `message/`, `types/`: 15 TUs)
  the merged module translates to 74,513 lines of C.
- The models of `--no-externalize-std` need C++17. With `--std c++17`, 34 of 46 TUs still fail
  on the current models: `XRCETypes.hpp` uses `std::hex` and `std::dec`, which the `ostream-sink`
  model does not declare. The earlier `libcxx-om` models translated all 46 with `--tu-part`.
