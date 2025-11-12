#include <iostream>
#include <vector>
#include <csignal>
#include <cstdlib>

namespace builtin
{
    int kill_cmd(const std::vector<std::string> &a)
    {
        if (a.size() < 2)
        {
            std::cerr << "kill: usage kill [-SIG] pid...\n";
            return 1;
        }
        int sig = SIGTERM;
        size_t i = 1;
        if (a[1].rfind("-", 0) == 0)
        {
            sig = std::stoi(a[1].substr(1));
            ++i;
        }

        int ec = 0;
        for (; i < a.size(); ++i)
        {
            pid_t pid = std::stoi(a[i]);
            if (::kill(pid, sig) != 0)
            {
                perror(("kill " + a[i]).c_str());
                ec = 1;
            }
        }
        return ec;
    }
}
