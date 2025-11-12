#include <iostream>
#include <vector>
#include <string>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>

namespace builtin
{
    int chmod_cmd(const std::vector<std::string> &a)
    {
        if (a.size() < 3)
        {
            std::cerr << "chmod: usage chmod MODE FILE...\n";
            return 1;
        }
        mode_t mode = std::stoul(a[1], nullptr, 8);
        int ec = 0;
        for (size_t i = 2; i < a.size(); ++i)
        {
            if (::chmod(a[i].c_str(), mode) != 0)
            {
                std::cerr << "chmod: " << a[i] << ": " << std::strerror(errno) << "\n";
                ec = 1;
            }
        }
        return ec;
    }
}
