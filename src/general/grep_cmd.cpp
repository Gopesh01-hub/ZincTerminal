#include "spawn.hpp"
namespace builtin
{
    int grep_cmd(const std::vector<std::string> &a)
    {
        if (a.size() < 2)
        {
            std::cerr << "grep: pattern required\n";
            return 1;
        }
        return spawn(a);
    }
}
