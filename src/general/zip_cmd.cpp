#include <iostream>
#include <vector>
#include <string>

#include "spawn.hpp"

namespace builtin
{

    // usage: zip [OPTIONS] ARCHIVE FILES...
    int zip_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "zip: missing args\n";
            return 1;
        }
        return spawn(args); // calls system 'zip'
    }

} // namespace builtin
