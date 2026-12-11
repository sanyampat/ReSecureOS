# Changelog

## v1.0.0-preview.1 — Research preview

A source-only research preview of the hardened Linux storage inspection, raw-image acquisition and recovery prototype.

### Engineering changes

- Hardened acquisition: reject incomplete reads and existing destinations; check hashing and output synchronization.
- Introduced device identity and mount-state checks. Sanitization execution is deliberately blocked in the hardened engine pending hardware safety validation.
- Hardened recovery output: bounded reads, exclusive file creation, streaming hashing, checked writes and failed-output cleanup.
- Fixed carving across buffer boundaries and added conservative format validation and confidence scoring.
- Replaced Sleuth Kit image I/O with a bounded RAII-based POSIX raw-image reader, removing that dependency and avoiding the observed third-party sanitizer failures.
- Modernized CMake, added non-destructive CTest suites, Python import smoke testing and GCC/Clang GitHub Actions checks with ASan/UBSan.
- Added a reproducible synthetic acquisition and SHA-256 benchmark with raw results and methodology.
- Documented architecture, limitations, contribution expectations and security reporting.

### Validation evidence

- 69 regression checks across four executable suites; Python import and benchmark smoke tests are separate.
- Benchmark Release build on Arch Linux: five CTest suites passed in 0.63 seconds.
- Intel Core i5-10300H, GCC 16.2.1, OpenSSL 4.1.1, tmpfs, five measured runs per workload: median SHA-256 throughput 376.69 MiB/s (16 MiB) and 347.74 MiB/s (64 MiB); median acquisition throughput 319.25 MiB/s and 298.81 MiB/s respectively. Peak process RSS 15.51 MiB. These are synthetic measurements, not physical-drive performance.
- See [benchmark methodology](docs/benchmarks/README.md) and [CI runs](https://github.com/sanyampat/ReSecureOS/actions) for evidence. Check CI for the release commit itself before publishing.

### Known limitations

- Not certified forensic software or a production evidence-handling tool. Use only authorized synthetic inputs for development and evaluation.
- Sanitization is disabled. Never bypass that policy using legacy backends or binaries.
- Regular raw images only; no filesystem-aware undelete, virtual-disk containers, fragmented reconstruction or complete file-format decoding. Heuristic matches do not establish validity.
- Interactive GUI and physical-device safety are not established by CI. Failed acquisitions may leave partial outputs.
- No redistribution license has been selected. Public visibility does not grant permission to redistribute or modify the code; confirm contributor rights and applicable terms before distribution.
