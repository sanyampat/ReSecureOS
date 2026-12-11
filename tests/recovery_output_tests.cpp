#include "recovery/FileClassifier.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/resource.h>
#include <csignal>

namespace fs = std::filesystem;
using namespace core::recovery;
struct TempDirectory {
    fs::path path;
    TempDirectory() {
        std::string pattern = (fs::temp_directory_path() / "resecure-recovery-XXXXXX").string();
        char* created = mkdtemp(pattern.data());
        if (!created) throw std::runtime_error("mkdtemp failed");
        path = created;
    }
    ~TempDirectory() { std::error_code ec; fs::remove_all(path, ec); }
};
void put(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary);
    out.write(s.data(), s.size());
    out.close();
    if (!out) throw std::runtime_error("fixture creation failed");
}
std::string get(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
int main() {
    int failures = 0;
    auto check = [&](const char* name, bool ok) {
        std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
        failures += !ok;
    };
    TempDirectory tmp;
    const auto source = tmp.path / "source.img";
    put(source, "xxabczz");
    auto make = [&] {
        RecoveredFile c;
        c.fileType = FileType::PDF;
        c.sourceImagePath = source.string();
        c.offsetStart = 2;
        c.offsetEnd = 5;
        c.validationState = ValidationState::VALID;
        c.confidence = ConfidenceLevel::HIGH;
        return c;
    };
    const std::string abc = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    const auto root = tmp.path / "case";
    FileClassifier classifier(root.string());
    auto c = make();
    check("exact candidate range and SHA-256", classifier.classify(c, source.string()) && get(c.outputPath) == "abc" && c.sha256 == abc && !c.timestampUtc.empty());
    const auto output = root / "Documents/recovered_2.pdf";
    check("repeat extraction preserves output and clears stale metadata", !classifier.classify(c, source.string()) && get(output) == "abc" && c.outputPath.empty() && c.sha256.empty() && c.timestampUtc.empty());
    c = make(); c.offsetEnd = 8;
    check("out-of-bounds candidate refused", !FileClassifier((tmp.path / "bounds").string()).classify(c, source.string()) && !fs::exists(tmp.path / "bounds"));
    c = make(); c.offsetEnd = c.offsetStart;
    check("empty candidate refused", !classifier.classify(c, source.string()));
    c = make(); c.validationState = ValidationState::CORRUPT;
    check("corrupt candidate refused", !classifier.classify(c, source.string()));
    c = make(); c.validationState = ValidationState::UNVERIFIED;
    check("unverified validation refused", !classifier.classify(c, source.string()));
    c = make(); c.confidence = ConfidenceLevel::UNVERIFIED;
    check("unverified confidence refused", !classifier.classify(c, source.string()));
    c = make(); c.fileType = FileType::UNKNOWN;
    check("unknown format refused", !classifier.classify(c, source.string()));
    c = make(); c.sourceImagePath = "different.img";
    check("candidate source mismatch refused", !classifier.classify(c, source.string()));
    const auto linkroot = tmp.path / "linkcase";
    fs::create_directories(linkroot / "Documents");
    fs::create_symlink(source, linkroot / "Documents/recovered_2.pdf");
    c = make();
    check("destination symlink refused", !FileClassifier(linkroot.string()).classify(c, source.string()) && get(source) == "xxabczz");
    fs::remove(linkroot / "Documents/recovered_2.pdf");
    fs::create_hard_link(source, linkroot / "Documents/recovered_2.pdf");
    c = make();
    check("destination hard link refused", !FileClassifier(linkroot.string()).classify(c, source.string()) && get(source) == "xxabczz");
    const auto redirect = tmp.path / "redirect";
    fs::create_directory(redirect);
    fs::create_directory_symlink(root / "Documents", redirect / "Documents");
    c = make();
    check("category symlink refused", !FileClassifier(redirect.string()).classify(c, source.string()));
    const auto fifo = tmp.path / "pipe";
    if (mkfifo(fifo.c_str(), 0600) != 0) throw std::runtime_error("mkfifo failed");
    c = make(); c.sourceImagePath = fifo.string();
    check("nonregular source refused", !classifier.classify(c, fifo.string()));
    c = make(); c.sourceImagePath = (tmp.path / "missing.img").string();
    check("missing source refused", !classifier.classify(c, c.sourceImagePath));
    const auto partialRoot = tmp.path / "partial";
    c = make(); c.validationState = ValidationState::PARTIAL; c.confidence = ConfidenceLevel::LOW;
    check("bounded partial candidate retained", FileClassifier(partialRoot.string()).classify(c, source.string()) && get(c.outputPath) == "abc");
    const auto large = tmp.path / "large.img";
    const std::string bytes(2 * 1024 * 1024 + 7, 'a');
    put(large, bytes);
    c = make(); c.sourceImagePath = large.string(); c.offsetStart = 1; c.offsetEnd = bytes.size();
    check("multi-chunk extraction", FileClassifier((tmp.path / "largecase").string()).classify(c, large.string()) && get(c.outputPath) == bytes.substr(1) && c.sha256.size() == 64);
    // Force a short write followed by EFBIG without filling a filesystem.
    struct rlimit previous{}, limited{};
    if (getrlimit(RLIMIT_FSIZE, &previous) != 0) throw std::runtime_error("getrlimit failed");
    limited = previous;
    limited.rlim_cur = 2;
    const auto previousHandler = std::signal(SIGXFSZ, SIG_IGN);
    if (previousHandler == SIG_ERR || setrlimit(RLIMIT_FSIZE, &limited) != 0)
        throw std::runtime_error("cannot inject write failure");
    c = make();
    const auto failureRoot = tmp.path / "writefailure";
    const bool result = FileClassifier(failureRoot.string()).classify(c, source.string());
    if (setrlimit(RLIMIT_FSIZE, &previous) != 0) throw std::runtime_error("cannot restore file size limit");
    std::signal(SIGXFSZ, previousHandler);
    check("write failure removes partial output and clears metadata", !result && c.outputPath.empty() && c.sha256.empty() && c.timestampUtc.empty() && !fs::exists(failureRoot / "Documents/recovered_2.pdf"));
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
