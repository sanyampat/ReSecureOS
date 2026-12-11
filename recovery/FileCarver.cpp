#include "FileCarver.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <string_view>
#include <sys/stat.h>
#include <utility>

namespace core::recovery {
namespace {
// Only the last markerLength-1 bytes can participate in a match across reads.
// Read offsets advance by actual bytes returned, not requested bytes.
template<class Read, class Match>
bool scanMarkers(uint64_t start, uint64_t end, size_t blockSize,
                 const std::vector<std::string_view>& markers,
                 Read read, Match match) {
    size_t overlap = 0;
    for (const auto marker : markers) overlap = std::max(overlap, marker.size()-1);
    std::vector<char> buffer(blockSize + overlap);
    size_t carry = 0;
    for (uint64_t pos = start; pos < end;) {
        const size_t requested = static_cast<size_t>(std::min<uint64_t>(blockSize, end-pos));
        const auto got = read(pos, buffer.data()+carry, requested);
        if (got <= 0 || static_cast<uint64_t>(got) > requested) return false;
        const size_t used = carry + static_cast<size_t>(got);
        for (size_t i = 0; i < used; ++i) {
            for (size_t m = 0; m < markers.size(); ++m) {
                const auto marker = markers[m];
                if (marker.size() <= used-i && i+marker.size() > carry &&
                    std::memcmp(buffer.data()+i, marker.data(), marker.size()) == 0 &&
                    match(m, pos-carry+i)) return true;
            }
        }
        carry = std::min(overlap, used);
        std::memmove(buffer.data(), buffer.data()+used-carry, carry);
        pos += static_cast<uint64_t>(got);
    }
    return true;
}

uint64_t findEnd(TSK_IMG_INFO* img, uint64_t start, uint64_t end,
                 size_t blockSize, std::string_view marker, size_t recordSize) {
    uint64_t found = 0;
    scanMarkers(start, end, blockSize, {marker},
        [img](uint64_t pos, char* data, size_t size) {
            return tsk_img_read(img, pos, data, size);
        }, [&](size_t, uint64_t pos) {
            if (recordSize > end-pos) return false;
            found = pos + recordSize;
            return true;
        });
    return found;
}
} // namespace

FileCarver::FileCarver() {
    signatures_.push_back({FileType::JPEG, 0, "\xFF\xD8\xFF"});
    signatures_.push_back({FileType::PDF, 0, "%PDF-"});
    signatures_.push_back({FileType::ZIP, 0, "PK\x03\x04"});
}
FileCarver::~FileCarver() = default;

std::vector<RecoveredFile> FileCarver::scan(const std::string& imagePath) const {
    std::vector<RecoveredFile> candidates;
    struct stat info{};
    if (stat(imagePath.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return candidates;
    std::unique_ptr<TSK_IMG_INFO, decltype(&tsk_img_close)> img(
        tsk_img_open_sing(imagePath.c_str(), TSK_IMG_TYPE_DETECT, 0), &tsk_img_close);
    if (!img || img->size <= 0) return candidates;
    const auto imageSize = static_cast<uint64_t>(img->size);
    std::vector<std::string_view> markers;
    for (const auto& sig : signatures_) markers.emplace_back(sig.magicBytes);
    const bool complete = scanMarkers(0, imageSize, kReadBufferSize, markers,
        [&](uint64_t pos, char* data, size_t size) {
            return tsk_img_read(img.get(), pos, data, size);
        }, [&](size_t index, uint64_t start) {
            const auto type = signatures_[index].fileType;
            uint64_t end = 0;
            switch (type) {
                case FileType::JPEG: end = findJpegEnd(img.get(), start, imageSize); break;
                case FileType::PDF: end = findPdfEnd(img.get(), start, imageSize); break;
                case FileType::ZIP: end = findZipEnd(img.get(), start, imageSize); break;
                default: break;
            }
            if (end > start) {
                RecoveredFile candidate;
                candidate.sourceImagePath = imagePath;
                candidate.offsetStart = start;
                candidate.offsetEnd = end;
                candidate.fileType = type;
                candidates.push_back(std::move(candidate));
            }
            return false;
        });
    // The existing return type has no error field: do not present an incomplete
    // image scan as a complete list of recovery candidates.
    if (!complete) candidates.clear();
    return candidates;
}

uint64_t FileCarver::findJpegEnd(TSK_IMG_INFO* img, uint64_t start, uint64_t size) const {
    return findEnd(img, start+3, start+std::min(kMaxCandidateSize,size-start),
                   kReadBufferSize, "\xFF\xD9", 2);
}
uint64_t FileCarver::findPdfEnd(TSK_IMG_INFO* img, uint64_t start, uint64_t size) const {
    return findEnd(img, start+5, start+std::min(kMaxCandidateSize,size-start),
                   kReadBufferSize, "%%EOF", 5);
}
uint64_t FileCarver::findZipEnd(TSK_IMG_INFO* img, uint64_t start, uint64_t size) const {
    return findEnd(img, start+4, start+std::min(kMaxCandidateSize,size-start),
                   kReadBufferSize, "PK\x05\x06", 22);
}
} // namespace core::recovery
