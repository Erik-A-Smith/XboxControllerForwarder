#include "Button.h"

#include <utility>

namespace Inputs {

Button::Button(std::string name)
    : name_(std::move(name)),
      pressed_(false) {
}

const std::string& Button::name() const {
    return name_;
}

bool Button::isPressed() const {
    return pressed_;
}

void Button::setPressed(bool pressed) {
    pressed_ = pressed;
}

void Button::press() {
    setPressed(true);
}

void Button::release() {
    setPressed(false);
}

}
