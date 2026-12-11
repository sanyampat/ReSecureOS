#include "FileClassifier.h"
#include "../acquisition/HashEngine.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <exception>
#include <iomanip>
#include <sstream>
#include <vector>

namespace core::recovery {

namespace {
// 1 MB chunks, matching DiskImager's buffer-sizing convention elsewhere
// in the project — streamed copy, never the whole candidate in RAM.
constexpr size_t kStreamChunkSize = 1ULL * 1024 * 1024;

class UniqueFd {
public:
    explicit UniqueFd(int fd) : fd_(fd) {}
    ~UniqueFd() { if (fd_ >= 0) close(fd_); }
    UniqueFd(const UniqueFd&) = delete;
    UniqueFd& operator=(const UniqueFd&) = delete;
    int get() const { return fd_; }
    bool closeChecked() {
        const int fd = fd_;
        fd_ = -1;
        return close(fd) == 0;
    }
private:
    int fd_;
};

// Remove only a file created by this operation on failure. The directory
// must be caller-controlled, not concurrently modified by untrusted users.
class PendingOutput {
public:
    PendingOutput(int dir, const std::string& name) : dir_(dir), name_(name) {}
    ~PendingOutput() { if (!committed_) unlinkat(dir_, name_.c_str(), 0); }
    void commit() { committed_ = true; }
private:
    int dir_;
    const std::string& name_;
    bool committed_ = false;
};
} // namespace

FileClassifier::FileClassifier(std::string outputRoot) : outputRoot_(std::move(outputRoot)) {}

FileClassifier::~FileClassifier() = default;

FileCategory FileClassifier::categoryFor(FileType type) {
    switch (type) {
        case FileType::JPEG: return FileCategory::Images;
        case FileType::PDF:  return FileCategory::Documents;
        case FileType::ZIP:  return FileCategory::Archives;
        default:             return FileCategory::Unknown;
    }
}

std::string FileClassifier::extensionFor(FileType type) {
    switch (type) {
        case FileType::JPEG: return ".jpg";
        case FileType::PDF:  return ".pdf";
        case FileType::ZIP:  return ".zip";
        default:             return ".bin";
    }
}

bool FileClassifier::classify(RecoveredFile& candidate, const std::string& imagePath) const {
    candidate.outputPath.clear();
    candidate.sha256.clear();
    candidate.timestampUtc.clear();
    candidate.category = categoryFor(candidate.fileType);

    if (candidate.category == FileCategory::Unknown ||
        (candidate.validationState != ValidationState::VALID &&
         candidate.validationState != ValidationState::PARTIAL) ||
        candidate.confidence == ConfidenceLevel::UNVERIFIED ||
        candidate.offsetEnd <= candidate.offsetStart ||
        (!candidate.sourceImagePath.empty() && candidate.sourceImagePath != imagePath)) {
        return false;
    }

    try {
        // Only regular raw image files are supported by this extraction path.
        UniqueFd src(open(imagePath.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOFOLLOW));
        struct stat st{};
        if (src.get() < 0 || fstat(src.get(), &st) != 0 ||
            !S_ISREG(st.st_mode) || st.st_size < 0 ||
            candidate.offsetEnd > static_cast<uint64_t>(st.st_size)) {
            return false;
        }

        std::error_code ec;
        std::filesystem::create_directories(outputRoot_, ec);
        if (ec) return false;
        UniqueFd root(open(outputRoot_.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        if (root.get() < 0) return false;
        const std::string category = toString(candidate.category);
        if (mkdirat(root.get(), category.c_str(), 0700) != 0 && errno != EEXIST) return false;
        UniqueFd dir(openat(root.get(), category.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        if (dir.get() < 0) return false;
        const std::string name = "recovered_" + std::to_string(candidate.offsetStart) + extensionFor(candidate.fileType);
        const std::string outputPath = (std::filesystem::path(outputRoot_) / category / name).string();
        core::acquisition::HashEngine hasher;
        std::vector<char> buf(kStreamChunkSize);

        // O_EXCL protects existing files, hard links and symlinks atomically.
        UniqueFd dst(openat(dir.get(), name.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600));
        if (dst.get() < 0) return false;
        PendingOutput pending(dir.get(), name);
        uint64_t pos = candidate.offsetStart;
        while (pos < candidate.offsetEnd) {
            const size_t wanted = std::min<uint64_t>(buf.size(), candidate.offsetEnd - pos);
            ssize_t got;
            do { got = pread(src.get(), buf.data(), wanted, static_cast<off_t>(pos)); }
            while (got < 0 && errno == EINTR);
            if (got <= 0) return false;
            size_t written = 0;
            while (written < static_cast<size_t>(got)) {
                ssize_t n;
                do { n = write(dst.get(), buf.data() + written, static_cast<size_t>(got) - written); }
                while (n < 0 && errno == EINTR);
                if (n <= 0) return false;
                written += static_cast<size_t>(n);
            }
            if (!hasher.update(buf.data(), static_cast<size_t>(got))) return false;
            pos += static_cast<uint64_t>(got);
        }
        const std::string digest = hasher.finalize();
        if (digest.size() != 64 || fsync(dst.get()) != 0 || !dst.closeChecked()) return false;
        candidate.outputPath = outputPath;
        candidate.sha256 = digest;
        candidate.timestampUtc = currentTimestampUtc();
        pending.commit();
        return true;
    } catch (const std::exception&) {
        candidate.outputPath.clear();
        candidate.sha256.clear();
        candidate.timestampUtc.clear();
        return false;
    }
}

std::string FileClassifier::currentTimestampUtc() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm utcTm{};
#if defined(_WIN32)
    gmtime_s(&utcTm, &t);
#else
    gmtime_r(&t, &utcTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&utcTm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

} // namespace core::recovery