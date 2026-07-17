#pragma once

#include <string>

namespace Inputs {

class Button {
public:
    explicit Button(std::string name);

    const std::string& name() const;
    bool isPressed() const;

    void setPressed(bool pressed);
    void press();
    void release();

private:
    std::string name_;
    bool pressed_;
};

}
