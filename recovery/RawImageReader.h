#pragma once

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <limits>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace core::recovery {

// Read-only, bounded byte access to a single regular raw image. No format
// probing, shared file offset or external image-library lifetime.
class RawImageReader {
public:
    explicit RawImageReader(const std::string& path) {
        struct stat info{};
        if (::stat(path.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return;
        fd_ = ::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOFOLLOW);
        if (fd_ < 0) return;
        if (::fstat(fd_, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0) {
            ::close(fd_);
            fd_ = -1;
            return;
        }
        size_ = static_cast<uint64_t>(info.st_size);
    }
    ~RawImageReader() { if (fd_ >= 0) ::close(fd_); }
    RawImageReader(const RawImageReader&) = delete;
    RawImageReader& operator=(const RawImageReader&) = delete;

    explicit operator bool() const noexcept { return fd_ >= 0; }
    uint64_t size() const noexcept { return size_; }

    // Returns bytes read (possibly short), zero at EOF, or -1 on error.
    ssize_t read(uint64_t offset, char* buffer, size_t length) const noexcept {
        if (fd_ < 0 || offset > size_ || (!buffer && length != 0)) return -1;
        const auto count = static_cast<size_t>(std::min<uint64_t>(
            std::min<uint64_t>(length, size_ - offset),
            static_cast<uint64_t>(std::numeric_limits<ssize_t>::max())));
        if (count == 0) return 0;
        ssize_t got;
        do {
            got = ::pread(fd_, buffer, count, static_cast<off_t>(offset));
        } while (got < 0 && errno == EINTR);
        return got;
    }
private:
    int fd_ = -1;
    uint64_t size_ = 0;
};

} // namespace core::recovery
