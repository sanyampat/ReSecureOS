#include "DiskImager.h"
#include "HashEngine.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <stdexcept>

namespace core::acquisition {
namespace {
class UniqueFd {
public:
    explicit UniqueFd(int fd) : fd_(fd) {}
    ~UniqueFd() { if (fd_ >= 0) close(fd_); }
    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;
    int get() const { return fd_; }
    int closeChecked() {
        const int fd = fd_;
        fd_ = -1;
        return close(fd); // On Linux, do not retry close after EINTR.
    }
private:
    int fd_;
};

std::string ioError(const char* action) {
    const int error = errno;
    return std::string(action) + ": " + std::strerror(error);
}
} // namespace

ImagingResult DiskImager::acquire(const core::drive::DriveInfo& drive,
                                   const std::string& outputImagePath) {
    ImagingResult result;
    result.imagePath = outputImagePath;
    constexpr size_t bufferSize = 4 * 1024 * 1024;

    if (drive.capacityBytes == 0) {
        result.errorMessage = "Source capacity is zero or unknown.";
        return result;
    }

    try {
        UniqueFd src(open(drive.devicePath.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK));
        if (src.get() < 0) {
            result.errorMessage = ioError("Cannot open source");
            return result;
        }
        struct stat st{};
        if (fstat(src.get(), &st) != 0) {
            result.errorMessage = ioError("Cannot inspect source");
            return result;
        }
        if (!S_ISREG(st.st_mode) && !S_ISBLK(st.st_mode)) {
            result.errorMessage = "Source must be a regular image file or block device.";
            return result;
        }

        // Retain direct I/O for block devices; use buffered I/O for regular
        // images so that a non-sector-aligned image can be copied exactly.
        size_t align = 4096;
        if (S_ISBLK(st.st_mode)) {
            align = drive.physicalSectorSize;
            if (align < sizeof(void*) || (align & (align - 1)) != 0 ||
                bufferSize % align != 0 || drive.capacityBytes % align != 0) {
                result.errorMessage = "Invalid sector alignment for direct I/O.";
                return result;
            }
            const int flags = fcntl(src.get(), F_GETFL);
            if (flags < 0 || fcntl(src.get(), F_SETFL, (flags & ~O_NONBLOCK) | O_DIRECT) < 0) {
                result.errorMessage = ioError("Cannot enable direct I/O");
                return result;
            }
        }

        void* raw = nullptr;
        if (posix_memalign(&raw, align, bufferSize) != 0) {
            result.errorMessage = "Cannot allocate aligned buffer.";
            return result;
        }
        std::unique_ptr<void, decltype(&std::free)> storage(raw, &std::free);
        auto* buffer = static_cast<char*>(storage.get());
        HashEngine hasher;

        std::filesystem::path path(outputImagePath);
        if (path.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(path.parent_path(), ec);
            if (ec) {
                result.errorMessage = "Cannot create output directory: " + ec.message();
                return result;
            }
        }
        // Atomic exclusive creation: never truncate existing evidence,
        // including symlinks, hard links, or an existing source file.
        UniqueFd dst(open(outputImagePath.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600));
        if (dst.get() < 0) {
            result.errorMessage = ioError("Cannot create new output image (existing files are refused)");
            return result;
        }

        while (result.bytesRead < drive.capacityBytes) {
            const size_t wanted = std::min<uint64_t>(bufferSize, drive.capacityBytes - result.bytesRead);
            ssize_t n;
            do { n = read(src.get(), buffer, wanted); } while (n < 0 && errno == EINTR);
            if (n < 0) {
                result.errorMessage = ioError("Source read failed");
                return result;
            }
            if (n == 0) {
                result.errorMessage = "Unexpected end of source before expected capacity.";
                return result;
            }
            size_t written = 0;
            while (written < static_cast<size_t>(n)) {
                ssize_t count;
                do { count = write(dst.get(), buffer + written, static_cast<size_t>(n) - written); }
                while (count < 0 && errno == EINTR);
                if (count <= 0) {
                    result.errorMessage = count == 0 ? "Zero-length output write." : ioError("Output write failed");
                    return result;
                }
                written += static_cast<size_t>(count);
            }
            result.bytesRead += static_cast<uint64_t>(n);
            if (!hasher.update(buffer, static_cast<size_t>(n))) {
                result.errorMessage = "SHA-256 update failed.";
                return result;
            }
            if (S_ISBLK(st.st_mode) && result.bytesRead < drive.capacityBytes &&
                result.bytesRead % align != 0) {
                result.errorMessage = "Unaligned partial direct read.";
                return result;
            }
        }

        const std::string digest = hasher.finalize();
        if (digest.size() != 64) {
            result.errorMessage = "SHA-256 finalization failed.";
            return result;
        }
        if (fsync(dst.get()) != 0) {
            result.errorMessage = ioError("Output synchronization failed");
            return result;
        }
        if (dst.closeChecked() != 0) {
            result.errorMessage = ioError("Output close failed");
            return result;
        }
        result.sha256 = digest;
        result.success = true;
    } catch (const std::exception& e) {
        result.errorMessage = std::string("Acquisition failed: ") + e.what();
    }
    // Partial output is deliberately retained on failure. It is not valid
    // evidence; callers must check success and use a new path on retry.
    return result;
}
} // namespace core::acquisition
