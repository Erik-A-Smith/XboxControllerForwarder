#include "Joystick.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace Inputs {

Joystick::Joystick(std::string name)
    : name_(std::move(name)),
      x_(0.0f),
      y_(0.0f) {
}

const std::string& Joystick::name() const {
    return name_;
}

float Joystick::x() const {
    return x_;
}

float Joystick::y() const {
    return y_;
}

std::int16_t Joystick::xAsInt16() const {
    return toInt16(x_);
}

std::int16_t Joystick::yAsInt16() const {
    return toInt16(y_);
}

void Joystick::setX(float x) {
    x_ = clampAxis(x);
}

void Joystick::setY(float y) {
    y_ = clampAxis(y);
}

void Joystick::setAxes(float x, float y) {
    setX(x);
    setY(y);
}

void Joystick::center() {
    setAxes(0.0f, 0.0f);
}

float Joystick::clampAxis(float value) {
    return std::clamp(value, -1.0f, 1.0f);
}

std::int16_t Joystick::toInt16(float value) {
    const float clamped = clampAxis(value);
    const float scale = clamped < 0.0f
        ? static_cast<float>(std::numeric_limits<std::int16_t>::max()) + 1.0f
        : static_cast<float>(std::numeric_limits<std::int16_t>::max());

    return static_cast<std::int16_t>(std::lround(clamped * scale));
}

}
