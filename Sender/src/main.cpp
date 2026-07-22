#include "ControllerAsciiRenderer.h"
#include "LinuxJoystickDevice.h"
#include "UdpSender.h"
#include "XboxControllerMapper.h"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {

struct Options {
    std::string devicePath = "/dev/input/js0";
    std::string host = "127.0.0.1";
    std::uint16_t port = 26760;
    int hz = 125;
    XboxControllerMapper::AxisMap axisMap = XboxControllerMapper::defaultAxisMap();
    std::string axisLayout = "default";
    bool silent = false;
};

std::uint16_t parsePort(const std::string& value) {
    const int port = std::stoi(value);
    if (port <= 0 || port > 65535) {
        throw std::invalid_argument("Port must be between 1 and 65535");
    }

    return static_cast<std::uint16_t>(port);
}

int parseHz(const std::string& value) {
    const int hz = std::stoi(value);
    if (hz <= 0 || hz > 1000) {
        throw std::invalid_argument("Hz must be between 1 and 1000");
    }

    return hz;
}

std::vector<std::size_t> parseAxisMapValues(const std::string& value) {
    std::vector<std::size_t> indexes;
    std::size_t start = 0;

    while (start <= value.size()) {
        const std::size_t separator = value.find(',', start);
        const std::string part = value.substr(start, separator == std::string::npos ? std::string::npos : separator - start);
        if (part.empty()) {
            throw std::invalid_argument("Axis map cannot contain empty values");
        }

        const int parsed = std::stoi(part);
        if (parsed < 0) {
            throw std::invalid_argument("Axis map indexes must be non-negative");
        }

        indexes.push_back(static_cast<std::size_t>(parsed));

        if (separator == std::string::npos) {
            break;
        }

        start = separator + 1;
    }

    if (indexes.size() != 8) {
        throw std::invalid_argument("Axis map must contain 8 comma-separated indexes: lx,ly,rx,ry,lt,rt,dpx,dpy");
    }

    return indexes;
}

XboxControllerMapper::AxisMap parseAxisMap(const std::string& value) {
    const std::vector<std::size_t> indexes = parseAxisMapValues(value);
    return XboxControllerMapper::AxisMap{
        indexes[0],
        indexes[1],
        indexes[2],
        indexes[3],
        indexes[4],
        indexes[5],
        indexes[6],
        indexes[7]
    };
}

Options readOptions(int argc, char** argv) {
    Options options;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--device" && index + 1 < argc) {
            options.devicePath = argv[++index];
        } else if (argument == "--host" && index + 1 < argc) {
            options.host = argv[++index];
        } else if (argument == "--port" && index + 1 < argc) {
            options.port = parsePort(argv[++index]);
        } else if (argument == "--hz" && index + 1 < argc) {
            options.hz = parseHz(argv[++index]);
        } else if (argument == "--axis-layout" && index + 1 < argc) {
            options.axisLayout = argv[++index];
            if (options.axisLayout == "default") {
                options.axisMap = XboxControllerMapper::defaultAxisMap();
            } else if (options.axisLayout == "legacy") {
                options.axisMap = XboxControllerMapper::legacyAxisMap();
            } else {
                throw std::invalid_argument("Axis layout must be 'default' or 'legacy'");
            }
        } else if (argument == "--axis-map" && index + 1 < argc) {
            options.axisLayout = "custom";
            options.axisMap = parseAxisMap(argv[++index]);
        } else if (argument == "--silent") {
            options.silent = true;
        } else if (argument == "--help" || argument == "-h") {
            std::cout << "Usage: xbox-forwarder [--device /dev/input/js0] [--host <WINDOWS_VM_IP>] [--port 26760] [--hz 125]\n"
                      << "                      [--axis-layout default|legacy]\n"
                      << "                      [--axis-map lx,ly,rx,ry,lt,rt,dpx,dpy]\n"
                      << "                      [--silent]\n";
            std::exit(0);
        } else {
            throw std::invalid_argument("Unknown or incomplete argument: " + argument);
        }
    }

    return options;
}

}

int main(int argc, char** argv) {
    try {
        const Options options = readOptions(argc, argv);
        ControllerAsciiRenderer renderer;
        XboxControllerMapper mapper(options.axisMap);
        UdpSender sender(options.host, options.port);
        std::uint32_t sequence = 0;
        const auto sendInterval = std::chrono::microseconds(1000000 / options.hz);
        auto nextSendAt = std::chrono::steady_clock::now();

        std::string lastEvent = "Waiting for controller updates. Press Ctrl+C to stop.";
        auto renderStatus = [&](const LinuxJoystickDevice& device, const Controller& controller) {
            if (options.silent) {
                return;
            }

            std::cout << "\033[2J\033[H";
            std::cout << "Device path: " << device.path()
                      << " | buttons: " << static_cast<int>(device.buttonCount())
                      << " | axes: " << static_cast<int>(device.axisCount())
                      << " | UDP: " << sender.host() << ":" << sender.port()
                      << " @ " << options.hz << " Hz"
                      << " | axis layout: " << options.axisLayout << "\n";
            std::cout << renderer.render(controller, lastEvent) << std::flush;
        };

        auto renderWaitingForDevice = [&](const std::string& message) {
            if (options.silent) {
                return;
            }

            std::cout << "\033[2J\033[H";
            std::cout << "Device path: " << options.devicePath
                      << " | UDP: " << sender.host() << ":" << sender.port()
                      << " @ " << options.hz << " Hz"
                      << " | axis layout: " << options.axisLayout << "\n"
                      << message << "\n";
        };

        std::unique_ptr<LinuxJoystickDevice> device;
        std::unique_ptr<Controller> controller;
        bool reconnected = false;

        auto connectDevice = [&]() {
            while (true) {
                try {
                    device = std::make_unique<LinuxJoystickDevice>(options.devicePath);
                    controller = std::make_unique<Controller>(device->createController());
                    lastEvent = reconnected
                        ? "Controller reconnected. Waiting for controller updates."
                        : "Waiting for controller updates. Press Ctrl+C to stop.";
                    renderStatus(*device, *controller);
                    nextSendAt = std::chrono::steady_clock::now();
                    reconnected = true;
                    return;
                } catch (const std::exception& exception) {
                    renderWaitingForDevice("Waiting for controller at " + options.devicePath + ": " + exception.what());
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
            }
        };

        connectDevice();
        while (true) {
            std::optional<LinuxJoystickDevice::EventResult> event;
            try {
                event = device->readEvent(*controller);
            } catch (const LinuxJoystickDevice::Disconnected& exception) {
                controller->reset();
                const Protocol::XboxStatePacket packet = mapper.createPacket(*controller, sequence++);
                sender.send(packet);
                lastEvent = std::string(exception.what()) + ". Waiting for controller to wake up.";
                renderStatus(*device, *controller);
                device.reset();
                controller.reset();
                connectDevice();
                continue;
            }

            if (event.has_value() && !options.silent) {
                lastEvent = event->description;
                renderStatus(*device, *controller);
            }

            const auto now = std::chrono::steady_clock::now();
            if (now >= nextSendAt) {
                const Protocol::XboxStatePacket packet = mapper.createPacket(*controller, sequence++);
                sender.send(packet);
                nextSendAt = now + sendInterval;
            }

            if (!event.has_value()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << "\n";
        return 1;
    }

    return 0;
}
