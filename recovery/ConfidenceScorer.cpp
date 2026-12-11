#include "ConfidenceScorer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace core::recovery {

namespace {

// 1 MB sample cap per candidate.
constexpr uint64_t kMaxEntropySampleBytes = 1ULL * 1024 * 1024;

// Entropy threshold below which content is considered suspiciously flat.
constexpr double kMinPlausibleEntropy = 2.0;

} // namespace

ConfidenceScorer::ConfidenceScorer() = default;

ConfidenceScorer::~ConfidenceScorer() = default;

void ConfidenceScorer::score(RecoveredFile& candidate,
                             const std::string& imagePath) const {
    // A CORRUPT candidate has already failed structural validation.
    if (candidate.validationState == ValidationState::CORRUPT ||
        candidate.validationState == ValidationState::UNVERIFIED ||
        candidate.sourceImagePath != imagePath || candidate.offsetEnd <= candidate.offsetStart) {
        candidate.confidence = ConfidenceLevel::UNVERIFIED;
        return;
    }

    RawImageReader image(imagePath);
    if (!image || image.size() == 0 || candidate.offsetEnd > image.size()) {
        candidate.confidence = ConfidenceLevel::UNVERIFIED;
        return;
    }

    int points = 0;
    constexpr int kMaxPoints = 4;

    // Header match: a candidate exists only because FileCarver matched
    // its magic bytes.
    points += 1;

    // Footer/terminator was located by the carver/validator.
    if (candidate.offsetEnd > candidate.offsetStart) {
        points += 1;
    }

    // Structural validation.
    if (candidate.validationState == ValidationState::VALID) {
        points += 1;
    }

    // Entropy check.
    const double entropy = sampledEntropy(
        &image,
        candidate.offsetStart,
        candidate.offsetEnd
    );

    if (entropy >= kMinPlausibleEntropy) {
        points += 1;
    }

    if (candidate.validationState == ValidationState::PARTIAL) {
        candidate.confidence = ConfidenceLevel::LOW;
    } else if (points >= kMaxPoints) {
        candidate.confidence = ConfidenceLevel::HIGH;
    } else if (points == kMaxPoints - 1) {
        candidate.confidence = ConfidenceLevel::MEDIUM;
    } else if (points >= 1) {
        candidate.confidence = ConfidenceLevel::LOW;
    } else {
        candidate.confidence = ConfidenceLevel::UNVERIFIED;
    }
}

double ConfidenceScorer::sampledEntropy(const RawImageReader* imgInfo,
                                        uint64_t start,
                                        uint64_t end) const {
    if (end <= start || !imgInfo) {
        return 0.0;
    }

    const uint64_t length =
        std::min(end - start, kMaxEntropySampleBytes);

    std::vector<char> buf(static_cast<size_t>(length));

    ssize_t got = imgInfo->read(
        start,
        buf.data(),
        static_cast<size_t>(length)
    );

    if (got <= 0) {
        return 0.0;
    }

    std::array<uint64_t, 256> histogram{};

    for (ssize_t i = 0; i < got; ++i) {
        histogram[static_cast<unsigned char>(buf[i])]++;
    }

    double entropy = 0.0;

    for (uint64_t count : histogram) {
        if (count == 0) {
            continue;
        }

        const double p =
            static_cast<double>(count) /
            static_cast<double>(got);

        entropy -= p * std::log2(p);
    }

    return entropy;
}

} // namespace core::recovery