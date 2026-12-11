#include "acquisition/DiskImager.h"
#include "acquisition/HashEngine.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;
using core::acquisition::DiskImager;
using core::acquisition::HashEngine;

struct TempDirectory {
    fs::path path;
    TempDirectory() {
        std::string pattern = (fs::temp_directory_path() / "resecure-test-XXXXXX").string();
        char* created = mkdtemp(pattern.data());
        if (!created) throw std::runtime_error("mkdtemp failed");
        path = created;
    }
    ~TempDirectory() { std::error_code ec; fs::remove_all(path, ec); }
};
void put(const fs::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary);
    out.write(content.data(), content.size());
    out.close();
    if (!out) throw std::runtime_error("Fixture creation failed");
}
std::string get(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
int main() {
    int failures = 0;
    auto check = [&](const char* name, bool ok) {
        std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
        failures += !ok;
    };
    TempDirectory tmp;
    HashEngine h;
    const std::string empty = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
    const std::string abc = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    check("SHA-256 empty", h.finalize() == empty);
    check("finalize idempotent", h.finalize() == empty);
    check("reject updates after finalize", !h.update("x", 1));
    h.reset();
    check("streaming update", h.update("a", 1) && h.update("bc", 2));
    check("SHA-256 abc", h.finalize() == abc);

    const auto source = tmp.path / "source.img";
    put(source, "abc");
    core::drive::DriveInfo drive;
    drive.devicePath = source.string();
    drive.capacityBytes = 3;
    const auto output = tmp.path / "copy.img";
    auto r = DiskImager::acquire(drive, output.string());
    check("complete acquisition", r.success && r.bytesRead == 3 && get(output) == "abc" && r.sha256 == abc);

    drive.capacityBytes = 6;
    r = DiskImager::acquire(drive, (tmp.path / "partial.img").string());
    check("reject early EOF", !r.success && r.bytesRead == 3 && r.sha256.empty() && !r.errorMessage.empty());

    drive.capacityBytes = 3;
    const auto existing = tmp.path / "existing.img";
    put(existing, "preserve me");
    r = DiskImager::acquire(drive, existing.string());
    check("existing output preserved", !r.success && get(existing) == "preserve me");
    const auto link = tmp.path / "link.img";
    fs::create_symlink(existing, link);
    r = DiskImager::acquire(drive, link.string());
    check("symlink output refused", !r.success && get(existing) == "preserve me");
    r = DiskImager::acquire(drive, source.string());
    check("source cannot be output", !r.success && get(source) == "abc");
    drive.capacityBytes = 0;
    r = DiskImager::acquire(drive, (tmp.path / "zero.img").string());
    check("unknown capacity refused", !r.success && !fs::exists(tmp.path / "zero.img"));
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
