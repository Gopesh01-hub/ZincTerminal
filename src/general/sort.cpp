#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

namespace builtin
{
    int sort_cmd(const std::vector<std::string> &a)
    {
        std::vector<std::string> lines;
        std::string s;
        while (std::getline(std::cin, s))
            lines.push_back(s);
        std::sort(lines.begin(), lines.end());
        for (auto &l : lines)
            std::cout << l << "\n";
        return 0;
    }
}
