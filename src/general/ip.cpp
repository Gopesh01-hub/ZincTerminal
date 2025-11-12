// ip.cpp
#include "Shell.h"
#include <ifaddrs.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <iostream>
#include <iomanip>

using vs = std::vector<std::string>;

int builtin::ip_cmd(const vs &)
{
    ifaddrs *ifs;
    if (getifaddrs(&ifs) == -1)
    {
        perror("getifaddrs");
        return 1;
    }

    for (auto *p = ifs; p; p = p->ifa_next)
    {
        if (!p->ifa_addr || p->ifa_addr->sa_family != AF_INET)
            continue;
        char buf[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &((sockaddr_in *)p->ifa_addr)->sin_addr, buf, sizeof(buf));
        std::cout << std::left << std::setw(10) << p->ifa_name << buf << '\n';
    }
    freeifaddrs(ifs);
    return 0;
}
