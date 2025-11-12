// dig.cpp – builtin::dig_cmd()
#include "Shell.h"
#include <netdb.h>
#include <arpa/inet.h>
#include <iostream>

using vs = std::vector<std::string>;

static void show(const addrinfo *ai)
{
    char buf[INET6_ADDRSTRLEN];
    if (ai->ai_family == AF_INET)
        std::cout << "A      "
                  << inet_ntop(AF_INET,
                               &((sockaddr_in *)ai->ai_addr)->sin_addr,
                               buf, sizeof(buf))
                  << '\n';
    else
        std::cout << "AAAA   "
                  << inet_ntop(AF_INET6,
                               &((sockaddr_in6 *)ai->ai_addr)->sin6_addr,
                               buf, sizeof(buf))
                  << '\n';
}

int builtin::dig_cmd(const vs &a)
{
    if (a.size() < 2)
    {
        std::cerr << "dig: need hostname\n";
        return 1;
    }
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(a[1].c_str(), nullptr, &hints, &res))
    {
        std::cerr << "dig: host not found\n";
        return 1;
    }
    for (auto *p = res; p; p = p->ai_next)
        show(p);
    freeaddrinfo(res);
    return 0;
}
