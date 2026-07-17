#pragma once

#include <cstdint>

namespace Protocol {

constexpr std::uint32_t Magic = 0x58465031; // XFP1
constexpr std::uint16_t Version = 1;
constexpr std::uint16_t PacketSize = 34;

enum ButtonBits : std::uint32_t {
    DPadUp = 1u << 0,
    DPadDown = 1u << 1,
    DPadLeft = 1u << 2,
    DPadRight = 1u << 3,
    Start = 1u << 4,
    Back = 1u << 5,
    LeftStick = 1u << 6,
    RightStick = 1u << 7,
    LeftBumper = 1u << 8,
    RightBumper = 1u << 9,
    Guide = 1u << 10,
    A = 1u << 12,
    B = 1u << 13,
    X = 1u << 14,
    Y = 1u << 15
};

#pragma pack(push, 1)
struct XboxStatePacket {
    std::uint32_t magic;
    std::uint16_t version;
    std::uint16_t size;
    std::uint32_t sequence;
    std::uint32_t buttons;
    std::int16_t leftStickX;
    std::int16_t leftStickY;
    std::int16_t rightStickX;
    std::int16_t rightStickY;
    std::uint8_t leftTrigger;
    std::uint8_t rightTrigger;
    std::int8_t dpadX;
    std::int8_t dpadY;
    std::uint8_t reserved[6];
};
#pragma pack(pop)

static_assert(sizeof(XboxStatePacket) == PacketSize, "XboxStatePacket size changed");

}
