#include <iostream>
#include <vector>
#include <string>
#include <fstream>

namespace
{
    int print_first(std::istream &in, size_t n)
    {
        std::string line;
        size_t cnt = 0;
        while (cnt < n && std::getline(in, line))
        {
            std::cout << line << "\n";
            ++cnt;
        }
        return 0;
    }
}

namespace builtin
{
    int head_cmd(const std::vector<std::string> &args)
    {
        size_t n = 10; // default
        std::vector<std::string> files;

        for (size_t i = 1; i < args.size(); ++i)
        {
            if (args[i] == "-n" && i + 1 < args.size())
            {
                n = std::stoul(args[++i]);
            }
            else
                files.push_back(args[i]);
        }
        if (files.empty())
            return print_first(std::cin, n);

        for (size_t idx = 0; idx < files.size(); ++idx)
        {
            std::ifstream f(files[idx]);
            if (!f)
            {
                std::cerr << "head: " << files[idx] << ": cannot open\n";
                continue;
            }
            if (files.size() > 1)
                std::cout << "==> " << files[idx] << " <==\n";
            print_first(f, n);
        }
        return 0;
    }
}
