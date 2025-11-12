#include "spawn.hpp"
#include <iostream>
#include <vector>
#include <string>

namespace builtin
{
    int sed_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "sed: missing arguments\n";
            return 1;
        }
        return spawn(args); // execvp("sed", …)
    }
} // namespace builtin
