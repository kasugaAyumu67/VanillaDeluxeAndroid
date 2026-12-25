// The link's datagrams on the local network: a host listens on the first of a few ports that is free, whoever looks for one asks on
// all of them. An address is an IPv4 address and a port.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "carrier.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <mstcpip.h>
using Socket = SOCKET;
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
using Length = int;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
using Length = socklen_t;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

namespace together
{
namespace
{
constexpr uint16_t kFirstPort = 29531;
constexpr int kPorts = 4;                               // so many hosts can be on one computer

sockaddr_in Address(uint32_t ip, uint16_t port)
{
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(ip);
    a.sin_port = htons(port);
    return a;
}

class Lan : public Carrier
{
public:
    Lan(bool loopback, int port) : only(loopback), first(port > 0 ? port : kFirstPort) {}
    ~Lan() override { if (s != INVALID_SOCKET) closesocket(s); }

    bool Open(bool host, int) override
    {
#ifdef _WIN32
        static const bool started = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
        if (!started) return false;
#endif
        s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET) return false;
        const int yes = 1;
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&yes, sizeof yes);
#ifdef _WIN32
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&yes, sizeof yes);
        BOOL off = FALSE;                               // (a closed port elsewhere is no error here)
        DWORD done = 0;
        WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, nullptr, 0, &done, nullptr, nullptr);
        u_long on = 1;
        ioctlsocket(s, FIONBIO, &on);
#else
        fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
        const uint32_t ip = only ? INADDR_LOOPBACK : INADDR_ANY;
        for (int i = 0; i < (host ? kPorts : 1); i++)
        {
            const sockaddr_in a = Address(ip, host ? (uint16_t)(first + i) : 0);
            if (bind(s, (const sockaddr*)&a, sizeof a) == 0) return true;
        }
        return false;
    }

    void Send(uint64_t to, const std::vector<uint8_t>& data) override
    {
        const sockaddr_in a = Address((uint32_t)(to >> 16), (uint16_t)to);
        sendto(s, (const char*)data.data(), (int)data.size(), 0, (const sockaddr*)&a, sizeof a);
    }

    void SendAll(const std::vector<uint8_t>& data) override
    {
        std::vector<uint32_t> places = {INADDR_LOOPBACK};
        if (!only) Networks(places);
        for (const uint32_t ip : places)
            for (int i = 0; i < kPorts; i++) Send((uint64_t)ip << 16 | (uint16_t)(first + i), data);
    }

    void Wait(int ms, const Take& take) override
    {
        fd_set f;
        FD_ZERO(&f);
        FD_SET(s, &f);
        timeval t{0, ms * 1000};
        if (select((int)s + 1, &f, nullptr, nullptr, &t) <= 0) return;
        uint8_t data[2048];
        for (int i = 0; i < 64; i++)
        {
            sockaddr_in from{};
            Length size = sizeof from;
            const int got = (int)recvfrom(s, (char*)data, sizeof data, 0, (sockaddr*)&from, &size);
            if (got <= 0) return;
            take((uint64_t)ntohl(from.sin_addr.s_addr) << 16 | ntohs(from.sin_port), data, (size_t)got);
        }
    }

private:
    Socket s = INVALID_SOCKET;
    bool only;
    const int first;                        // the ports a host may have: this one and the ones after it

    // The broadcast address of each network this computer is in.
    static void Networks(std::vector<uint32_t>& out)
    {
#ifdef _WIN32
        ULONG size = 32768;
        std::vector<uint8_t> room(size);
        const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_FRIENDLY_NAME;
        ULONG r = GetAdaptersAddresses(AF_INET, flags, nullptr, (IP_ADAPTER_ADDRESSES*)room.data(), &size);
        if (r == ERROR_BUFFER_OVERFLOW)
        {
            room.resize(size);
            r = GetAdaptersAddresses(AF_INET, flags, nullptr, (IP_ADAPTER_ADDRESSES*)room.data(), &size);
        }
        if (r != NO_ERROR) return;
        for (const IP_ADAPTER_ADDRESSES* a = (const IP_ADAPTER_ADDRESSES*)room.data(); a; a = a->Next)
        {
            if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
            for (const IP_ADAPTER_UNICAST_ADDRESS* u = a->FirstUnicastAddress; u; u = u->Next)
            {
                if (u->Address.lpSockaddr->sa_family != AF_INET || u->OnLinkPrefixLength == 0 || u->OnLinkPrefixLength > 30) continue;
                const uint32_t ip = ntohl(((const sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr);
                out.push_back(ip | 0xFFFFFFFFu >> u->OnLinkPrefixLength);
            }
        }
#else
        ifaddrs* all = nullptr;
        if (getifaddrs(&all) != 0) return;
        for (const ifaddrs* a = all; a; a = a->ifa_next)
            if (a->ifa_addr && a->ifa_addr->sa_family == AF_INET && (a->ifa_flags & IFF_BROADCAST) && a->ifa_broadaddr)
                out.push_back(ntohl(((const sockaddr_in*)a->ifa_broadaddr)->sin_addr.s_addr));
        freeifaddrs(all);
#endif
    }
};
}

std::unique_ptr<Carrier> MakeLan(bool loopback, int port) { return std::make_unique<Lan>(loopback, port); }
}
