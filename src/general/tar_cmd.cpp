#include <iostream>
#include <vector>
#include <string>

#include "spawn.hpp"

namespace builtin
{
    int tar_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "tar: missing args\n";
            return 1;
        }
        return spawn(args); // calls system 'tar'
    }
} // namespace builtin
