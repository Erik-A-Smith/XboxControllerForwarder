#include "LinuxJoystickDevice.h"

#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

LinuxJoystickDevice::Disconnected::Disconnected(const std::string& message)
    : std::runtime_error(message) {
}

LinuxJoystickDevice::LinuxJoystickDevice(std::string path)
    : path_(std::move(path)),
      fd_(-1),
      name_("Unknown Controller"),
      axisCount_(0),
      buttonCount_(0),
      axisCodes_(),
      buttonLabels_() {
    fd_ = open(path_.c_str(), O_RDONLY | O_NONBLOCK);
    if (fd_ < 0) {
        throw std::runtime_error("Unable to open " + path_ + ": " + std::strerror(errno));
    }

    char nameBuffer[128] = {};
    if (ioctl(fd_, JSIOCGNAME(sizeof(nameBuffer)), nameBuffer) >= 0) {
        name_ = nameBuffer;
    }

    ioctl(fd_, JSIOCGAXES, &axisCount_);
    ioctl(fd_, JSIOCGBUTTONS, &buttonCount_);

    std::array<std::uint8_t, ABS_CNT> axisMap = {};
    if (ioctl(fd_, JSIOCGAXMAP, axisMap.data()) < 0) {
        throw std::runtime_error("Unable to read axis map for " + path_ + ": " + std::strerror(errno));
    }
    axisCodes_.assign(axisMap.begin(), axisMap.begin() + axisCount_);

    std::array<std::uint16_t, KEY_MAX - BTN_MISC + 1> buttonMap = {};
    if (ioctl(fd_, JSIOCGBTNMAP, buttonMap.data()) >= 0) {
        buttonLabels_.reserve(buttonCount_);
        for (std::size_t index = 0; index < buttonCount_; ++index) {
            buttonLabels_.push_back(buttonCodeName(buttonMap[index], index));
        }
    }

    if (buttonLabels_.size() != buttonCount_) {
        buttonLabels_.clear();
        buttonLabels_.reserve(buttonCount_);
        for (std::size_t index = 0; index < buttonCount_; ++index) {
            buttonLabels_.push_back("Button " + std::to_string(index));
        }
    }
}

LinuxJoystickDevice::~LinuxJoystickDevice() {
    closeDevice();
}

void LinuxJoystickDevice::closeDevice() {
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

const std::string& LinuxJoystickDevice::path() const {
    return path_;
}

const std::string& LinuxJoystickDevice::name() const {
    return name_;
}

std::uint8_t LinuxJoystickDevice::axisCount() const {
    return axisCount_;
}

std::uint8_t LinuxJoystickDevice::buttonCount() const {
    return buttonCount_;
}

std::size_t LinuxJoystickDevice::axisIndex(std::uint8_t axisCode) const {
    for (std::size_t index = 0; index < axisCodes_.size(); ++index) {
        if (axisCodes_[index] == axisCode) {
            return index;
        }
    }

    throw std::invalid_argument(
        "Controller does not expose " + axisCodeName(axisCode) +
        ". Available axes: " + axisMapDescription());
}

std::string LinuxJoystickDevice::axisMapDescription() const {
    std::ostringstream output;
    for (std::size_t index = 0; index < axisCodes_.size(); ++index) {
        if (index > 0) {
            output << ", ";
        }
        output << index << "=" << axisCodeName(axisCodes_[index]);
    }
    return output.str();
}

std::uint8_t LinuxJoystickDevice::axisCodeFromName(const std::string& name) {
    static const std::unordered_map<std::string, std::uint8_t> codes = {
        {"ABS_X", ABS_X}, {"ABS_Y", ABS_Y}, {"ABS_Z", ABS_Z},
        {"ABS_RX", ABS_RX}, {"ABS_RY", ABS_RY}, {"ABS_RZ", ABS_RZ},
        {"ABS_THROTTLE", ABS_THROTTLE}, {"ABS_RUDDER", ABS_RUDDER},
        {"ABS_WHEEL", ABS_WHEEL}, {"ABS_GAS", ABS_GAS}, {"ABS_BRAKE", ABS_BRAKE},
        {"ABS_HAT0X", ABS_HAT0X}, {"ABS_HAT0Y", ABS_HAT0Y},
        {"ABS_HAT1X", ABS_HAT1X}, {"ABS_HAT1Y", ABS_HAT1Y},
        {"ABS_HAT2X", ABS_HAT2X}, {"ABS_HAT2Y", ABS_HAT2Y},
        {"ABS_HAT3X", ABS_HAT3X}, {"ABS_HAT3Y", ABS_HAT3Y}
    };
    const auto found = codes.find(name);
    if (found == codes.end()) {
        throw std::invalid_argument("Unknown Linux axis name: " + name);
    }
    return found->second;
}

std::string LinuxJoystickDevice::axisCodeName(std::uint8_t code) {
    static const std::unordered_map<std::uint8_t, std::string> names = {
        {ABS_X, "ABS_X"}, {ABS_Y, "ABS_Y"}, {ABS_Z, "ABS_Z"},
        {ABS_RX, "ABS_RX"}, {ABS_RY, "ABS_RY"}, {ABS_RZ, "ABS_RZ"},
        {ABS_THROTTLE, "ABS_THROTTLE"}, {ABS_RUDDER, "ABS_RUDDER"},
        {ABS_WHEEL, "ABS_WHEEL"}, {ABS_GAS, "ABS_GAS"}, {ABS_BRAKE, "ABS_BRAKE"},
        {ABS_HAT0X, "ABS_HAT0X"}, {ABS_HAT0Y, "ABS_HAT0Y"},
        {ABS_HAT1X, "ABS_HAT1X"}, {ABS_HAT1Y, "ABS_HAT1Y"},
        {ABS_HAT2X, "ABS_HAT2X"}, {ABS_HAT2Y, "ABS_HAT2Y"},
        {ABS_HAT3X, "ABS_HAT3X"}, {ABS_HAT3Y, "ABS_HAT3Y"}
    };
    const auto found = names.find(code);
    return found == names.end() ? "ABS_" + std::to_string(code) : found->second;
}

Controller LinuxJoystickDevice::createController() const {
    return Controller(name_, buttonLabels_, axisCount_);
}

std::optional<LinuxJoystickDevice::EventResult> LinuxJoystickDevice::readEvent(Controller& controller) {
    js_event event = {};
    const ssize_t bytesRead = read(fd_, &event, sizeof(event));

    if (bytesRead < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return std::nullopt;
        }

        const int error = errno;
        if (isDisconnectError(error)) {
            closeDevice();
            throw Disconnected("Controller disconnected from " + path_ + ": " + std::strerror(error));
        }

        throw std::runtime_error("Unable to read " + path_ + ": " + std::strerror(errno));
    }

    if (bytesRead == 0) {
        closeDevice();
        throw Disconnected("Controller disconnected from " + path_);
    }

    if (bytesRead != sizeof(event)) {
        return std::nullopt;
    }

    const std::uint8_t eventType = event.type & ~JS_EVENT_INIT;
    const bool isInitialState = (event.type & JS_EVENT_INIT) != 0;
    std::string description = isInitialState ? "initial " : "";

    if (eventType == JS_EVENT_BUTTON) {
        if (event.number < controller.buttonCount()) {
            controller.setButton(event.number, event.value != 0);
        }

        description += eventTypeName(eventType)
            + " " + std::to_string(event.number)
            + "=" + (event.value != 0 ? "down" : "up");
        return EventResult{description, event.number, event.value != 0};
    }

    if (eventType == JS_EVENT_AXIS) {
        if (event.number < controller.axisCount()) {
            controller.setAxis(event.number, normalizeAxisValue(event.value));
        }

        description += eventTypeName(eventType)
            + " " + std::to_string(event.number)
            + "=" + std::to_string(event.value);
        return EventResult{description, std::nullopt, std::nullopt};
    }

    return std::nullopt;
}

bool LinuxJoystickDevice::isDisconnectError(int error) {
    return error == ENODEV || error == ENXIO || error == EIO;
}

std::string LinuxJoystickDevice::buttonCodeName(std::uint16_t code, std::size_t fallbackIndex) {
    switch (code) {
        case BTN_SOUTH: return "A";
        case BTN_EAST: return "B";
        case BTN_NORTH: return "X";
        case BTN_WEST: return "Y";
        case BTN_TL: return "LB";
        case BTN_TR: return "RB";
        case BTN_TL2: return "LT Button";
        case BTN_TR2: return "RT Button";
        case BTN_SELECT: return "Select";
        case BTN_START: return "Start";
        case BTN_MODE: return "Guide";
        case BTN_THUMBL: return "Left Stick";
        case BTN_THUMBR: return "Right Stick";
#ifdef BTN_DPAD_UP
        case BTN_DPAD_UP: return "D-Pad Up";
        case BTN_DPAD_DOWN: return "D-Pad Down";
        case BTN_DPAD_LEFT: return "D-Pad Left";
        case BTN_DPAD_RIGHT: return "D-Pad Right";
#endif
        default:
            return "Button " + std::to_string(fallbackIndex);
    }
}

float LinuxJoystickDevice::normalizeAxisValue(std::int16_t value) {
    if (value < 0) {
        return static_cast<float>(value) / 32768.0f;
    }

    return static_cast<float>(value) / 32767.0f;
}

std::string LinuxJoystickDevice::eventTypeName(std::uint8_t type) {
    switch (type) {
        case JS_EVENT_BUTTON:
            return "button";
        case JS_EVENT_AXIS:
            return "axis";
        default:
            return "unknown";
    }
}
