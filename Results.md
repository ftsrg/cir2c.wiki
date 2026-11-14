# Results

Every verdict on these pages. ✓ agrees with ASan, ✗ disagrees. Unknown and timeouts are not
verdicts. Configurations are on the linked pages.

## Small multi-TU cases ([page](Small-Multi-TU-Cases))

| Program | Bug | Theta 8.4.0 | CPAchecker 4.2.2 | ASan |
|---|---|---|---|---|
| `uaf-virt` (2 TUs) | use after free through a virtual call | **Unsafe** ✓ | — | heap-use-after-free |
| `ok-virt` (2 TUs) | none | **Safe** ✓ | — | clean |
| `mtu-oob-vuln` (2 TUs) | heap over-read | Safe ✗ ([theta#656](https://github.com/ftsrg/theta/issues/656)) | **FALSE** ✓ | heap-buffer-overflow |
| `mtu-oob-fix` (2 TUs) | none | — | crash | clean |
| `theta-oob-mintest` | heap over-read | Safe ✗ ([theta#656](https://github.com/ftsrg/theta/issues/656)) | **FALSE** ✓ | heap-buffer-overflow |

## tinyxml2 `StrPair::SetStr` ([page](tinyxml2))

Theta 8.9.4 and the branches of the page.

| Harness | BMC, inlined | CEGAR EXPL, not inlined | ASan |
|---|---|---|---|
| `setstr0`, per TU | **Safe** ✓ 680 s | **Safe** ✓ 12 s | clean |
| `setstr0`, cross-TU path 1 | **Safe** ✓ 774 s | **Safe** ✓ 9 s | clean |
| `setstr0`, cross-TU path 2 | **Safe** ✓ 613 s | **Safe** ✓ 13 s | clean |
| `setstr_oob0`, per TU | **Unsafe** valid-deref ✓ | **Unsafe** valid-deref ✓ | heap-buffer-overflow |
| `setstr_oob0`, cross-TU path 1 | **Unsafe** valid-deref ✓ | — | heap-buffer-overflow |
| `setstr_df0`, per TU | **Unsafe** valid-free ✓ | **Unsafe** valid-free ✓ | double-free |
| `setstr_leak0`, per TU | Unknown (memcleanup check) | Unknown | leak |

CWE grid, 10 mutants and 2 safe variants: Theta 9 Unsafe ✓, 2 Safe ✓, 1 Unknown (leak), no wrong
verdict. CPAchecker 9 ✓, 1 missed ✗, 1 false alarm ✗, 1 crash.

## Micro XRCE-DDS Agent ([page](Micro-XRCE-DDS-Agent))

| Harness | Theta | CPAchecker 4.2.2 | ASan |
|---|---|---|---|
| `cwe125`: `get_raw_header` over-read, 8 TUs, 22,897 lines | **Unsafe** valid-deref ✓ (BMC, one line checked) | UNKNOWN | heap-buffer-overflow |
| `cwe121`: constructor `memcpy` over-read | timeout (CEGAR EXPL) | **FALSE** ✓ | stack-buffer-overflow |
| `im`, `safe0`: safe parser harnesses | no verdict / timeout | UNKNOWN | clean |
| other CWE mutants | not run | UNKNOWN | each flagged |

## Libraries under a most general client ([page](Function-Contracts))

| Library | Theta | Correct |
|---|---|---|
| toy `Buf`, `safe.yml` | **Safe** (PRED_CART, integer, flat), with contracts | ✓ |
| toy `Buf`, `bad.yml` (`head()` on an empty buffer) | **Unsafe** | ✓ |
| Agent API (constructor, `get_raw_header`, destructor) | no verdict | — |

## Frontend ([page](Real-Projects))

| Project | TUs | Parses (path 1 / path 2) |
|---|---:|---|
| Agent + Fast-CDR | 47 | yes / yes |
| tinyxml2 | 2 | yes / yes |
| jsoncpp | 4 | only with the unsound `--no-call-conv-lowering` |

## Wrong verdicts found and fixed

Theta answered wrongly on the way, and each is fixed or filed: the struct returned by value, the
typed indirect-call filter under bitvectors, the unbounded bump allocator, the static COI order,
and the 8.4.0 heap over-read. See [Theta defects found](Theta-Defects-Found).
