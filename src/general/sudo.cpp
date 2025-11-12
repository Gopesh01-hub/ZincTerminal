// sudo.cpp – builtin::sudo_cmd()
#include "Shell.h"
#include <unistd.h>
#include <iostream>
#include <vector>

using vs = std::vector<std::string>;

int builtin::sudo_cmd(const vs &a)
{
    if (geteuid() == 0)
    {
        std::cerr << "sudo: already root\n";
        return 1;
    }
    if (a.size() < 2)
    {
        std::cerr << "sudo: command required\n";
        return 1;
    }

    std::vector<const char *> av;
    for (size_t i = 1; i < a.size(); ++i)
        av.push_back(a[i].c_str());
    av.push_back(nullptr);

    /* re-exec via system sudo */
    execvp("sudo", const_cast<char *const *>(av.data()));
    perror("sudo");
    return 1;
}
