> **Stage 2 safety hold:** Sanitization through the rebuilt engine is deliberately disabled. Mount inspection is diagnostic and limited to the current mount namespace; it does not establish exclusive device ownership, active swap/holder status or controller command scope. Do not run old packaged binaries or invoke low-level sanitizer classes directly. Rebuild from source before using inspection or acquisition. Physical-device operations and compliance are not validated.

> **Recovery output integrity:** extraction supports regular raw image files only; use a trusted, private case directory. Existing outputs are never overwritten. Unverified/corrupt candidates and out-of-bounds ranges are refused. Partial candidates can still be exported but are not validated files. SHA-256 describes the extracted byte stream, not forensic authenticity or a complete format check.

<p align="center">
  <img src="assets/banner/resecureos-banner.svg" alt="ReSecureOS" width="100%">
</p>

<h1 align="center">
  <img src="assets/logo/resecureos-logo.svg" alt="ReSecureOS logo" width="28" valign="middle">
  ReSecureOS
</h1>

<p align="center">
  <strong>Recover · Acquire · Verify · Resecure</strong>
</p>

<p align="center">
  Linux research prototype for digital forensics, data recovery,
  forensic acquisition, and secure storage sanitization.
</p>

<p align="center">

![Linux](https://img.shields.io/badge/Platform-Linux-orange?style=for-the-badge)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue?style=for-the-badge)
![Python](https://img.shields.io/badge/Python-3-yellow?style=for-the-badge)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?style=for-the-badge)
![OpenSSL](https://img.shields.io/badge/Crypto-OpenSSL-red?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Active%20Development-green?style=for-the-badge)

</p>

---

# About

**ReSecureOS** is a Linux-based research prototype designed for
working with storage devices across the complete forensic lifecycle.

The project combines:

- Storage device discovery
- Device metadata inspection
- Forensic acquisition
- Disk imaging
- SHA-256 evidence hashing
- Deleted-file recovery
- File carving
- File validation
- Confidence scoring
- Recovered-file classification
- Capability-driven storage sanitization
- NVMe sanitization
- ATA sanitization
- SCSI sanitization
- Generic block-level clearing
- Post-operation verification
- Evidence manifests
- Audit information
- Linux graphical workflows

ReSecureOS is built around a modular **C++17 core** with a
**Python/Tkinter interface** connected through **pybind11**.

The long-term goal is to provide a portable Linux environment that can
perform forensic and storage-security operations independently of the
host operating system.

---

# Why ReSecureOS?

Storage devices require different approaches depending on their
hardware, interface, capabilities, and intended operation.

A conventional one-size-fits-all approach is not appropriate for every
storage technology.

ReSecureOS therefore follows a **capability-driven architecture**.

```text
                         Storage Device
                               │
                               ▼
                       Device Discovery
                               │
                               ▼
                       Safety Inspection
                               │
                  ┌────────────┴────────────┐
                  │                         │
                  ▼                         ▼
          Forensic Workflow          Sanitization
                  │                         │
                  ▼                         ▼
          Evidence Acquisition      Capability Probe
                  │                         │
                  ▼                ┌────────┼────────┐
              Disk Image           │        │        │
                  │                ▼        ▼        ▼
                  ▼              NVMe     ATA      SCSI
             SHA-256              │        │        │
                  │                └────────┼────────┘
                  ▼                         │
            File Recovery                   ▼
                  │                   Verification
                  └──────────┬──────────────┘
                             │
                             ▼
                       Audit / Report
```

---

# Core Features

## Device Discovery

ReSecureOS discovers block storage devices through Linux system
interfaces and provides a unified representation of each device.

Device information can include:

* Device path
* Vendor
* Model
* Serial number
* Capacity
* Logical sector size
* Physical sector size
* Rotational state
* Bus type
* Media type
* Mount state

Example:

```text
Device      : /dev/sdb
Model       : VMware Virtual Disk
Serial      : -
Capacity    : 3.00 GiB
Bus         : SATA
Media       : HDD
Status      : SAFE
```

---

# Forensic Acquisition

The acquisition subsystem provides controlled disk imaging for
forensic workflows.

```text
Source Drive
     │
     ▼
Device Inspection
     │
     ▼
Write Protection
     │
     ▼
Disk Imaging
     │
     ▼
SHA-256 Hash
     │
     ▼
Evidence Manifest
     │
     ▼
Forensic Image
```

Acquisition metadata can include:

* Source device
* Device model
* Serial number
* Image destination
* Image size
* SHA-256 hash
* Acquisition status
* Timestamp
* Write-protection state

The intended workflow is to preserve the original evidence and perform
subsequent analysis against the acquired image.

---

# Data Recovery

ReSecureOS provides a modular recovery pipeline for analyzing disk
images and identifying potentially recoverable files.

```text
Disk Image
    │
    ▼
File Carving
    │
    ▼
File Validation
    │
    ▼
Confidence Scoring
    │
    ▼
File Classification
    │
    ▼
Recovered Files
```

Recovered candidates can contain:

| Field        | Description                             |
| ------------ | --------------------------------------- |
| File Type    | Detected file format                    |
| Start Offset | Location where the candidate begins     |
| End Offset   | Location where the candidate ends       |
| Size         | Recovered size                          |
| Validation   | Whether the candidate passes validation |
| Confidence   | Recovery confidence level               |
| Category     | Classification such as Images/Documents |
| Output Path  | Recovery destination                    |
| SHA-256      | Hash of the recovered file              |

Example:

```text
Type        : JPEG
Size        : 2.0 KB
Status      : VALID
Confidence  : MEDIUM
Category    : Images
```

---

# Secure Storage Sanitization

ReSecureOS contains a capability-driven sanitization architecture
designed to select an appropriate method based on the storage device.

```text
                         Target Drive
                              │
                              ▼
                        Safety Checks
                              │
                              ▼
                     Capability Detection
                              │
              ┌───────────────┼───────────────┐
              │               │               │
              ▼               ▼               ▼
            NVMe             ATA             SCSI
              │               │               │
              ▼               ▼               ▼
        NVMe Sanitizer   ATA Sanitizer   SCSI Sanitizer
              │               │               │
              └───────────────┼───────────────┘
                              │
                              ▼
                         Verification
                              │
                              ▼
                         Audit Result
```

Supported sanitizer architecture includes:

* NVMe sanitization
* ATA sanitization / secure erase mechanisms
* SCSI sanitization
* Generic block-level clearing

The system should not assume that every device supports the same
sanitization mechanism.

---

# Sanitization Assurance

ReSecureOS distinguishes between different levels of sanitization
assurance.

### CLEAR

A logical sanitization operation such as block-level overwriting.

### PURGE

A stronger device-level sanitization mechanism intended to provide
greater protection against recovery.

ReSecureOS does **not** claim PURGE simply because a command was issued.

The reported result should be based on:

* Device capabilities
* Sanitization method
* Command result
* Verification evidence
* Device-specific behavior

This distinction is important when working with SSDs and other
storage technologies where logical overwriting may not address every
physical storage location.

---

# Verification

Verification is implemented as a separate subsystem.

For logical CLEAR operations, the current implementation uses
randomized read-back sampling.

```text
Sanitization
     │
     ▼
Verification
     │
 ┌───┴───┐
 │       │
 ▼       ▼
PASS    FAIL
 │       │
 ▼       ▼
Done    Report
```

The verification layer supports direct I/O where available and can
fall back to buffered reads where required by the environment.

Verification results can include:

* Verification status
* Verification method
* Number of samples checked
* Errors encountered
* Operation duration

---

# Sanitization Results & Audit Information

Every sanitization operation produces a structured result rather than
simply returning a success/failure value.

Example:

```text
Device          : /dev/sdb
Bus             : SATA
Media           : SATA HDD
Vendor          : Example Vendor
Model           : Example Drive
Serial          : XXXXX
Capacity        : 3221225472 bytes

Method          : Generic Block Clear
Assurance       : CLEAR

Wipe            : PASS
Verification    : PASS
Samples Checked : 1000

Status          : SUCCESS
```

This result model provides the foundation for future:

* Sanitization certificates
* Audit reports
* Evidence logs
* Compliance-oriented documentation

---

# User Interface

ReSecureOS currently includes a lightweight Linux GUI built with
Python/Tkinter.

The interface is designed around the major workflows:

```text
┌─────────────────────────────────────────┐
│              ReSecureOS                 │
├─────────────────────────────────────────┤
│                                         │
│  Devices                                │
│  Acquisition                            │
│  Recovery                               │
│  Sanitization                           │
│  Verification                           │
│  Reports                                │
│                                         │
└─────────────────────────────────────────┘
```

---

# Screenshots

## Device Management

![ReSecureOS Device Management](assets/screenshots/devices.png)

The device interface provides a centralized view of detected storage
devices and their relevant metadata.

---

## Forensic Acquisition

![ReSecureOS Forensic Acquisition](assets/screenshots/acquisition.png)

The acquisition interface provides the workflow for selecting a source
device, configuring an acquisition destination, and performing
forensic imaging.

---

## Data Recovery

![ReSecureOS Data Recovery](assets/screenshots/recovery.png)

The recovery interface provides access to file carving, validation,
confidence scoring, classification, and recovered-file output.

---

## Secure Sanitization

![ReSecureOS Sanitization](assets/screenshots/sanitization.png)

The sanitization interface provides device inspection, safety checks,
method selection, sanitization execution, and result reporting.

---

# Architecture

ReSecureOS is divided into independent modules.

```text
                    ┌──────────────────────┐
                    │      ReSecureOS      │
                    └──────────┬───────────┘
                               │
       ┌───────────────────────┼───────────────────────┐
       │                       │                       │
       ▼                       ▼                       ▼
┌─────────────┐        ┌─────────────┐        ┌─────────────┐
│   Device    │        │ Acquisition │        │   Recovery  │
│   Layer     │        │    Layer    │        │    Layer    │
├─────────────┤        ├─────────────┤        ├─────────────┤
│ Discovery   │        │ Imaging     │        │ Carving     │
│ Metadata    │        │ Hashing     │        │ Validation  │
│ Bus Detect  │        │ Write Prot. │        │ Confidence  │
└──────┬──────┘        └──────┬──────┘        │ Classifier  │
       │                      │               └──────┬──────┘
       └──────────────────────┼──────────────────────┘
                              │
                              ▼
                    ┌─────────────────────┐
                    │   Sanitization      │
                    │      Engine         │
                    ├─────────────────────┤
                    │ Capability Probe    │
                    │ NVMe                │
                    │ ATA                 │
                    │ SCSI                │
                    │ Generic Clear       │
                    └──────────┬──────────┘
                               │
                               ▼
                    ┌─────────────────────┐
                    │    Verification     │
                    └──────────┬──────────┘
                               │
                               ▼
                    ┌─────────────────────┐
                    │   UI / CLI / Audit  │
                    └─────────────────────┘
```

---

# Project Structure

```text
ReSecureOS/
│
├── UI/
│   ├── ui.py
│   └── sanitizer_ui.cpp
│
├── acquisition/
│   ├── AcquisitionManager.cpp
│   ├── AcquisitionManager.h
│   ├── DiskImager.cpp
│   ├── DiskImager.h
│   ├── HashEngine.cpp
│   ├── HashEngine.h
│   ├── WriteProtection.cpp
│   └── WriteProtection.h
│
├── apps/
│   ├── acquisition-test/
│   ├── device-test/
│   ├── recovery-test/
│   └── sanitizer/
│
├── assets/
│   ├── banner/
│   │   └── resecureos-banner.svg
│   ├── logo/
│   │   └── resecureos-logo.svg
│   └── screenshots/
│       ├── acquisition.png
│       ├── devices.png
│       ├── recovery.png
│       └── sanitization.png
│
├── device/
│   ├── DriveInfo.h
│   ├── DriveManager.cpp
│   └── DriveManager.h
│
├── recovery/
│   ├── FileCarver.cpp
│   ├── FileCarver.h
│   ├── FileValidator.cpp
│   ├── FileValidator.h
│   ├── ConfidenceScorer.cpp
│   ├── ConfidenceScorer.h
│   ├── FileClassifier.cpp
│   ├── FileClassifier.h
│   └── RecoveredFile.h
│
├── sanitization/
│   ├── SanitizationEngine.cpp
│   ├── SanitizationEngine.h
│   ├── DeviceCapabilityProbe.cpp
│   ├── DeviceCapabilityProbe.h
│   ├── DeviceCapabilities.h
│   ├── SanitizationResult.h
│   ├── GenericBlockSanitizer.cpp
│   ├── GenericBlockSanitizer.h
│   ├── AtaSanitizer.cpp
│   ├── AtaSanitizer.h
│   ├── NvmeSanitizer.cpp
│   ├── NvmeSanitizer.h
│   ├── ScsiSanitizer.cpp
│   ├── ScsiSanitizer.h
│   ├── Verification.cpp
│   └── Verification.h
│
├── os/
│   └── launcher/
│
├── CMakeLists.txt
├── README.md
├── LICENSE
└── CONTRIBUTING.md
```

---

# Technology Stack

| Technology           | Purpose                             |
| -------------------- | ----------------------------------- |
| **Linux**            | Operating system platform           |
| **C++17**            | Core storage and forensic engine    |
| **CMake**            | Build system                        |
| **Python 3**         | GUI/application layer               |
| **Tkinter**          | Lightweight Linux GUI               |
| **pybind11**         | Python ↔ C++ bridge                 |
| **OpenSSL**          | Cryptographic hashing               |
| **Linux/POSIX APIs** | Raw block-device operations         |
| **NVMe ioctl**       | NVMe device operations              |
| **SCSI SG_IO**       | SCSI/ATA passthrough                |
| **libblkid**         | Block-device/filesystem information |
| **libudev**          | Device discovery                    |
| **POSIX pread**      | Bounded raw-image recovery reads    |

---

# Installation

ReSecureOS is currently developed for Linux.

## Debian / Ubuntu

Install the required dependencies:

```bash
sudo apt update

sudo apt install \
    build-essential \
    cmake \
    git \
    python3 \
    python3-dev \
    python3-tk \
    pybind11-dev \
    libssl-dev \
    libblkid-dev \
    libudev-dev \
    pkg-config
```

For the lightweight graphical environment:

```bash
sudo apt install \
    xorg \
    openbox \
    xterm \
    xinit
```

---

# Build and regression tests

Use CMake 3.20+ and a C++17 compiler. The default build includes the native
CLI tools, Python extension, and optional FLTK GUI when detected.

```bash
git clone https://github.com/sanyampat/ReSecureOS.git
cd ReSecureOS
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure --no-tests=error
```

On Arch Linux, install dependencies with `sudo pacman -S --needed base-devel cmake openssl python pybind11 tk`.
Install `fltk` separately for the optional native GUI. On Debian/Ubuntu,
use the packages listed above. Set `-DRESECURE_PYTHON=OFF` or
`-DRESECURE_FLTK=OFF` to skip the corresponding GUI component.

## Sanitized regression build

```bash
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug \
    -DRESECURE_TESTS_ONLY=ON -DRESECURE_TEST_SANITIZERS=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure --no-tests=error
```

The four native suites cover acquisition, device safety, recovery output,
and carving. Strict compiler warnings are enabled for the regression sources.
The sanitizer option instruments those sources, not every application.
All regression tests use synthetic inputs and do not require root or physical
storage access. The full build also registers a Python extension import check,
which does not launch the GUI or perform device operations.

Raw-image carving uses read-only POSIX I/O; Sleuth Kit is not required.
Virtual-disk containers, split images and filesystem-aware recovery are not
supported. Symbolic-link image paths are rejected. The CI runner previously
reported allocation/deallocation mismatch during libtsk shutdown; removing
the unused dependency avoids its lifecycle while keeping all sanitizers enabled.

GitHub Actions builds the native CLI and Python extension with GCC and runs
regression tests with both GCC and Clang (the latter with ASan/UBSan).
The optional FLTK UI is not covered by this workflow. No interactive hardware
applications are executed by CTest or CI.

Failed acquisitions may leave partial outputs; do not treat them as complete
evidence. Hardware safety and forensic compliance are not established by
these tests.

---

# Run

The Python extension is built into `build/UI`, not the source directory.
Remove old generated binaries from the checkout before running the GUI.

```bash
PYTHONPATH="$PWD/build/UI" python3 UI/ui.py
```

Verify the extension loaded from the build directory (without launching the GUI):

```bash
PYTHONPATH="$PWD/build/UI" python3 -c 'import cpp_sanitizer; print(cpp_sanitizer.__file__)'
```

Sanitization remains disabled in the hardened engine. Do not use old binaries
or legacy backend implementations for physical-device sanitization.

---

# Safety

ReSecureOS performs operations directly against storage devices.

Some operations are **destructive and irreversible**.

Before performing sanitization:

```bash
lsblk -o NAME,SIZE,MODEL,SERIAL,TYPE,MOUNTPOINTS
```

Verify:

* Correct device
* Correct model
* Correct serial number
* Correct capacity
* Device is not the system disk
* Partitions are not mounted
* Device is intended for the operation
* Correct sanitization method has been selected

### Never assume a device path is safe.

For example:

```text
/dev/sda
/dev/sdb
/dev/nvme0n1
```

are dynamically assigned by Linux and do not inherently identify a
particular physical drive.

---

# Testing

Storage operations should be tested using:

* Disposable drives
* Virtual disks
* Test images
* Authorized evidence media

A recommended development environment is:

```text
              QEMU / VMware
                    │
                    ▼
           Disposable Virtual Disk
                    │
                    ▼
                ReSecureOS
                    │
                    ▼
                 Testing
```

**Never use your operating-system disk for destructive testing.**

---

# Development Status

## Implemented

* [x] Storage device discovery
* [x] Drive metadata abstraction
* [x] Linux block-device interaction
* [x] C++17 modular architecture
* [x] CMake build system
* [x] Disk imaging
* [x] SHA-256 hashing
* [x] Write-protection abstraction
* [x] File carving
* [x] File validation
* [x] Confidence scoring
* [x] File classification
* [x] Python/Tkinter GUI
* [x] Python/C++ pybind11 bridge
* [x] Capability probing architecture
* [x] Sanitization result model
* [x] Generic block sanitization architecture
* [x] NVMe sanitization architecture
* [x] ATA sanitization architecture
* [x] SCSI sanitization architecture
* [x] Post-operation verification architecture
* [x] System/mounted-device safety guards

## In Progress

* [ ] Hardware-wide sanitization validation
* [ ] Improved ATA passthrough compatibility
* [ ] Improved SCSI capability detection
* [ ] Device-specific verification strategies
* [ ] Stronger system-disk/LVM detection
* [ ] Comprehensive hardware compatibility testing
* [x] Automated non-destructive regression tests (four native suites)
* [ ] Sanitization certificates
* [ ] Full forensic audit logging
* [ ] Bootable Live environment
* [ ] Hardware compatibility database
* [ ] Production deployment image

---

# Roadmap

## Phase 1 — Core Platform

* [x] Device discovery
* [x] Device metadata
* [x] Modular architecture
* [x] CMake build
* [x] Linux integration

## Phase 2 — Forensic Acquisition

* [x] Disk imaging
* [x] SHA-256 hashing
* [x] Write-protection abstraction
* [x] Evidence manifest
* [ ] Extended acquisition logging

## Phase 3 — Recovery

* [x] File carving
* [x] File validation
* [x] Confidence scoring
* [x] File classification
* [ ] More file signatures
* [ ] Fragmented-file recovery
* [ ] Advanced filesystem recovery
* [ ] Recovery reporting

## Phase 4 — Sanitization

* [x] Sanitization engine
* [x] Capability detection
* [x] Device-specific sanitizer architecture
* [x] Generic block fallback
* [x] Result/audit structure
* [ ] ATA command hardening
* [ ] NVMe hardware validation
* [ ] SCSI command validation
* [ ] Media-aware verification
* [ ] Sanitization certificates
* [ ] Hardware compatibility testing

## Phase 5 — ReSecureOS Live Environment

* [x] Linux development environment
* [x] GUI
* [ ] Bootable ISO
* [ ] Automatic GUI startup
* [ ] Offline forensic toolkit
* [ ] Evidence/audit storage
* [ ] Automated device classification
* [ ] Hardware compatibility database
* [ ] Production-ready deployment image

---

# Open Source

ReSecureOS is a publicly visible development project; a redistribution license has not yet been selected.

The project welcomes contributions from:

* Linux developers
* C++ developers
* Digital forensics researchers
* Cybersecurity professionals
* Storage engineers
* Security researchers
* Students
* Open-source contributors

Potential contribution areas include:

* Storage hardware support
* Filesystem support
* Forensic acquisition
* Recovery algorithms
* File signatures
* NVMe support
* ATA support
* SCSI support
* Verification
* GUI development
* Testing
* Documentation
* Live ISO development

---

# Contributing

Create a feature branch:

```bash
git checkout -b feature/your-feature
```

Make your changes and test them.

Commit:

```bash
git add .
git commit -m "Add: your feature"
```

Push:

```bash
git push origin feature/your-feature
```

Then open a Pull Request.

### Contribution guidelines

* Keep modules separated by responsibility.
* Prefer modern C++ practices.
* Avoid destructive operations in automated tests.
* Use disposable devices for storage testing.
* Document hardware-specific behavior.
* Clearly identify experimental functionality.
* Do not claim sanitization assurance without supporting evidence.
* Add regression tests where appropriate.

---

# Security

If you discover a security vulnerability in ReSecureOS, please avoid
publicly disclosing sensitive vulnerability details until the issue
has been investigated.

A dedicated security policy and responsible disclosure process will be
provided as the project matures.

---

# License

A repository license has not yet been selected. Confirm ownership and dependency compatibility before selecting a license.

---

# Disclaimer

ReSecureOS is intended for:

* Authorized digital forensics
* Data recovery
* Storage research
* Authorized storage sanitization
* Cybersecurity research
* Educational purposes

Sanitization operations can permanently destroy data.

**Only operate on storage devices that you own or have explicit
authorization to process.**

The developers are not responsible for:

* Data loss
* Hardware damage
* Incorrect device selection
* Misuse of the software
* Unauthorized data processing

---

# Vision

The long-term goal of ReSecureOS is to become a **portable,
offline storage-forensics and security operating system**.

The planned environment will boot independently from a host operating
system and provide an integrated workflow for:

```text
             ┌─────────────────────┐
             │     ReSecureOS       │
             └──────────┬──────────┘
                        │
        ┌───────────────┼───────────────┐
        │               │               │
        ▼               ▼               ▼
     Acquire         Recover        Resecure
        │               │               │
        └───────────────┼───────────────┘
                        │
                        ▼
                    Verify
                        │
                        ▼
                     Report
```

The ultimate objective is a portable Linux environment that combines
forensic acquisition, data recovery, storage sanitization,
verification, and audit capabilities in one platform.

---

<p align="center">
  <img src="assets/logo/resecureos-logo.svg" alt="ReSecureOS logo" width="60">
</p>

<h3 align="center">Recover. Acquire. Verify. Resecure.</h3>

<p align="center">
  <strong>Digital Forensics · Data Recovery · Evidence Acquisition · Storage Security · Linux</strong>
</p>

<p align="center">
  ⭐ Star the repository if you find the project useful &nbsp;·&nbsp;
  🐛 Report issues &nbsp;·&nbsp;
  💡 Propose improvements &nbsp;·&nbsp;
  🔧 Contribute code &nbsp;·&nbsp;
  📖 Improve the documentation
</p>

### Recovery validation limitations

Carving retains overlap across read boundaries and bounds candidate ranges to
available image bytes. JPEG/PDF marker checks and ZIP directory checks are
heuristics, not proof of decodability or payload integrity. These candidates
are labeled `PARTIAL` with `LOW` confidence; full format parsing, ZIP CRC
verification, ZIP64, split archives, fragmented files and incremental PDF
updates are not supported by this validation stage. An incomplete outer scan
returns no candidates; the current API cannot distinguish read failure from
an image with no signatures. Use regular raw image files only.

### Synthetic performance benchmarks

Build an optimized, opt-in benchmark without GUI or Sleuth Kit dependencies:

```sh
cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DRESECURE_TESTS_ONLY=ON -DRESECURE_CARVING_TESTS=OFF \
  -DRESECURE_BENCHMARKS=ON
cmake --build build-bench --target acquisition-benchmark
./build-bench/acquisition-benchmark > benchmark-results.csv
```

The benchmark generates private temporary regular files (16 and 64 MiB), runs
one excluded warm-up and five measured repetitions at each size, and validates
output length and SHA-256 by rereading each generated image outside the timed
region. It reports wall-clock seconds and MiB/s for in-memory hashing (a reused
1 MiB buffer) and regular-file acquisition (including output synchronization).
Peak process RSS in KiB is printed to stderr. Allow at least 130 MiB of free
temporary storage; set `TMPDIR` to a trusted writable directory on the filesystem
you want to measure. No physical devices or root permissions are used.

Report median throughput per workload and size along with raw CSV, compiler,
OpenSSL version, CPU, filesystem and build configuration. Cached reads and
filesystem/device buffering can affect results; these are not cold-cache disk,
raw-device, forensic validation or low-latency trading benchmarks. RSS is a
whole-process peak, not a per-operation measurement. Do not compare runs on
different configurations as if they were controlled performance experiments.
