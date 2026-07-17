#pragma once

#include "Inputs/Button.h"
#include "Inputs/Joystick.h"

#include <cstddef>
#include <string>
#include <vector>

class Controller {
public:
    Controller(std::string name, std::size_t buttonCount, std::size_t axisCount);
    Controller(std::string name, std::vector<std::string> buttonLabels, std::size_t axisCount);

    const std::string& name() const;
    std::size_t buttonCount() const;
    std::size_t axisCount() const;
    std::size_t joystickCount() const;
    float axis(std::size_t index) const;

    Inputs::Button& button(std::size_t index);
    const Inputs::Button& button(std::size_t index) const;

    Inputs::Joystick& joystick(std::size_t index);
    const Inputs::Joystick& joystick(std::size_t index) const;

    void setButton(std::size_t index, bool pressed);
    void setAxis(std::size_t index, float value);
    void reset();
    std::string stateString() const;

private:
    static std::vector<Inputs::Button> createButtons(std::size_t count);
    static std::vector<Inputs::Button> createButtons(const std::vector<std::string>& labels);
    static std::vector<Inputs::Joystick> createJoysticks(std::size_t axisCount);

    std::string name_;
    std::size_t axisCount_;
    std::vector<Inputs::Button> buttons_;
    std::vector<float> axes_;
    std::vector<Inputs::Joystick> joysticks_;
};
