// netstat.cpp
#include "Shell.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using vs = std::vector<std::string>;

static void parse(const std::string& path, const std::string& proto)
{
    std::ifstream f(path);
    std::string line; std::getline(f, line);           // skip header
    while (std::getline(f, line)) {
        std::istringstream iss(line);
        int idx, state; std::string laddr, raddr;
        iss >> idx >> laddr >> raddr >> std::hex >> state;
        auto hex2ip = [](const std::string& h){
            unsigned a,b,c,d, p; sscanf(h.c_str(), "%2x%2x%2x%2x:%x",&d,&c,&b,&a,&p);
            std::ostringstream o; o<<a<<'.'<<b<<'.'<<c<<'.'<<d<<':'<<p; return o.str();
        };
        std::cout << std::left << std::setw(6) << proto
                  << std::setw(22) << hex2ip(laddr)
                  << std::setw(22) << hex2ip(raddr)
                  << std::hex << state << '\n';
    }
}

int builtin::netstat_cmd(const vs&)
{
    std::cout << "Proto  Local Address           Remote Address          State\n";
    parse("/proc/net/tcp",  "tcp");
    parse("/proc/net/udp",  "udp");
    return 0;
}
