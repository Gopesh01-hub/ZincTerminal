#include <iostream>
#include <vector>
#include <string>

#include "spawn.hpp"

namespace builtin
{
    int unzip_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "unzip: missing args\n";
            return 1;
        }
        return spawn(args); // calls system 'unzip'
    }
} // namespace builtin
