#pragma once

#include "Controller.h"

#include <string>
#include <vector>

class ControllerAsciiRenderer {
public:
    std::string render(const Controller& controller, const std::string& lastEvent) const;

private:
    static std::string buttonBadge(const Controller& controller, std::size_t index);
    static std::string buttonWithLabel(const Controller& controller, std::size_t index);
    static std::string buttonGroup(const Controller& controller, const std::string& title, const std::vector<std::size_t>& buttonIndexes);
    static bool nameInGroup(const std::string& name, const std::vector<std::string>& names);
    static std::string joystickPanel(const Controller& controller, std::size_t index);
    static std::string axisBar(float value, int width);
    static std::string trimToWidth(std::string value, std::size_t width);
};
