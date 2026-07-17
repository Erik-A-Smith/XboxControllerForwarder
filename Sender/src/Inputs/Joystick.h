#pragma once

#include <cstdint>
#include <string>

namespace Inputs {

class Joystick {
public:
    explicit Joystick(std::string name);

    const std::string& name() const;

    float x() const;
    float y() const;
    std::int16_t xAsInt16() const;
    std::int16_t yAsInt16() const;

    void setX(float x);
    void setY(float y);
    void setAxes(float x, float y);
    void center();

private:
    static float clampAxis(float value);
    static std::int16_t toInt16(float value);

    std::string name_;
    float x_;
    float y_;
};

}
