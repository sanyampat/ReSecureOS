# Synthetic acquisition benchmark

Recorded on 11–12 December 2026 from the maintainer's local terminal output, after the POSIX reader refactor and application of Stage 5. The Stage 5 commit ID was not yet available when this report was prepared.

## Environment

- Arch Linux, x86-64; Intel Core i5-10300H, four cores/eight threads; 15 GiB total RAM.
- GCC 16.2.1, OpenSSL 4.1.1, CMake/Ninja Release build.
- `/tmp` on tmpfs (RAM-backed filesystem). CPU scaling, background activity and thermal conditions were not controlled.
- Whole-process peak RSS: 15,880 KiB (15.51 MiB). Release CTest: five of five suites passed, 0.63 s.

## Reproduce

```sh
cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DRESECURE_TESTS_ONLY=ON -DRESECURE_BENCHMARKS=ON
cmake --build build-bench --parallel 4
ctest --test-dir build-bench --output-on-failure --no-tests=error
./build-bench/acquisition-benchmark > benchmark-results.csv
```

Use a trusted writable `TMPDIR` with at least 130 MiB available. The harness generates private temporary regular files, uses one excluded warm-up and five measured repetitions at each size, and verifies output length and SHA-256 outside the timed region. Hashing repeatedly feeds a 1 MiB buffer; acquisition includes output synchronization. No root privileges or physical devices are required. RSS is emitted on stderr; CSV is emitted on stdout.

## Results

| Workload | Median MiB/s | Median ms | Min–max MiB/s |
| --- | ---: | ---: | ---: |
| SHA-256 16 MiB | 376.69 | 42.476 | 367.83–426.69 |
| Acquisition 16 MiB | 319.25 | 50.118 | 310.53–359.49 |
| SHA-256 64 MiB | 347.74 | 184.044 | 303.61–374.32 |
| Acquisition 64 MiB | 298.81 | 214.184 | 245.95–306.74 |

[Raw recorded CSV](i5-10300h-tmpfs.csv) contains all 20 measured rows. These results characterize synthetic warm-cache workloads, not physical-drive performance, low-latency trading performance or improvement over a baseline. Do not extrapolate to production workloads. For a controlled comparison, repeat with identical fixtures, compiler, CPU power settings and filesystem; report dispersion and all runs.
