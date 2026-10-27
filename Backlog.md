# Backlog

Next corpora and tasks for the multi-TU `cir-merge` pipeline.

## Candidate corpora

### wolfSSH — larger C corpus
- Repo: https://github.com/wolfSSL/wolfssh (SSH server/client library, C).
- Role: a larger **C** corpus to stress multi-TU cir-merge and verifier scaling.
- ⚠️ **"Without known CVEs" does not hold.** wolfSSH has numerous published CVEs,
  e.g. CVE-2024-2873 (server-side auth bypass, fixed 1.4.17), CVE-2025-11625
  (client host-authentication, ≤ 1.4.20), CVE-2022-32073 (SFTP RMDIR integer
  overflow, 1.4.7), plus several 2026 advisories. So wolfSSH is better framed as
  a **CVE-reproduction** target than as a CVE-free corpus. If a genuinely
  CVE-free large C corpus is wanted (e.g. to test false-positive resistance),
  pick a different project.

### eProsima Micro XRCE-DDS Agent — larger C++ corpus
- Repo: https://github.com/eProsima/Micro-XRCE-DDS-Agent (C++).
- Role: a larger **C++** corpus (multi-TU, no STL-avoidance) for cir-merge.
- ⚠️ **"Without known CVEs" does not hold.** Two DoS CVEs are reported against
  v3.0.1: CVE-2025-63547 (crafted packet via the MTU-length field) and
  CVE-2025-63548 (invalid value in a Boolean field). Both are crafted-packet DoS
  and may double as memory-safety reproduction targets. Its Fast DDS dependency
  carries further CVEs.

Both "no known CVE" premises were checked on 2026-10-27 and did not hold; see the
per-project notes above.

## Pipeline tasks (carried over)

- Re-run **uriparser 0.9.5** (CVE-2021-46141, invalid free, ~16 C TUs) through cir-merge +
  CPAchecker / Theta and record verdicts
  ([Experiment 5](Experiment-5-Real-Project-Corpus)).
- Isolate the **tinyxml2** translated-program segfault (suspected cir2c
  translation bug).
- Extend cir-merge's supported subset toward STL-heavy C++ (jsoncpp: attribute
  classification for `cold`; equivalent-`linkonce_odr` handling for divergent
  `std::string operator+`).
- Capture full machine witnesses for Experiments 1–2
  ([Witness Traces](Witness-Traces)).
