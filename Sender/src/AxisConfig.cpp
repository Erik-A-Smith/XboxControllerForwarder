#include "AxisConfig.h"

#include "LinuxJoystickDevice.h"

#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace {

std::string trim(const std::string& value) {
    const std::size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const std::size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string unquote(std::string value) {
    if (value.size() >= 2 && ((value.front() == '\'' && value.back() == '\'') ||
                              (value.front() == '"' && value.back() == '"'))) {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

}

AxisIdentityMap AxisIdentityMap::xboxDefault() {
    return AxisIdentityMap{ABS_X, ABS_Y, ABS_RX, ABS_RY, ABS_Z, ABS_RZ, ABS_HAT0X, ABS_HAT0Y};
}

AxisIdentityMap AxisIdentityMap::loadYaml(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Unable to open axis config: " + path);
    }

    std::unordered_map<std::string, std::uint8_t> values;
    bool inAxes = false;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        if (trim(line).empty()) {
            continue;
        }

        const std::size_t indentation = line.find_first_not_of(" \t");
        const std::string content = trim(line);
        if (indentation == 0) {
            inAxes = content == "axes:";
            if (!inAxes) {
                throw std::invalid_argument(path + ":" + std::to_string(lineNumber) +
                    ": only the top-level 'axes:' section is supported");
            }
            continue;
        }
        if (!inAxes) {
            throw std::invalid_argument(path + ":" + std::to_string(lineNumber) + ": expected 'axes:'");
        }

        const std::size_t separator = content.find(':');
        if (separator == std::string::npos) {
            throw std::invalid_argument(path + ":" + std::to_string(lineNumber) + ": expected key: value");
        }
        const std::string key = trim(content.substr(0, separator));
        const std::string value = unquote(trim(content.substr(separator + 1)));
        if (key.empty() || value.empty()) {
            throw std::invalid_argument(path + ":" + std::to_string(lineNumber) + ": empty axis key or value");
        }
        if (!values.emplace(key, LinuxJoystickDevice::axisCodeFromName(value)).second) {
            throw std::invalid_argument(path + ":" + std::to_string(lineNumber) + ": duplicate key: " + key);
        }
    }

    const std::unordered_set<std::string> required = {
        "left_stick_x", "left_stick_y", "right_stick_x", "right_stick_y",
        "left_trigger", "right_trigger", "dpad_x", "dpad_y"
    };
    for (const auto& entry : values) {
        if (required.count(entry.first) == 0) {
            throw std::invalid_argument(path + ": unknown axis mapping: " + entry.first);
        }
    }
    for (const std::string& key : required) {
        if (values.count(key) == 0) {
            throw std::invalid_argument(path + ": missing axis mapping: " + key);
        }
    }

    return AxisIdentityMap{
        values.at("left_stick_x"), values.at("left_stick_y"),
        values.at("right_stick_x"), values.at("right_stick_y"),
        values.at("left_trigger"), values.at("right_trigger"),
        values.at("dpad_x"), values.at("dpad_y")
    };
}

XboxControllerMapper::AxisMap AxisIdentityMap::resolve(const LinuxJoystickDevice& device) const {
    return XboxControllerMapper::AxisMap{
        device.axisIndex(leftStickX), device.axisIndex(leftStickY),
        device.axisIndex(rightStickX), device.axisIndex(rightStickY),
        device.axisIndex(leftTrigger), device.axisIndex(rightTrigger),
        device.axisIndex(dpadX), device.axisIndex(dpadY)
    };
}
