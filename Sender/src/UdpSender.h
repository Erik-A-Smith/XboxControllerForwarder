#pragma once

#include "Protocol.h"

#include <cstdint>
#include <string>
#include <sys/socket.h>

class UdpSender {
public:
    UdpSender(std::string host, std::uint16_t port);
    ~UdpSender();

    UdpSender(const UdpSender&) = delete;
    UdpSender& operator=(const UdpSender&) = delete;

    const std::string& host() const;
    std::uint16_t port() const;

    void send(const Protocol::XboxStatePacket& packet) const;

private:
    std::string host_;
    std::uint16_t port_;
    int socketFd_;
    sockaddr_storage targetAddress_;
    socklen_t targetAddressLength_;
};
