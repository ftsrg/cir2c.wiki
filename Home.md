# cir2c Verification Experiments

This wiki documents memory safety verification experiments using the **cir2c** toolchain (ClangIR → C) combined with formal verifiers (**Theta**, **CPAchecker**).

## Table of Contents

### Toolchain
- [Toolchain Setup](Toolchain-Setup)
- [Toolchain Limitations](Toolchain-Limitations)

### Experiments
- [Experiment 1: Theta KIND Backend](Experiment-1-Theta-KIND-Backend)
- [Experiment 2: CPAchecker Real Code](Experiment-2-CPAchecker-Real-Code)
- [Experiment 3: SV-COMP Benchmarks](Experiment-3-SV-COMP-Benchmarks)
- [Experiment 4: CVE Reproduction](Experiment-4-CVE-Reproduction)
- [Experiment 5: C++ CVE via cir2c OM](Experiment-5-CPP-CVE-via-cir2c-OM)
- [Experiment 6: Verifier Comparison (CBMC, ESbmc, Theta BMC)](Experiment-6-Verifier-Comparison)

### Results
- [Results Summary](Results-Summary)
- [Witness Traces](Witness-Traces)

## Quick Links

- [cir2c repository](https://github.com/ftsrg/cir2c)
- [cir2c discussion #14](https://github.com/ftsrg/cir2c/discussions/14)
- [Theta repository](https://github.com/ftsrg/theta)
- [CPAchecker](https://cpachecker.sosy-lab.org/)
- [CBMC](https://www.cprover.org/cbmc/)
- [ESbmc](https://esbmc.github.io/)
- [SV-COMP benchmarks](https://github.com/sosy-lab/sv-benchmarks)
