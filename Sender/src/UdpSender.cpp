#include "UdpSender.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <utility>

UdpSender::UdpSender(std::string host, std::uint16_t port)
    : host_(std::move(host)),
      port_(port),
      socketFd_(-1),
      targetAddress_(),
      targetAddressLength_(0) {
    addrinfo hints = {};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;

    addrinfo* results = nullptr;
    const std::string portText = std::to_string(port_);
    const int lookupResult = getaddrinfo(host_.c_str(), portText.c_str(), &hints, &results);
    if (lookupResult != 0) {
        throw std::runtime_error("Unable to resolve " + host_ + ": " + gai_strerror(lookupResult));
    }

    for (addrinfo* result = results; result != nullptr; result = result->ai_next) {
        socketFd_ = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
        if (socketFd_ < 0) {
            continue;
        }

        std::memcpy(&targetAddress_, result->ai_addr, result->ai_addrlen);
        targetAddressLength_ = static_cast<socklen_t>(result->ai_addrlen);
        break;
    }

    freeaddrinfo(results);

    if (socketFd_ < 0) {
        throw std::runtime_error("Unable to create UDP socket: " + std::string(std::strerror(errno)));
    }
}

UdpSender::~UdpSender() {
    if (socketFd_ >= 0) {
        close(socketFd_);
    }
}

const std::string& UdpSender::host() const {
    return host_;
}

std::uint16_t UdpSender::port() const {
    return port_;
}

void UdpSender::send(const Protocol::XboxStatePacket& packet) const {
    const ssize_t bytesSent = sendto(
        socketFd_,
        &packet,
        sizeof(packet),
        0,
        reinterpret_cast<const sockaddr*>(&targetAddress_),
        targetAddressLength_);

    if (bytesSent != static_cast<ssize_t>(sizeof(packet))) {
        throw std::runtime_error("Unable to send UDP packet: " + std::string(std::strerror(errno)));
    }
}
