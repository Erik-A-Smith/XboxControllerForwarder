#pragma once

#include "Controller.h"
#include "Protocol.h"

#include <cstdint>
#include <string>

class XboxControllerMapper {
public:
    struct AxisMap {
        std::size_t leftStickX;
        std::size_t leftStickY;
        std::size_t rightStickX;
        std::size_t rightStickY;
        std::size_t leftTrigger;
        std::size_t rightTrigger;
        std::size_t dpadX;
        std::size_t dpadY;
    };

    XboxControllerMapper();
    explicit XboxControllerMapper(AxisMap axisMap);

    static AxisMap defaultAxisMap();
    static AxisMap legacyAxisMap();

    Protocol::XboxStatePacket createPacket(const Controller& controller, std::uint32_t sequence) const;

private:
    static bool buttonPressed(const Controller& controller, const std::string& name);
    static void setButtonIfPressed(std::uint32_t& buttons, Protocol::ButtonBits bit, const Controller& controller, const std::string& name);
    static float axisOrZero(const Controller& controller, std::size_t index);
    static std::int16_t axisToInt16(float value);
    static std::uint8_t triggerToByte(float value);
    static std::int8_t dpadValue(float axis);

    AxisMap axisMap_;
};
