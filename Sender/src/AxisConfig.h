#pragma once

#include "XboxControllerMapper.h"

#include <cstdint>
#include <string>

class LinuxJoystickDevice;

struct AxisIdentityMap {
    std::uint8_t leftStickX;
    std::uint8_t leftStickY;
    std::uint8_t rightStickX;
    std::uint8_t rightStickY;
    std::uint8_t leftTrigger;
    std::uint8_t rightTrigger;
    std::uint8_t dpadX;
    std::uint8_t dpadY;

    static AxisIdentityMap xboxDefault();
    static AxisIdentityMap loadYaml(const std::string& path);
    XboxControllerMapper::AxisMap resolve(const LinuxJoystickDevice& device) const;
};
