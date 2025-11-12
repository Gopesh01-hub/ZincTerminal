#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

namespace builtin
{

    // usage: touch FILE...
    int touch_cmd(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            std::cerr << "touch: missing file operand\n";
            return 1;
        }
        int ec = 0;
        for (size_t i = 1; i < args.size(); ++i)
        {
            const std::string &p = args[i];
            int fd = ::open(p.c_str(), O_WRONLY | O_CREAT, 0666);
            if (fd < 0)
            {
                std::cerr << "touch: cannot touch '" << p << "': " << std::strerror(errno) << "\n";
                ec = 1;
                continue;
            }
            // update times
            struct utimbuf tb;
            tb.actime = tb.modtime = time(nullptr);
            ::utime(p.c_str(), &tb);
            ::close(fd);
        }
        return ec ? 1 : 0;
    }

} // namespace builtin
