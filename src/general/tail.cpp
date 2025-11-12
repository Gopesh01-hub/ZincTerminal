#include <iostream>
#include <vector>
#include <string>
#include <fstream>
namespace
{
    void tail_stream(std::istream &in, size_t n)
    {
        std::vector<std::string> buf(n);
        size_t idx = 0, filled = 0;
        std::string line;
        while (std::getline(in, line))
        {
            buf[idx] = line;
            idx = (idx + 1) % n;
            filled++;
        }
        size_t start = (filled < n) ? 0 : idx;
        size_t count = std::min(n, filled);
        for (size_t i = 0; i < count; ++i)
        {
            std::cout << buf[(start + i) % n] << "\n";
        }
    }
}
namespace builtin
{
    int tail_cmd(const std::vector<std::string> &a)
    {
        size_t n = 10;
        std::vector<std::string> files;
        for (size_t i = 1; i < a.size(); ++i)
        {
            if (a[i] == "-n" && i + 1 < a.size())
            {
                n = std::stoul(a[++i]);
            }
            else
                files.push_back(a[i]);
        }
        if (files.empty())
        {
            tail_stream(std::cin, n);
            return 0;
        }
        for (size_t i = 0; i < files.size(); ++i)
        {
            std::ifstream f(files[i]);
            if (!f)
            {
                std::cerr << "tail: " << files[i] << ": cannot open\n";
                continue;
            }
            if (files.size() > 1)
                std::cout << "==> " << files[i] << " <==\n";
            tail_stream(f, n);
        }
        return 0;
    }
}
