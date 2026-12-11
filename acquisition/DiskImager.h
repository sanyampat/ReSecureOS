#pragma once

#include "../device/DriveInfo.h"

#include <cstdint>
#include <string>

namespace core::acquisition {

    // Result of a completed (or partially completed, on failure) imaging run.
    struct ImagingResult {
        bool success = false;
        std::string imagePath;
        uint64_t bytesRead = 0;
        std::string sha256;       // valid only if success == true
        std::string errorMessage; // valid only if success == false
    };

    // Streams the declared source capacity into a new regular file, hashing
    // the data during acquisition. Existing outputs are never overwritten.
    // A failed acquisition may leave a partial output; it must not be treated
    // as evidence. Callers must inspect success before using the image.
    class DiskImager {
    public:
        static ImagingResult acquire(const core::drive::DriveInfo& drive,
                                      const std::string& outputImagePath);
    };

} // namespace core::acquisition
