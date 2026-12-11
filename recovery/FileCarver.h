#pragma once

#include "RecoveredFile.h"
#include "RawImageReader.h"

#include <istream>
#include <string>
#include <vector>

namespace core::recovery {

// Finds carving candidates using bounded raw-image I/O.
// Header match != done: a hit produces a *candidate* with a tentative end
// offset; FileValidator confirms structure afterward.
class FileCarver {
public:
    FileCarver();
    ~FileCarver();

    // Scans imagePath for JPEG/PDF/ZIP headers using the raw-image reader
    // Returns one RecoveredFile candidate per hit, with sourceImagePath/offsetStart/
    // offsetEnd/fileType populated and everything else left at its default
    // (Unknown/UNVERIFIED) for later pipeline stages to fill in.
    std::vector<RecoveredFile> scan(const std::string& imagePath) const;

private:
    // Use 4 MiB buffers, matching DiskImager's convention.
    static constexpr size_t kReadBufferSize = 4ULL * 1024 * 1024;

    // Reasonable upper bound on how far past a header we'll search for an
    // end marker before giving up. Mirrors PhotoRec's PHOTOREC_MAX_SIG_SIZE.
    static constexpr uint64_t kMaxCandidateSize = 200ULL * 1024 * 1024;

    std::vector<FileSignature> signatures_;

    // Per-format boundary finders using a raw-image handle.
    // Each seeks within the image and returns the tentative end offset (exclusive),
    // or 0 if no plausible end was found.
    uint64_t findJpegEnd(const RawImageReader* imgInfo, uint64_t headerOffset,
                         uint64_t imageSize) const;
    uint64_t findPdfEnd(const RawImageReader* imgInfo, uint64_t headerOffset,
                        uint64_t imageSize) const;
    uint64_t findZipEnd(const RawImageReader* imgInfo, uint64_t headerOffset,
                        uint64_t imageSize) const;

};

} // namespace core::recovery
