#include "Protocol.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::uint16_t parsePort(int argc, char** argv) {
    std::uint16_t port = 26760;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--port" && index + 1 < argc) {
            const int parsed = std::stoi(argv[++index]);
            if (parsed <= 0 || parsed > 65535) {
                throw std::invalid_argument("Port must be between 1 and 65535");
            }

            port = static_cast<std::uint16_t>(parsed);
        } else if (argument == "--help" || argument == "-h") {
            std::cout << "Usage: packet-inspector [--port 26760]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("Unknown or incomplete argument: " + argument);
        }
    }

    return port;
}

std::string buttonList(std::uint32_t buttons) {
    std::string result;

    const auto appendIfSet = [&](Protocol::ButtonBits bit, const std::string& name) {
        if ((buttons & bit) == 0) {
            return;
        }

        if (!result.empty()) {
            result += ", ";
        }

        result += name;
    };

    appendIfSet(Protocol::A, "A");
    appendIfSet(Protocol::B, "B");
    appendIfSet(Protocol::X, "X");
    appendIfSet(Protocol::Y, "Y");
    appendIfSet(Protocol::LeftBumper, "LB");
    appendIfSet(Protocol::RightBumper, "RB");
    appendIfSet(Protocol::Back, "Back");
    appendIfSet(Protocol::Start, "Start");
    appendIfSet(Protocol::Guide, "Guide");
    appendIfSet(Protocol::LeftStick, "LS");
    appendIfSet(Protocol::RightStick, "RS");
    appendIfSet(Protocol::DPadUp, "DPadUp");
    appendIfSet(Protocol::DPadDown, "DPadDown");
    appendIfSet(Protocol::DPadLeft, "DPadLeft");
    appendIfSet(Protocol::DPadRight, "DPadRight");

    return result.empty() ? "(none)" : result;
}

void printPacket(const Protocol::XboxStatePacket& packet) {
    std::cout << "seq=" << packet.sequence
              << " buttons=" << buttonList(packet.buttons)
              << " LX=" << packet.leftStickX
              << " LY=" << packet.leftStickY
              << " RX=" << packet.rightStickX
              << " RY=" << packet.rightStickY
              << " LT=" << static_cast<int>(packet.leftTrigger)
              << " RT=" << static_cast<int>(packet.rightTrigger)
              << " DPad=(" << static_cast<int>(packet.dpadX)
              << "," << static_cast<int>(packet.dpadY)
              << ")\n";
}

}

int main(int argc, char** argv) {
    try {
        const std::uint16_t port = parsePort(argc, argv);
        const int socketFd = socket(AF_INET, SOCK_DGRAM, 0);
        if (socketFd < 0) {
            throw std::runtime_error("Unable to create UDP socket: " + std::string(std::strerror(errno)));
        }

        sockaddr_in address = {};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        address.sin_port = htons(port);

        if (bind(socketFd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
            close(socketFd);
            throw std::runtime_error("Unable to bind UDP port " + std::to_string(port) + ": " + std::strerror(errno));
        }

        std::cout << "Listening for Xbox Forwarder packets on UDP port " << port << ". Press Ctrl+C to stop.\n";

        while (true) {
            std::array<std::uint8_t, 512> buffer = {};
            const ssize_t bytesRead = recv(socketFd, buffer.data(), buffer.size(), 0);
            if (bytesRead < 0) {
                close(socketFd);
                throw std::runtime_error("Unable to receive UDP packet: " + std::string(std::strerror(errno)));
            }

            if (bytesRead != static_cast<ssize_t>(sizeof(Protocol::XboxStatePacket))) {
                std::cout << "Ignoring packet with unexpected size: " << bytesRead << "\n";
                continue;
            }

            Protocol::XboxStatePacket packet = {};
            std::memcpy(&packet, buffer.data(), sizeof(packet));

            if (packet.magic != Protocol::Magic || packet.version != Protocol::Version || packet.size != Protocol::PacketSize) {
                std::cout << "Ignoring invalid packet header\n";
                continue;
            }

            printPacket(packet);
        }
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << "\n";
        return 1;
    }
}
