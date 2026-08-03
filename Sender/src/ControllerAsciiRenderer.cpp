#include "ControllerAsciiRenderer.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace {

constexpr std::size_t InnerWidth = 64;

std::string paddedLine(std::string content) {
    if (content.size() > InnerWidth) {
        content = content.substr(0, InnerWidth);
    }

    return "| " + content + std::string(InnerWidth - content.size(), ' ') + " |\n";
}

std::string border() {
    return "+" + std::string(InnerWidth + 2, '-') + "+\n";
}

}

std::string ControllerAsciiRenderer::render(
    const Controller& controller,
    const std::string& lastEvent,
    const XboxControllerMapper::AxisMap& axisMap) const {
    std::ostringstream output;

    output << border();
    output << paddedLine("Xbox Controller Forwarder");
    output << border();
    output << paddedLine("Device: " + trimToWidth(controller.name(), 56));
    output << paddedLine("Last:   " + trimToWidth(lastEvent, 56));
    output << border();

    output << paddedLine("Mapped Controls (raw Linux axis in brackets)");
    output << axisLine(controller, "Left Stick X", axisMap.leftStickX);
    output << axisLine(controller, "Left Stick Y", axisMap.leftStickY);
    output << axisLine(controller, "Right Stick X", axisMap.rightStickX);
    output << axisLine(controller, "Right Stick Y", axisMap.rightStickY);
    output << axisLine(controller, "Left Trigger", axisMap.leftTrigger);
    output << axisLine(controller, "Right Trigger", axisMap.rightTrigger);
    output << axisLine(controller, "D-pad X", axisMap.dpadX);
    output << axisLine(controller, "D-pad Y", axisMap.dpadY);

    output << border();
    std::vector<std::size_t> faceButtons;
    std::vector<std::size_t> shoulders;
    std::vector<std::size_t> menu;
    std::vector<std::size_t> stickClicks;
    std::vector<std::size_t> otherButtons;

    for (std::size_t index = 0; index < controller.buttonCount(); ++index) {
        const std::string& name = controller.button(index).name();
        if (nameInGroup(name, {"A", "B", "X", "Y"})) {
            faceButtons.push_back(index);
        } else if (nameInGroup(name, {"LB", "RB", "LT Button", "RT Button"})) {
            shoulders.push_back(index);
        } else if (nameInGroup(name, {"Select", "Start", "Guide"})) {
            menu.push_back(index);
        } else if (nameInGroup(name, {"Left Stick", "Right Stick"})) {
            stickClicks.push_back(index);
        } else if (name.rfind("D-Pad", 0) == 0) {
            continue;
        } else {
            otherButtons.push_back(index);
        }
    }

    output << buttonGroup(controller, "Face Buttons", faceButtons);
    output << buttonGroup(controller, "Shoulders / Trigger Buttons", shoulders);
    output << buttonGroup(controller, "Menu Buttons", menu);
    output << buttonGroup(controller, "Stick Clicks", stickClicks);
    output << buttonGroup(controller, "Other Buttons", otherButtons);
    output << border();

    return output.str();
}

std::string ControllerAsciiRenderer::buttonBadge(const Controller& controller, std::size_t index) {
    if (index >= controller.buttonCount()) {
        return "[--]";
    }

    std::ostringstream output;
    output << "[" << std::setw(2) << std::setfill('0') << index << (controller.button(index).isPressed() ? "*" : " ") << "]";
    return output.str();
}

std::string ControllerAsciiRenderer::buttonWithLabel(const Controller& controller, std::size_t index) {
    return controller.button(index).name() + " " + buttonBadge(controller, index);
}

std::string ControllerAsciiRenderer::buttonGroup(
    const Controller& controller,
    const std::string& title,
    const std::vector<std::size_t>& buttonIndexes) {
    std::ostringstream output;
    output << paddedLine(title);

    for (const std::size_t index : buttonIndexes) {
        if (index >= controller.buttonCount()) {
            continue;
        }
        output << paddedLine("  " + buttonWithLabel(controller, index));
    }

    if (buttonIndexes.empty()) {
        output << paddedLine("  (none reported)");
    }
    return output.str();
}

bool ControllerAsciiRenderer::nameInGroup(const std::string& name, const std::vector<std::string>& names) {
    return std::find(names.begin(), names.end(), name) != names.end();
}

std::string ControllerAsciiRenderer::axisLine(
    const Controller& controller,
    const std::string& label,
    std::size_t axisIndex) {
    std::ostringstream output;
    const float value = axisIndex < controller.axisCount() ? controller.axis(axisIndex) : 0.0f;
    output << std::left << std::setw(15) << label
           << " [" << std::right << std::setw(2) << axisIndex << "] "
           << std::fixed << std::setprecision(3) << std::setw(6) << value
           << " " << axisBar(value, 31);
    return paddedLine(output.str());
}

std::string ControllerAsciiRenderer::axisBar(float value, int width) {
    const int center = width / 2;
    const int marker = std::clamp(
        center + static_cast<int>(value * static_cast<float>(center)),
        0,
        width - 1);

    std::string bar(static_cast<std::size_t>(width), '-');
    bar[static_cast<std::size_t>(center)] = '|';
    bar[static_cast<std::size_t>(marker)] = '#';

    return bar;
}

std::string ControllerAsciiRenderer::trimToWidth(std::string value, std::size_t width) {
    if (value.size() <= width) {
        return value;
    }

    if (width <= 3) {
        return value.substr(0, width);
    }

    return value.substr(0, width - 3) + "...";
}
