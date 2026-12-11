#include "SanitizationEngine.h"
#include "DeviceCapabilityProbe.h"
namespace core::sanitization {

DeviceCapabilities SanitizationEngine::probeCapabilities(const core::drive::DriveInfo& drive) const {
    DeviceCapabilityProbe probe;
    return probe.probe(drive);
}

SanitizationResult SanitizationEngine::executeSanitization(const core::drive::DriveInfo& drive) {
    // Temporary fail-closed hold. A local mount snapshot cannot establish
    // exclusive ownership, controller-wide command scope or cross-namespace safety.
    // Do not open or probe the target in this execution entry point.
    SanitizationResult result;
    result.devicePath = drive.devicePath;
    result.blocked = true;
    result.error = "Sanitization disabled pending device-safety validation.";
    return result;
}

} // namespace core::sanitization
