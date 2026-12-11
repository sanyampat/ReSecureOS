# Architecture and engineering decisions

## Boundaries

The `sih_core` static library is the shared C++17 implementation behind native applications and the `cpp_sanitizer` Python extension. CMake keeps generated extension modules in the build directory. Tests compile the implementation sources directly so warnings and sanitizer flags apply to the tested code.

| Area | Implementation and trade-off |
| --- | --- |
| Acquisition | `DiskImager` streams bytes and hashes them with `HashEngine` (OpenSSL). Exclusive destination creation prevents accidental overwrite; early EOF is an error. Partial failed acquisitions can remain for inspection. |
| Device safety | `MountSnapshot` uses major/minor device identifiers and mount information rather than relying on path aliases. Unknown snapshots are not proof of safety. `SanitizationEngine` blocks execution unconditionally. |
| Raw recovery | `RawImageReader` owns a file descriptor with RAII, validates regular-file input, and bounds `pread` by file size. This avoids an unnecessary image-format autodetection dependency. |
| Carving | The scan retains signature-length overlap between buffers and suppresses duplicate boundary matches. The candidate model assumes contiguous bytes. |
| Validation | Heuristic format checks and conservative confidence scoring avoid presenting marker matches as verified intact files. |
| Extraction | `FileClassifier` checks candidate ranges and streams output with exclusive creation and SHA-256; failed writes trigger partial-output cleanup. |

## Dependency incident

Ubuntu CI initially detected leaks in Sleuth Kit's virtual-disk autodetection path. Explicit raw-image mode avoided that path, but CI subsequently reported a `new`/`free` mismatch inside the library at process shutdown. Since recovery needed only regular raw image reads, the project replaced its image I/O with bounded POSIX reads rather than suppressing sanitizer checks. Both CI jobs passed on `57c5513`.

## Verification boundaries

Synthetic tests cover hashing, incomplete acquisitions, destination protection, mount snapshot parsing, the fail-closed execution entry point, recovery output integrity, boundary signatures and raw-reader behavior. They do not verify physical-device write protection, hardware command safety, forensic compliance, hostile directory races or all image formats. No physical-device operations are part of CTest.
