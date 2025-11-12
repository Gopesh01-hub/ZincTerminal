#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace
{

    int cat_fd(int fd)
    {
        char buf[1 << 16];
        ssize_t r;
        while ((r = ::read(fd, buf, sizeof buf)) > 0)
        {
            ssize_t off = 0;
            while (off < r)
            {
                ssize_t w = ::write(STDOUT_FILENO, buf + off, r - off);
                if (w < 0)
                    return 1;
                off += w;
            }
        }
        return (r < 0) ? 1 : 0;
    }

}

namespace builtin
{

    // usage: cat [FILE...]  (use '-' for stdin)
    int cat_cmd(const std::vector<std::string> &args)
    {
        if (args.size() == 1)
            return cat_fd(STDIN_FILENO);
        int ec = 0;
        for (size_t i = 1; i < args.size(); ++i)
        {
            const std::string &p = args[i];
            if (p == "-")
            {
                ec |= cat_fd(STDIN_FILENO);
                continue;
            }
            int fd = ::open(p.c_str(), O_RDONLY);
            if (fd < 0)
            {
                std::cerr << "cat: " << p << ": " << std::strerror(errno) << "\n";
                ec = 1;
                continue;
            }
            ec |= cat_fd(fd);
            ::close(fd);
        }
        return ec ? 1 : 0;
    }

} // namespace builtin
