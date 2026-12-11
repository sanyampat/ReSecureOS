#pragma once

#include "DeviceCapabilities.h"
#include "SanitizationResult.h"
#include "../device/DriveInfo.h"

#include <memory>
#include <string>

namespace core::sanitization {

/// Read-only capability inspection and fail-closed execution entry point.
/// Destructive dispatch is temporarily disabled pending safety validation.
class SanitizationEngine {
public:
    SanitizationEngine()  = default;
    ~SanitizationEngine() = default;

    /// Return a blocked result without opening the target.
    SanitizationResult executeSanitization(const core::drive::DriveInfo& drive);

    /// Probe only — returns the capabilities snapshot without wiping anything.
    DeviceCapabilities probeCapabilities(const core::drive::DriveInfo& drive) const;
};

} // namespace core::sanitization