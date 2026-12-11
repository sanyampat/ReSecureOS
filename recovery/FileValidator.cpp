#include "FileValidator.h"

#include <cstdint>
#include <memory>
#include <sys/stat.h>

namespace core::recovery {
namespace {
uint32_t le(const std::string& bytes, size_t offset, size_t count) {
    uint32_t result = 0;
    for (size_t i = 0; i < count; ++i)
        result |= static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset+i])) << (8*i);
    return result;
}
}
FileValidator::FileValidator() = default;
FileValidator::~FileValidator() = default;

void FileValidator::validate(RecoveredFile& candidate, const std::string& imagePath) const {
    candidate.validationState = ValidationState::UNVERIFIED;
    candidate.confidence = ConfidenceLevel::UNVERIFIED;
    if (candidate.offsetEnd <= candidate.offsetStart || candidate.sourceImagePath != imagePath) {
        candidate.validationState = ValidationState::CORRUPT;
        return;
    }
    struct stat info{};
    if (stat(imagePath.c_str(), &info) != 0 || !S_ISREG(info.st_mode)) return;
    std::unique_ptr<TSK_IMG_INFO, decltype(&tsk_img_close)> img(
        tsk_img_open_sing(imagePath.c_str(), TSK_IMG_TYPE_DETECT, 0), &tsk_img_close);
    if (!img || img->size <= 0) return;
    if (candidate.offsetEnd > static_cast<uint64_t>(img->size)) {
        candidate.validationState = ValidationState::CORRUPT;
        return;
    }
    switch (candidate.fileType) {
        case FileType::JPEG: candidate.validationState = validateJpeg(img.get(), candidate.offsetStart, candidate.offsetEnd); break;
        case FileType::PDF: candidate.validationState = validatePdf(img.get(), candidate.offsetStart, candidate.offsetEnd); break;
        case FileType::ZIP: candidate.validationState = validateZip(candidate, img.get()); break;
        default: break;
    }
}

std::string FileValidator::readRange(TSK_IMG_INFO* img, uint64_t start, uint64_t length) const {
    if (!img || img->size < 0 || start > static_cast<uint64_t>(img->size) ||
        length > static_cast<uint64_t>(img->size)-start || length > 65536) return {};
    std::string result(static_cast<size_t>(length), '\0');
    size_t done = 0;
    while (done < result.size()) {
        const auto got = tsk_img_read(img, start+done, result.data()+done, result.size()-done);
        if (got <= 0 || static_cast<uint64_t>(got) > result.size()-done) return {};
        done += static_cast<size_t>(got);
    }
    return result;
}

ValidationState FileValidator::validateJpeg(TSK_IMG_INFO* img, uint64_t start, uint64_t end) const {
    if (end-start < 5) return ValidationState::CORRUPT;
    const auto header = readRange(img, start, 3);
    const auto footer = readRange(img, end-2, 2);
    if (header.size()!=3 || footer.size()!=2) return ValidationState::UNVERIFIED;
    if (header != "\xFF\xD8\xFF") return ValidationState::CORRUPT;
    if (footer != "\xFF\xD9") return ValidationState::CORRUPT;
    // A marker pair is not proof of decodability, including JFIF or Exif.
    return ValidationState::PARTIAL;
}

ValidationState FileValidator::validatePdf(TSK_IMG_INFO* img, uint64_t start, uint64_t end) const {
    if (end-start < 13) return ValidationState::CORRUPT;
    const auto header = readRange(img, start, 8);
    const auto footer = readRange(img, end-5, 5);
    if (header.size()!=8 || footer.size()!=5) return ValidationState::UNVERIFIED;
    if (header.compare(0,5,"%PDF-") != 0 || (header[5]!='1' && header[5]!='2') ||
        header[6]!='.' || header[7]<'0' || header[7]>'9' || footer!="%%EOF")
        return ValidationState::CORRUPT;
    // No xref, object, stream or incremental-update parsing yet.
    return ValidationState::PARTIAL;
}

ValidationState FileValidator::validateZip(RecoveredFile& candidate, TSK_IMG_INFO* img) const {
    constexpr uint64_t eocdSize = 22;
    const auto start = candidate.offsetStart;
    if (candidate.size() < 30+eocdSize) return ValidationState::CORRUPT;
    const auto eocdOffset = candidate.offsetEnd-eocdSize;
    const auto local = readRange(img, start, 30);
    const auto eocd = readRange(img, eocdOffset, eocdSize);
    if (local.size()!=30 || eocd.size()!=eocdSize) return ValidationState::UNVERIFIED;
    if (local.compare(0,4,"PK\x03\x04")!=0 || eocd.compare(0,4,"PK\x05\x06")!=0)
        return ValidationState::CORRUPT;
    const uint64_t comment = le(eocd,20,2);
    if (comment > static_cast<uint64_t>(img->size)-candidate.offsetEnd)
        return ValidationState::CORRUPT;
    const uint64_t cdSize=le(eocd,12,4), cdOffset=le(eocd,16,4);
    const uint64_t entries=le(eocd,10,2);
    // Unsupported split/ZIP64 archives are not verified by this implementation.
    if (le(eocd,4,2)!=0 || le(eocd,6,2)!=0 || entries==65535 ||
        cdOffset==0xffffffffu || cdSize==0xffffffffu) return ValidationState::UNVERIFIED;
    const uint64_t beforeEocd=eocdOffset-start;
    if (entries==0 || le(eocd,8,2)!=entries || cdOffset>beforeEocd ||
        cdSize!=beforeEocd-cdOffset || cdSize<46*entries ||
        cdOffset<30+le(local,26,2)+le(local,28,2)) return ValidationState::CORRUPT;
    uint64_t pos=start+cdOffset;
    for (uint64_t i=0; i<entries; ++i) {
        if (eocdOffset-pos<46) return ValidationState::CORRUPT;
        const auto entry=readRange(img,pos,46);
        if (entry.size()!=46) return ValidationState::UNVERIFIED;
        if (entry.compare(0,4,"PK\x01\x02")!=0) return ValidationState::CORRUPT;
        const uint64_t span=46+le(entry,28,2)+le(entry,30,2)+le(entry,32,2);
        const uint64_t localOffset=le(entry,42,4);
        if (span>eocdOffset-pos || localOffset>=cdOffset || cdOffset-localOffset<30)
            return ValidationState::CORRUPT;
        const auto sig=readRange(img,start+localOffset,4);
        if (sig.size()!=4) return ValidationState::UNVERIFIED;
        if (sig!="PK\x03\x04") return ValidationState::CORRUPT;
        pos+=span;
    }
    if (pos!=eocdOffset) return ValidationState::CORRUPT;
    candidate.offsetEnd+=comment;
    // Directory consistency does not verify decompression or CRCs.
    return ValidationState::PARTIAL;
}
} // namespace core::recovery
