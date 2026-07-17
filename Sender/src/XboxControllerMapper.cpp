#include "XboxControllerMapper.h"

#include <algorithm>
#include <cmath>
#include <limits>

XboxControllerMapper::XboxControllerMapper()
    : axisMap_(defaultAxisMap()) {
}

XboxControllerMapper::XboxControllerMapper(AxisMap axisMap)
    : axisMap_(axisMap) {
}

XboxControllerMapper::AxisMap XboxControllerMapper::defaultAxisMap() {
    return AxisMap{
        0, // left stick X
        1, // left stick Y
        2, // right stick X
        3, // right stick Y
        5, // left trigger
        4, // right trigger
        6, // D-pad X
        7  // D-pad Y
    };
}

XboxControllerMapper::AxisMap XboxControllerMapper::legacyAxisMap() {
    return AxisMap{
        0, // left stick X
        1, // left stick Y
        3, // right stick X
        4, // right stick Y
        2, // left trigger
        5, // right trigger
        6, // D-pad X
        7  // D-pad Y
    };
}

Protocol::XboxStatePacket XboxControllerMapper::createPacket(const Controller& controller, std::uint32_t sequence) const {
    std::uint32_t buttons = 0;
    setButtonIfPressed(buttons, Protocol::A, controller, "A");
    setButtonIfPressed(buttons, Protocol::B, controller, "B");
    setButtonIfPressed(buttons, Protocol::X, controller, "X");
    setButtonIfPressed(buttons, Protocol::Y, controller, "Y");
    setButtonIfPressed(buttons, Protocol::LeftBumper, controller, "LB");
    setButtonIfPressed(buttons, Protocol::RightBumper, controller, "RB");
    setButtonIfPressed(buttons, Protocol::Back, controller, "Select");
    setButtonIfPressed(buttons, Protocol::Start, controller, "Start");
    setButtonIfPressed(buttons, Protocol::Guide, controller, "Guide");
    setButtonIfPressed(buttons, Protocol::LeftStick, controller, "Left Stick");
    setButtonIfPressed(buttons, Protocol::RightStick, controller, "Right Stick");

    const std::int8_t dpadX = dpadValue(axisOrZero(controller, axisMap_.dpadX));
    const std::int8_t dpadY = dpadValue(axisOrZero(controller, axisMap_.dpadY));
    if (dpadX < 0) {
        buttons |= Protocol::DPadLeft;
    } else if (dpadX > 0) {
        buttons |= Protocol::DPadRight;
    }

    if (dpadY < 0) {
        buttons |= Protocol::DPadUp;
    } else if (dpadY > 0) {
        buttons |= Protocol::DPadDown;
    }

    return Protocol::XboxStatePacket{
        Protocol::Magic,
        Protocol::Version,
        Protocol::PacketSize,
        sequence,
        buttons,
        axisToInt16(axisOrZero(controller, axisMap_.leftStickX)),
        axisToInt16(axisOrZero(controller, axisMap_.leftStickY)),
        axisToInt16(axisOrZero(controller, axisMap_.rightStickX)),
        axisToInt16(axisOrZero(controller, axisMap_.rightStickY)),
        triggerToByte(axisOrZero(controller, axisMap_.leftTrigger)),
        triggerToByte(axisOrZero(controller, axisMap_.rightTrigger)),
        dpadX,
        dpadY,
        {0, 0, 0, 0, 0, 0}
    };
}

bool XboxControllerMapper::buttonPressed(const Controller& controller, const std::string& name) {
    for (std::size_t index = 0; index < controller.buttonCount(); ++index) {
        if (controller.button(index).name() == name) {
            return controller.button(index).isPressed();
        }
    }

    return false;
}

void XboxControllerMapper::setButtonIfPressed(std::uint32_t& buttons, Protocol::ButtonBits bit, const Controller& controller, const std::string& name) {
    if (buttonPressed(controller, name)) {
        buttons |= bit;
    }
}

float XboxControllerMapper::axisOrZero(const Controller& controller, std::size_t index) {
    if (index >= controller.axisCount()) {
        return 0.0f;
    }

    return controller.axis(index);
}

std::int16_t XboxControllerMapper::axisToInt16(float value) {
    const float clamped = std::clamp(value, -1.0f, 1.0f);
    const float scale = clamped < 0.0f
        ? static_cast<float>(std::numeric_limits<std::int16_t>::max()) + 1.0f
        : static_cast<float>(std::numeric_limits<std::int16_t>::max());

    return static_cast<std::int16_t>(std::lround(clamped * scale));
}

std::uint8_t XboxControllerMapper::triggerToByte(float value) {
    const float normalized = (std::clamp(value, -1.0f, 1.0f) + 1.0f) * 0.5f;
    return static_cast<std::uint8_t>(std::lround(normalized * 255.0f));
}

std::int8_t XboxControllerMapper::dpadValue(float axis) {
    if (axis < -0.5f) {
        return -1;
    }

    if (axis > 0.5f) {
        return 1;
    }

    return 0;
}
