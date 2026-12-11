#include "acquisition/DiskImager.h"
#include "acquisition/HashEngine.h"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/resource.h>
#include <unistd.h>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using core::acquisition::HashEngine;
constexpr std::size_t MiB = 1024 * 1024;

class TemporaryDirectory {
public:
    TemporaryDirectory() {
        auto pattern = (fs::temp_directory_path() / "resecure-bench-XXXXXX").string();
        std::vector<char> name(pattern.begin(), pattern.end());
        name.push_back('\0');
        const char* created = mkdtemp(name.data());
        if (!created) throw std::runtime_error("Cannot create private temporary directory");
        path = created;
    }
    ~TemporaryDirectory() { std::error_code ec; fs::remove_all(path, ec); }
    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
    fs::path path;
};

void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void report(const char* name, std::size_t bytes, unsigned run, Clock::duration elapsed) {
    const double seconds = std::chrono::duration<double>(elapsed).count();
    check(seconds > 0, "Invalid elapsed time");
    std::cout << name << ',' << bytes << ',' << run << ',' << std::fixed
              << std::setprecision(6) << seconds << ',' << std::setprecision(2)
              << (static_cast<double>(bytes) / MiB / seconds) << '\n';
}

std::string fileHash(const fs::path& path, std::size_t expected) {
    std::ifstream file(path, std::ios::binary);
    check(static_cast<bool>(file), "Cannot read generated output");
    HashEngine hash;
    std::vector<char> buffer(MiB);
    std::size_t bytes = 0;
    while (file.read(buffer.data(), buffer.size()) || file.gcount() > 0) {
        const auto count = static_cast<std::size_t>(file.gcount());
        bytes += count;
        check(hash.update(buffer.data(), count), "Output hash update failed");
    }
    check(file.eof() && !file.bad() && bytes == expected, "Output read or length mismatch");
    return hash.finalize();
}

int main(int argc, char** argv) {
    try {
        // Deliberately accept no source/device path; only private synthetic files.
        if (argc != 1 && !(argc == 2 && std::string(argv[1]) == "--smoke")) {
            std::cerr << "Usage: acquisition-benchmark [--smoke]\n";
            return 2;
        }
        const bool smoke = argc == 2;
        const std::vector<std::size_t> sizes = smoke ? std::vector<std::size_t>{MiB}
                                                     : std::vector<std::size_t>{16*MiB, 64*MiB};
        const unsigned runs = smoke ? 1 : 5;
        TemporaryDirectory temp;
        std::vector<unsigned char> block(MiB);
        // Fixed non-secret fixture; no dependence on user files or block devices.
        uint32_t state = 0x12345678u;
        for (auto& b : block) {
            state ^= state << 13; state ^= state >> 17; state ^= state << 5;
            b = static_cast<unsigned char>(state);
        }
        std::cerr << "Synthetic regular files in " << temp.path
                  << "; warm-cache possible; acquisition includes fsync.\n";
        std::cout << "benchmark,bytes,run,seconds,mib_per_second\n";
        for (const auto size : sizes) {
            check(fs::space(temp.path).available >= 2*size + MiB, "Insufficient temporary disk space");
            const auto input = temp.path / "source.img";
            const auto output = temp.path / "copy.img";
            std::ofstream fixture(input, std::ios::binary | std::ios::trunc);
            check(static_cast<bool>(fixture), "Cannot create synthetic fixture");
            HashEngine reference;
            for (std::size_t n = 0; n < size; n += block.size()) {
                fixture.write(reinterpret_cast<const char*>(block.data()), block.size());
                check(static_cast<bool>(fixture) && reference.update(block.data(), block.size()), "Fixture creation failed");
            }
            fixture.close();
            check(static_cast<bool>(fixture), "Fixture close failed");
            const auto expected = reference.finalize();
            check(expected.size() == 64, "Fixture hash failed");
            core::drive::DriveInfo drive;
            drive.devicePath = input.string();
            drive.capacityBytes = size;
            for (unsigned run = 0; run <= runs; ++run) {
                const auto hashStart = Clock::now();
                HashEngine hash;
                for (std::size_t n = 0; n < size; n += block.size())
                    check(hash.update(block.data(), block.size()), "Benchmark hash update failed");
                const auto digest = hash.finalize();
                const auto hashElapsed = Clock::now() - hashStart;
                check(digest == expected, "Benchmark digest mismatch");
                const auto copyStart = Clock::now();
                const auto result = core::acquisition::DiskImager::acquire(drive, output.string());
                const auto copyElapsed = Clock::now() - copyStart;
                if (!result.success) throw std::runtime_error(result.errorMessage);
                check(result.bytesRead == size && result.sha256 == expected &&
                      fs::file_size(output) == size && fileHash(output, size) == expected,
                      "Acquisition verification failed");
                check(fs::remove(output), "Cannot remove generated output");
                if (run != 0) { // exclude one warm-up iteration
                    report("sha256_memory", size, run, hashElapsed);
                    report("acquisition_file", size, run, copyElapsed);
                }
            }
            check(fs::remove(input), "Cannot remove synthetic fixture");
        }
        struct rusage usage{};
        if (getrusage(RUSAGE_SELF, &usage) == 0)
            std::cerr << "Process peak RSS (KiB, whole run): " << usage.ru_maxrss << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Benchmark failed: " << e.what() << '\n';
        return 1;
    }
}
