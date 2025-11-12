#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

namespace
{

    std::string classify_regular(const std::string &p)
    {
        int fd = ::open(p.c_str(), O_RDONLY);
        if (fd < 0)
            return "cannot open";
        unsigned char buf[8] = {0};
        ssize_t n = ::read(fd, buf, sizeof buf);
        ::close(fd);
        if (n >= 4 && buf[0] == 0x7f && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F')
            return "ELF executable";
        if (n >= 4 && buf[0] == 'P' && buf[1] == 'K' && buf[2] == 0x03 && buf[3] == 0x04)
            return "Zip archive";
        if (n >= 2 && buf[0] == 0x1f && buf[1] == 0x8b)
            return "GZip compressed data";
        if (n >= 2 && buf[0] == '#' && buf[1] == '!')
            return "Script text executable";
        return "regular file";
    }

}

namespace builtin
{

    // usage: file PATH...
    int file_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "file: missing file operand\n";
            return 1;
        }
        int ec = 0;
        for (size_t i = 1; i < args.size(); ++i)
        {
            const std::string &p = args[i];
            struct stat st{};
            if (lstat(p.c_str(), &st) != 0)
            {
                std::cerr << p << ": " << std::strerror(errno) << "\n";
                ec = 1;
                continue;
            }
            if (S_ISDIR(st.st_mode))
                std::cout << p << ": directory\n";
            else if (S_ISLNK(st.st_mode))
                std::cout << p << ": symbolic link\n";
            else if (S_ISREG(st.st_mode))
                std::cout << p << ": " << classify_regular(p) << "\n";
            else
                std::cout << p << ": special file\n";
        }
        return ec ? 1 : 0;
    }

} // namespace builtin
