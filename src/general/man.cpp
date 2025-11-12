// man.cpp – builtin::man_cmd()
#include "Shell.h"
#include <iostream>
#include <unordered_map>

using vs = std::vector<std::string>;

static const std::unordered_map<std::string, std::string> help = {
    {"ping", "Send ICMP echo requests\nUsage: ping [-c N] host"},
    {"curl", "Download a URL\nUsage: curl URL [-o file]"},
    {"wget", "Download a URL to a file\nUsage: wget URL [-O file]"},
    {"scp", "Copy local file to remote (password auth)\nUsage: scp FILE user@host:/path"},
    {"dig", "DNS lookup\nUsage: dig host"},
    {"traceroute", "Trace network path\nUsage: traceroute host"},
    {"netstat", "List TCP/UDP sockets"},
    {"ip", "List interfaces & IPv4 addresses"}};

int builtin::man_cmd(const vs &a)
{
    if (a.size() < 2)
    {
        std::cout << "Builtin manual pages. Known topics:\n";
        for (auto &kv : help)
            std::cout << "  " << kv.first << '\n';
        return 0;
    }
    auto it = help.find(a[1]);
    if (it != help.end())
        std::cout << it->second << '\n';
    else
        std::cout << "No entry for " << a[1] << '\n';
    return 0;
}
