#include "device/MountSnapshot.h"
#include "sanitization/SanitizationEngine.h"
#include <iostream>
#include <cstdlib>
using core::drive::parseMountInfo;
int main() {
    int failures = 0;
    auto check = [&](const char* name, bool pass) { std::cout << (pass ? "PASS " : "FAIL ") << name << '\n'; failures += !pass; };
    auto parse = [](const std::string& s) { std::istringstream in(s); return parseMountInfo(in, {"8:0", "8:1"}); };
    auto mounted = parse("23 1 8:1 / /home rw - ext4 /dev/disk/by-uuid/example rw\n");
    check("partition alias recognized by device identity", mounted.complete && mounted.mounted && mounted.system);
    auto unrelated = parse("23 1 8:10 / /mnt rw - ext4 /dev/sda10 rw\n");
    check("unrelated major/minor not matched", unrelated.complete && !unrelated.mounted);
    auto direct = parse("23 1 8:0 / /mnt rw shared:1 - ext4 /dev/sda rw\n");
    check("whole disk mounted", direct.complete && direct.mounted && !direct.system);
    check("empty mount data unknown", !parse("").complete);
    check("malformed mount data unknown", !parse("broken line\n").complete);
    check("missing separator unknown", !parse("23 1 8:0 / /mnt rw ext4 /dev/sda rw\n").complete);
    check("invalid device identifier unknown", !parse("23 1 8:x / /mnt rw - ext4 /dev/sda rw\n").complete);
    auto partial = parse("23 1 8:1 / / rw - ext4 /dev/sda1 rw\nbroken\n");
    check("partial snapshot preserves known mount but remains unknown", !partial.complete && partial.mounted && partial.system);
    check("missing target unknown", !core::drive::inspectMounts("").complete);
    core::sanitization::SanitizationEngine engine;
    core::drive::DriveInfo target;
    target.devicePath = "/nonexistent-synthetic-test-target";
    auto r = engine.executeSanitization(target);
    check("engine blocks without target access", r.blocked && !r.success && !r.wipePassed && r.assuranceLevel == core::sanitization::AssuranceLevel::NONE);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
