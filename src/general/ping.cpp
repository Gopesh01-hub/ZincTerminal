/*  ping.cpp — raw-socket ICMP echo for Linux
    build: g++ -std=c++17 -Wall -O2 -c ping.cpp
*/
#include "Shell.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/ip_icmp.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#include <chrono>
#include <iostream>
#include <vector>

using vs = std::vector<std::string>;

/* ---------- helpers -------------------------------------------------- */
static uint16_t checksum(void const* data, size_t len)
{
    const uint16_t* buf = static_cast<const uint16_t*>(data);
    uint32_t sum = 0;
    while (len > 1) { sum += *buf++; len -= 2; }
    if (len) sum += *reinterpret_cast<const uint8_t*>(buf);
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    return static_cast<uint16_t>(~sum);
}

static bool resolve(const std::string& host, sockaddr_in& dst)
{
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0) return false;
    dst = *reinterpret_cast<sockaddr_in*>(res->ai_addr);
    freeaddrinfo(res);
    return true;
}

/* ---------- main entry ----------------------------------------------- */
int builtin::ping_cmd(const vs& argv)
{
    /* parse args:  ping [-c N] host */
    int count = 4;                  // default packets
    std::string host;
    for (size_t i = 1; i < argv.size(); ++i) {
        if (argv[i] == "-c" && i + 1 < argv.size()) {
            count = std::stoi(argv[++i]);
        } else {
            host = argv[i];
        }
    }
    if (host.empty()) {
        std::cerr << "ping: usage: ping [-c N] host\n";
        return 1;
    }

    sockaddr_in dst{};
    if (!resolve(host, dst)) {
        std::cerr << "ping: cannot resolve " << host << "\n";
        return 1;
    }

    int fd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (fd < 0) { perror("socket"); return 1; }

    std::cout << "PING " << host << " (" << inet_ntoa(dst.sin_addr)
              << ") 56(84) bytes of data.\n";

    uint16_t pid = static_cast<uint16_t>(getpid() & 0xffff);
    int sent = 0, recv_ok = 0;
    auto t0 = std::chrono::steady_clock::now();

    for (int seq = 1; seq <= count; ++seq) {
        /* build packet */
        char pkt[64] = {};
        icmphdr* icmp = reinterpret_cast<icmphdr*>(pkt);
        icmp->type  = ICMP_ECHO;
        icmp->code  = 0;
        icmp->un.echo.id  = htons(pid);
        icmp->un.echo.sequence = htons(seq);
        memset(pkt + sizeof(icmphdr), 0xa5, 56);         // payload pattern
        icmp->checksum = checksum(pkt, sizeof(pkt));

        auto send_time = std::chrono::steady_clock::now();
        if (sendto(fd, pkt, sizeof(pkt), 0,
                   reinterpret_cast<sockaddr*>(&dst), sizeof(dst)) < 0)
        {
            perror("sendto");
            close(fd);
            return 1;
        }
        ++sent;

        /* wait up to 1 s for reply */
        fd_set rd; FD_ZERO(&rd); FD_SET(fd, &rd);
        timeval tv{1, 0};
        if (select(fd + 1, &rd, nullptr, nullptr, &tv) > 0) {
            char buf[1024];
            sockaddr_in src{};
            socklen_t slen = sizeof(src);
            ssize_t n = recvfrom(fd, buf, sizeof(buf), 0,
                                 reinterpret_cast<sockaddr*>(&src), &slen);
            if (n >= 0) {
                /* skip IP header */
                icmphdr* r = reinterpret_cast<icmphdr*>(buf + 20);
                if (r->type == ICMP_ECHOREPLY &&
                    r->un.echo.id == htons(pid) &&
                    r->un.echo.sequence == htons(seq))
                {
                    auto rt = std::chrono::duration<double, std::milli>(
                                  std::chrono::steady_clock::now() - send_time)
                                  .count();
                    std::cout << "64 bytes from " << inet_ntoa(src.sin_addr)
                              << ": icmp_seq=" << seq
                              << " ttl=" << static_cast<int>(buf[8])
                              << " time=" << rt << " ms\n";
                    ++recv_ok;
                }
            }
        }
        sleep(1);
    }

    auto dur = std::chrono::duration<double, std::milli>(
                   std::chrono::steady_clock::now() - t0)
                   .count();

    std::cout << "\n--- " << host << " ping statistics ---\n"
              << sent << " packets transmitted, " << recv_ok << " received, "
              << (100.0 * (sent - recv_ok) / sent) << "% packet loss, time "
              << static_cast<int>(dur) << "ms\n";

    close(fd);
    return 0;
}
