<p align="center"><img src="assets/banner/resecureos-banner.svg" alt="ReSecureOS" width="100%"></p>

# ReSecureOS

Linux storage inspection, raw-image acquisition and file recovery research prototype. A modular C++17 core exposes native CLI tools and a Python/Tkinter interface through pybind11.

[![Linux CI](https://github.com/sanyampat/ReSecureOS/actions/workflows/ci.yml/badge.svg)](https://github.com/sanyampat/ReSecureOS/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![Platform](https://img.shields.io/badge/platform-Linux-lightgrey)

> **Research prototype, not a certified forensic or sanitization tool.** Sanitization execution is deliberately disabled in the hardened engine. Do not use legacy binaries or backend implementations to erase physical devices.

## Releases

See [releases](https://github.com/sanyampat/ReSecureOS/releases) and the [changelog](CHANGELOG.md). Research previews are intended for evaluation with synthetic inputs, not production or destructive use. For a reproducible build, check out the desired release tag before configuring CMake.

## Capabilities

| Module | Current functionality |
| --- | --- |
| Device inspection | Linux device discovery, metadata, capability and mount-state reporting |
| Acquisition | Streaming raw imaging, SHA-256, exclusive output creation, incomplete-read detection |
| Recovery | JPEG, PDF and ZIP signature carving from regular raw images, conservative validation and confidence scoring |
| Extraction | Bounded candidate reads, checked writes, hash metadata and destination collision protection |
| Sanitization | Capability inspection only; execution blocked pending hardware safety validation |
| Interfaces | Native CLI applications, Python bindings, Tkinter and optional FLTK UI |

## Architecture

```mermaid
flowchart TD
    UI[Python / Tkinter] --> Bind[pybind11]
    Bind --> Core[C++17 core]
    CLI[Native CLI / optional FLTK] --> Core
    Core --> Device[Device discovery]
    Core --> Acquire[Acquisition / SHA-256]
    Core --> Recover[Raw image recovery]
    Core --> Safety[Sanitization policy: blocked]
    Device --> Linux[Linux sysfs / device APIs]
    Acquire --> IO[POSIX I/O / OpenSSL]
    Recover --> Reader[Bounded POSIX raw reader]
```

See [architecture and engineering decisions](docs/architecture.md) for implementation details and limitations.

## Build

Requires Linux, a C++17 compiler, CMake 3.20+, and OpenSSL development headers. Python/pybind11 and FLTK are needed only for their respective interfaces.

**Arch Linux**

```sh
sudo pacman -S --needed base-devel git cmake ninja openssl python pybind11 tk
```

**Debian/Ubuntu**

```sh
sudo apt update
sudo apt install build-essential git cmake ninja-build libssl-dev python3-dev python3-tk pybind11-dev
```

```sh
git clone https://github.com/sanyampat/ReSecureOS.git
cd ReSecureOS
cmake -S . -B build-native -G Ninja -DCMAKE_BUILD_TYPE=Debug -DRESECURE_FLTK=OFF
cmake --build build-native --parallel 4
ctest --test-dir build-native --output-on-failure --no-tests=error
```

Use `-DRESECURE_PYTHON=OFF` to omit Python bindings, or install FLTK and enable `RESECURE_FLTK` for the optional native GUI. Sleuth Kit is no longer required.

Launch the Python interface without root privileges:

```sh
PYTHONPATH="$PWD/build-native/UI" python3 UI/ui.py
```

The import smoke test does not exercise interactive GUI functionality. Existing screenshots illustrate earlier interface versions and may differ from the hardened build.

## Testing and CI

The regression suite contains 69 checks across four executable suites: acquisition, device safety, recovery output and carving/raw-image I/O. The native build additionally registers a Python import smoke test. The opt-in benchmark build adds a separate smoke test.

```sh
cmake -S . -B build-sanitized -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DRESECURE_TESTS_ONLY=ON -DRESECURE_TEST_SANITIZERS=ON
cmake --build build-sanitized --parallel 4
ctest --test-dir build-sanitized --output-on-failure --no-tests=error
```

The GitHub Actions workflow builds native applications with GCC and runs regression tests with Clang ASan/UBSan on Ubuntu. Both jobs passed on hardening commit `57c5513`. No sanitizer suppressions were required. Tests are non-destructive; they do not establish hardware safety or forensic compliance. FLTK and interactive GUI behavior are outside CI coverage.

## Measured performance

Local Release benchmark on an Intel Core i5-10300H, Arch Linux, GCC 16.2.1 and OpenSSL 4.1.1. Five measured runs per workload after one warm-up.

| Workload | Median throughput (MiB/s) | Range (MiB/s) |
| --- | ---: | ---: |
| SHA-256, 16 MiB | 376.69 | 367.83–426.69 |
| SHA-256, 64 MiB | 347.74 | 303.61–374.32 |
| Acquisition, 16 MiB | 319.25 | 310.53–359.49 |
| Acquisition, 64 MiB | 298.81 | 245.95–306.74 |

Peak process RSS: 15,880 KiB (15.51 MiB). All five Release CTest suites passed in 0.63 s.

**Scope:** Synthetic regular files on `/tmp` (tmpfs); this is not SSD or physical-device throughput. Acquisition includes `fsync`; output size and SHA-256 are verified outside the timed region. Results are not a controlled comparison against an earlier version.

[Benchmark methodology and raw CSV](docs/benchmarks/README.md).

## Repository layout

```text
acquisition/    Streaming imaging and hashing
benchmarks/     Synthetic performance harness
device/         Device discovery and mount snapshots
recovery/       Raw reader, carving, validation and extraction
sanitization/   Capability inspection and blocked execution policy
apps/           Native applications
UI/             Python interface and bindings
tests/          Non-destructive regression suites
docs/           Architecture and benchmark evidence
.github/        Continuous integration
```

## Safety and limitations

- Only process data you are authorized to access. Use synthetic inputs for development.
- Regular raw images only: no filesystem-aware undelete, virtual-disk containers, split images or fragmented-file reconstruction.
- Header/footer matches are heuristic, not proof of file validity. ZIP CRC checks, full JPEG decoding and full PDF parsing are not implemented.
- An incomplete outer scan can return no candidates; the current API does not distinguish that failure from an image with no matches.
- Failed acquisitions can leave partial outputs. Never treat these as complete evidence. Recovery output directories must be trusted.
- Mount inspection covers the current namespace only; device ownership, swap, dependency and hardware command scope are not fully established.
- Do not use this prototype for production evidence handling or destructive hardware operations.

## Contributing and licensing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development checks and [SECURITY.md](SECURITY.md) for reporting safety issues. This repository is publicly visible; a redistribution license has not been selected. Confirm contributor rights and dependency compatibility before choosing one.
