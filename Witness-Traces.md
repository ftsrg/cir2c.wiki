# Witness Traces

Verifier verdicts from the current multi-TU experiments, re-confirmed
2026-10-27 on the current `cir-merge` binary. The full machine witness files
(GraphML / YAML) are emitted into each case's `out/` directory by the runner
(CPAchecker with `--option cpa.arg.compressWitness=false`; Theta emits a
violation witness).

## Experiment 1 — Theta, `uaf-virt` (use-after-free)

```
(SafetyResult Unsafe Trace length: 28)
(Property valid-deref)
success-result: BMC-Z3:new-true
```

The trace ends at the second `sq->area()` in `main.cpp` — the virtual call on
the freed `Square`.

## Experiment 8 — Theta, tinyxml2 `StrPair::SetStr` mutants

```
setstr_oob0: (SafetyResult Unsafe Trace length: 24)  (Property valid-deref)
  target setstr_oob0.c:11153:18   char t6328 = *ptr6327;   // _start[1] of new char[1]
setstr_df0:  (SafetyResult Unsafe Trace length: 30)  (Property valid-free)
  target setstr_df0.c:305:36      void operator_delete__(void* p0) { free(p0); }
```

The double free is reached the second time from `~StrPair` → `Reset()`. YAML excerpts
are on the [experiment page](Experiment-8-Theta-Memsafety-tinyxml2#witnesses).

## Experiment 10 — Micro XRCE-DDS Agent `InputMessage::get_raw_header`

### Theta (2026-11-12)

BMC on the `cwe125` harness (`mtu/cwe/ag/p2/cwe125/nosi.c`, configuration on the
[experiment page](Experiment-10-Theta-Library-Mode-Agent#verdict-on-cwe125-2026-11-12)):
`false(valid-deref)`. The violation witness:

```yaml
content:
  - segment:
    - waypoint:
        type: 'target'
        location:
          file_name: 'cwe125_nosi.c'
          line: 22829
          column: 22
        action: 'follow'
```

Line 22829 is `void* r10571 = memcpy(r10568, t10569, c10570);` with `c10570 = 8`. The end of the
concrete trace, in `eprosima__uxr__InputMessage__get_raw_header`:

| Variable | Value | Meaning |
|---|---|---|
| `t10564` | `1` | the session-id byte |
| `c10566` | `1` | `128 > session_id`: the 8-byte branch |
| `t10569` | `0xBB000000` | `buf_`, the start of its segment |
| `__theta_ptr_size[0xBB000000]` | `5` | size + 1: a 4-byte object |

The trace then fails the source check of the `memcpy`: offsets 4 to 7 are past the object.

### ASan (native ground truth)

A 4-byte message with `session_id = 1` (< 128), then `get_raw_header` copies 8 bytes from the
4-byte `buf_`.

```
ERROR: AddressSanitizer: heap-buffer-overflow
READ of size 8 at 0x7b59be7e0010 thread T0
    #0 in eprosima::uxr::InputMessage::get_raw_header(std::array<unsigned char, 8ul>&) InputMessage.hpp:214
    #1 in main h/cwe125.cpp:8
0x7b59be7e0014 is located 0 bytes after 4-byte region [0x7b59be7e0010,0x7b59be7e0014)
allocated by thread T0 here:
    #0 in operator new[](unsigned long)
    #1 in eprosima::uxr::InputMessage::InputMessage(unsigned char*, unsigned long) InputMessage.hpp:34
```

Client (`mtu/cwe/ag/h/cwe125.cpp`): `uint8_t raw[4] = {1,0,0,0}; InputMessage msg(raw, 4);
std::array<uint8_t, 8> h; msg.get_raw_header(h);`

## Experiment 2 — CPAchecker, `mtu-oob` (heap OOB read)

```
Verification result: FALSE. Property violation (valid-deref: invalid pointer
dereference in line 57) found by chosen configuration.
```

The counterexample ends at the translated `Buf::get(10)`, dereferencing
`data[10]` of a 4-element allocation.
