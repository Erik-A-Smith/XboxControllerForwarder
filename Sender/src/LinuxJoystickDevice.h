#pragma once

#include "Controller.h"

#include <linux/joystick.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

class LinuxJoystickDevice {
public:
    class Disconnected : public std::runtime_error {
    public:
        explicit Disconnected(const std::string& message);
    };

    struct EventResult {
        std::string description;
        std::optional<std::size_t> buttonIndex;
        std::optional<bool> buttonPressed;
    };

    explicit LinuxJoystickDevice(std::string path);
    ~LinuxJoystickDevice();

    LinuxJoystickDevice(const LinuxJoystickDevice&) = delete;
    LinuxJoystickDevice& operator=(const LinuxJoystickDevice&) = delete;

    const std::string& path() const;
    const std::string& name() const;
    std::uint8_t axisCount() const;
    std::uint8_t buttonCount() const;
    std::size_t axisIndex(std::uint8_t axisCode) const;
    std::string axisMapDescription() const;

    static std::uint8_t axisCodeFromName(const std::string& name);
    static std::string axisCodeName(std::uint8_t code);

    Controller createController() const;
    std::optional<EventResult> readEvent(Controller& controller);

private:
    void closeDevice();

    static bool isDisconnectError(int error);
    static std::string buttonCodeName(std::uint16_t code, std::size_t fallbackIndex);
    static float normalizeAxisValue(std::int16_t value);
    static std::string eventTypeName(std::uint8_t type);

    std::string path_;
    int fd_;
    std::string name_;
    std::uint8_t axisCount_;
    std::uint8_t buttonCount_;
    std::vector<std::uint8_t> axisCodes_;
    std::vector<std::string> buttonLabels_;
};
