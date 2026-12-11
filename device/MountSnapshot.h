#pragma once
#include <filesystem>
#include <fstream>
#include <istream>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <sys/sysmacros.h>

namespace core::drive {
// A mount snapshot is diagnostic only, never permission to erase a disk.
struct MountSnapshot {
    bool complete = false;
    bool mounted = false;
    bool system = false;
    std::vector<std::string> points;
};
inline bool validDeviceId(const std::string& id) {
    const auto colon = id.find(':');
    return colon != std::string::npos && colon > 0 && colon + 1 < id.size() &&
        id.find_first_not_of("0123456789", 0) == colon &&
        id.find_first_not_of("0123456789", colon + 1) == std::string::npos;
}
inline MountSnapshot parseMountInfo(std::istream& in, const std::set<std::string>& ids) {
    MountSnapshot result;
    if (ids.empty()) return result;
    for (const auto& id : ids) if (!validDeviceId(id)) return result;
    std::string line;
    bool seen = false;
    while (std::getline(in, line)) {
        std::istringstream row(line);
        std::string mountId, parent, dev, root, point, options, field;
        if (!(row >> mountId >> parent >> dev >> root >> point >> options) || !validDeviceId(dev)) return result;
        bool separator = false;
        while (row >> field) if (field == "-") { separator = true; break; }
        std::string type, source, superOptions;
        if (!separator || !(row >> type >> source >> superOptions)) return result;
        seen = true;
        if (ids.count(dev)) {
            result.mounted = true;
            result.points.push_back(point); // retain kernel-escaped spelling for display
            if (point == "/" || point == "/boot" || point == "/boot/efi" ||
                point == "/home" || point == "/usr" || point == "/etc" || point == "/var") result.system = true;
        }
    }
    result.complete = seen && in.eof() && !in.bad();
    return result;
}
inline MountSnapshot inspectMounts(const std::string& path) {
    namespace fs = std::filesystem;
    struct stat st{};
    if (::stat(path.c_str(), &st) != 0 || !S_ISBLK(st.st_mode)) return {};
    const auto id = std::to_string(major(st.st_rdev)) + ":" + std::to_string(minor(st.st_rdev));
    std::error_code ec;
    const auto sys = fs::canonical(fs::path("/sys/dev/block") / id, ec);
    if (ec) return {};
    std::ifstream own(sys / "dev");
    std::string actual;
    if (!(own >> actual) || actual != id) return {};
    // For a partition, report unknown rather than mistake it for a whole disk.
    if (fs::exists(sys / "partition", ec) || ec) return {};
    std::set<std::string> ids{id};
    for (fs::directory_iterator it(sys, ec), end; !ec && it != end; it.increment(ec)) {
        if (fs::exists(it->path() / "partition", ec)) {
            std::ifstream child(it->path() / "dev");
            std::string childId;
            if (!(child >> childId) || !validDeviceId(childId)) return {};
            ids.insert(childId);
        }
        if (ec) return {};
    }
    if (ec) return {};
    std::ifstream mounts("/proc/self/mountinfo");
    if (!mounts) return {};
    return parseMountInfo(mounts, ids);
}
} // namespace core::drive
