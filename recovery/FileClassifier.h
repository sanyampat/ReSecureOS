#pragma once

#include "RecoveredFile.h"

#include <string>

namespace core::recovery {

// Extracts validated candidates from regular raw image files using bounded
// streaming I/O and the acquisition module's SHA-256 engine. Existing files
// are never overwritten. Output directories must be controlled by the caller.
class FileClassifier {
public:
    // outputRoot: directory recovered files are streamed into, mirroring
    // the project's CASE_DATA convention. Per the spec's recommendation:
    // only VALID/PARTIAL candidates with a known confidence are written.
    explicit FileClassifier(std::string outputRoot = "CASE_DATA");
    ~FileClassifier();

    // Populates category/outputPath/sha256/timestampUtc on candidate.
    // Returns false if the candidate wasn't written (below threshold, or
    // a genuine I/O failure) — candidate.outputPath is left empty in
    // either case.
    bool classify(RecoveredFile& candidate, const std::string& imagePath) const;

private:
    std::string outputRoot_;

    static FileCategory categoryFor(FileType type);
    static std::string extensionFor(FileType type);
    static std::string currentTimestampUtc();
};

} // namespace core::recovery