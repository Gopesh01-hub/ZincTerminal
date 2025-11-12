// traceroute.cpp – builtin::traceroute_cmd()
// Needs CAP_NET_RAW or sudo.
#include "Shell.h"
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/ip_icmp.h>
#include <sys/socket.h>
#include <unistd.h>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

using vs = std::vector<std::string>;

static uint16_t cksum(const void *data, size_t len)
{
    const uint16_t *p = static_cast<const uint16_t *>(data);
    uint32_t sum = 0;
    while (len > 1)
    {
        sum += *p++;
        len -= 2;
    }
    if (len)
        sum += *reinterpret_cast<const uint8_t *>(p);
    sum = (sum >> 16) + (sum & 0xffff);
    return static_cast<uint16_t>(~(sum + (sum >> 16)));
}

int builtin::traceroute_cmd(const vs &a)
{
    if (a.size() < 2)
    {
        std::cerr << "traceroute host\n";
        return 1;
    }
    std::string host = a[1];

    addrinfo hints{}, *ai = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &ai))
    {
        std::cerr << "traceroute: cannot resolve\n";
        return 1;
    }
    sockaddr_in dst = *reinterpret_cast<sockaddr_in *>(ai->ai_addr);
    freeaddrinfo(ai);

    int sendfd = socket(AF_INET, SOCK_DGRAM, 0);          // UDP probe
    int recvfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP); // ICMP reply
    if (sendfd < 0 || recvfd < 0)
    {
        perror("socket");
        return 1;
    }

    constexpr int max_hops = 30;
    uint16_t port = 33434;
    std::cout << "traceroute to " << host << " (" << inet_ntoa(dst.sin_addr)
              << "), " << max_hops << " hops max\n";

    for (int ttl = 1; ttl <= max_hops; ++ttl)
    {
        setsockopt(sendfd, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl));

        /* send empty UDP probe */
        dst.sin_port = htons(port + ttl);
        auto t0 = std::chrono::steady_clock::now();
        sendto(sendfd, "", 0, 0, (sockaddr *)&dst, sizeof(dst));

        /* wait for ICMP */
        fd_set rd;
        FD_ZERO(&rd);
        FD_SET(recvfd, &rd);
        timeval tv{3, 0};
        if (select(recvfd + 1, &rd, nullptr, nullptr, &tv) > 0)
        {
            char buf[512];
            sockaddr_in src{};
            socklen_t sl = sizeof(src);
            ssize_t n = recvfrom(recvfd, buf, sizeof(buf), 0,
                                 (sockaddr *)&src, &sl);
            if (n > 0)
            {
                icmphdr *icmp = (icmphdr *)(buf + 20);
                double ms = std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - t0)
                                .count();
                std::cout << std::setw(2) << ttl << "  "
                          << inet_ntoa(src.sin_addr) << "  "
                          << std::fixed << std::setprecision(1) << ms << " ms\n";
                if (icmp->type == ICMP_DEST_UNREACH)
                    break; // reached host
            }
        }
        else
            std::cout << std::setw(2) << ttl << "  *\n";
    }
    close(sendfd);
    close(recvfd);
    return 0;
}
