#include "Controller.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <utility>

Controller::Controller(std::string name, std::size_t buttonCount, std::size_t axisCount)
    : name_(std::move(name)),
      axisCount_(axisCount),
      buttons_(createButtons(buttonCount)),
      axes_(axisCount, 0.0f),
      joysticks_(createJoysticks(axisCount)) {
}

Controller::Controller(std::string name, std::vector<std::string> buttonLabels, std::size_t axisCount)
    : name_(std::move(name)),
      axisCount_(axisCount),
      buttons_(createButtons(buttonLabels)),
      axes_(axisCount, 0.0f),
      joysticks_(createJoysticks(axisCount)) {
}

const std::string& Controller::name() const {
    return name_;
}

std::size_t Controller::buttonCount() const {
    return buttons_.size();
}

std::size_t Controller::axisCount() const {
    return axisCount_;
}

std::size_t Controller::joystickCount() const {
    return joysticks_.size();
}

float Controller::axis(std::size_t index) const {
    return axes_.at(index);
}

Inputs::Button& Controller::button(std::size_t index) {
    return buttons_.at(index);
}

const Inputs::Button& Controller::button(std::size_t index) const {
    return buttons_.at(index);
}

Inputs::Joystick& Controller::joystick(std::size_t index) {
    return joysticks_.at(index);
}

const Inputs::Joystick& Controller::joystick(std::size_t index) const {
    return joysticks_.at(index);
}

void Controller::setButton(std::size_t index, bool pressed) {
    button(index).setPressed(pressed);
}

void Controller::setAxis(std::size_t index, float value) {
    if (index >= axisCount_) {
        throw std::out_of_range("Controller axis index is out of range");
    }

    axes_.at(index) = value;

    Inputs::Joystick& targetJoystick = joystick(index / 2);
    if (index % 2 == 0) {
        targetJoystick.setX(value);
    } else {
        targetJoystick.setY(value);
    }
}

void Controller::reset() {
    for (Inputs::Button& controllerButton : buttons_) {
        controllerButton.release();
    }

    for (Inputs::Joystick& controllerJoystick : joysticks_) {
        controllerJoystick.center();
    }

    std::fill(axes_.begin(), axes_.end(), 0.0f);
}

std::string Controller::stateString() const {
    std::ostringstream output;

    output << name_ << " | buttons:";
    for (std::size_t index = 0; index < buttons_.size(); ++index) {
        output << " " << index << "=" << (buttons_[index].isPressed() ? "down" : "up");
    }

    output << " | joysticks:";
    for (std::size_t index = 0; index < joysticks_.size(); ++index) {
        output << " " << index
               << "=(" << joysticks_[index].xAsInt16()
               << "," << joysticks_[index].yAsInt16()
               << ")";
    }

    return output.str();
}

std::vector<Inputs::Button> Controller::createButtons(std::size_t count) {
    std::vector<Inputs::Button> buttons;
    buttons.reserve(count);

    for (std::size_t index = 0; index < count; ++index) {
        buttons.emplace_back("Button " + std::to_string(index));
    }

    return buttons;
}

std::vector<Inputs::Button> Controller::createButtons(const std::vector<std::string>& labels) {
    std::vector<Inputs::Button> buttons;
    buttons.reserve(labels.size());

    for (const std::string& label : labels) {
        buttons.emplace_back(label);
    }

    return buttons;
}

std::vector<Inputs::Joystick> Controller::createJoysticks(std::size_t axisCount) {
    std::vector<Inputs::Joystick> joysticks;
    joysticks.reserve((axisCount + 1) / 2);

    for (std::size_t index = 0; index < (axisCount + 1) / 2; ++index) {
        joysticks.emplace_back("Joystick " + std::to_string(index));
    }

    return joysticks;
}
