#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>

namespace
{

    int copy_file(const std::string &src, const std::string &dst)
    {
        int in = ::open(src.c_str(), O_RDONLY);
        if (in < 0)
        {
            std::cerr << "cp: cannot open '" << src << "': " << std::strerror(errno) << "\n";
            return 1;
        }
        struct stat st{};
        fstat(in, &st);

        int out = ::open(dst.c_str(), O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
        if (out < 0)
        {
            std::cerr << "cp: cannot write '" << dst << "': " << std::strerror(errno) << "\n";
            ::close(in);
            return 1;
        }

        char buf[1 << 16];
        ssize_t r;
        while ((r = ::read(in, buf, sizeof buf)) > 0)
        {
            ssize_t off = 0;
            while (off < r)
            {
                ssize_t w = ::write(out, buf + off, r - off);
                if (w < 0)
                {
                    std::cerr << "cp: write error '" << dst << "': " << std::strerror(errno) << "\n";
                    ::close(in);
                    ::close(out);
                    return 1;
                }
                off += w;
            }
        }
        if (r < 0)
        {
            std::cerr << "cp: read error '" << src << "': " << std::strerror(errno) << "\n";
        }

        ::close(in);
        ::close(out);
        return r < 0 ? 1 : 0;
    }

    bool is_dir(const std::string &p)
    {
        struct stat st{};
        return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    }
    bool exists(const std::string &p)
    {
        struct stat st{};
        return stat(p.c_str(), &st) == 0;
    }

    int ensure_dir(const std::string &p, mode_t mode = 0777)
    {
        if (exists(p))
            return is_dir(p) ? 0 : 1;
        return (::mkdir(p.c_str(), mode) == 0) ? 0 : 1;
    }

    int copy_tree(const std::string &srcDir, const std::string &dstDir)
    {
        if (ensure_dir(dstDir, 0777) != 0)
        {
            std::cerr << "cp: cannot create directory '" << dstDir << "': " << std::strerror(errno) << "\n";
            return 1;
        }
        DIR *d = opendir(srcDir.c_str());
        if (!d)
        {
            std::cerr << "cp: cannot access '" << srcDir << "': " << std::strerror(errno) << "\n";
            return 1;
        }
        dirent *ent;
        while ((ent = readdir(d)))
        {
            if (!std::strcmp(ent->d_name, ".") || !std::strcmp(ent->d_name, ".."))
                continue;
            std::string s = srcDir + "/" + ent->d_name;
            std::string t = dstDir + "/" + ent->d_name;
            struct stat st{};
            if (lstat(s.c_str(), &st) != 0)
            {
                std::cerr << "cp: " << s << ": " << std::strerror(errno) << "\n";
                continue;
            }
            if (S_ISDIR(st.st_mode))
                copy_tree(s, t);
            else if (S_ISREG(st.st_mode))
                copy_file(s, t);
            else
            {
                // simple handling: treat symlinks/devs as copy of file content if readable
                copy_file(s, t);
            }
        }
        closedir(d);
        return 0;
    }

} // namespace

namespace builtin
{

    // usage: cp [-r] SRC... DEST
    int cp_cmd(const std::vector<std::string> &args)
    {
        bool rec = false;
        std::vector<std::string> ops;
        for (size_t i = 1; i < args.size(); ++i)
        {
            const auto &a = args[i];
            if (!a.empty() && a[0] == '-')
            {
                for (size_t j = 1; j < a.size(); ++j)
                {
                    if (a[j] == 'r' || a[j] == 'R')
                        rec = true;
                    else
                    {
                        std::cerr << "cp: invalid option -- '" << a[j] << "'\n";
                        return 1;
                    }
                }
            }
            else
                ops.push_back(a);
        }
        if (ops.size() < 2)
        {
            std::cerr << "cp: missing file operand\n";
            return 1;
        }
        std::string dest = ops.back();
        ops.pop_back();

        if (ops.size() > 1)
        {
            if (!is_dir(dest))
            {
                std::cerr << "cp: target '" << dest << "' is not a directory\n";
                return 1;
            }
            int ec = 0;
            for (const auto &s : ops)
            {
                std::string t = dest + "/" + s.substr(s.find_last_of('/') + 1);
                struct stat st{};
                if (lstat(s.c_str(), &st) != 0)
                {
                    std::cerr << "cp: " << s << ": " << std::strerror(errno) << "\n";
                    ec = 1;
                    continue;
                }
                if (S_ISDIR(st.st_mode))
                {
                    if (!rec)
                    {
                        std::cerr << "cp: -r not specified; omitting directory '" << s << "'\n";
                        ec = 1;
                    }
                    else
                        ec |= copy_tree(s, t);
                }
                else
                    ec |= copy_file(s, t);
            }
            return ec ? 1 : 0;
        }
        else
        {
            const std::string &s = ops[0];
            struct stat st{};
            if (lstat(s.c_str(), &st) != 0)
            {
                std::cerr << "cp: " << s << ": " << std::strerror(errno) << "\n";
                return 1;
            }
            if (is_dir(dest))
            {
                std::string t = dest + "/" + s.substr(s.find_last_of('/') + 1);
                if (S_ISDIR(st.st_mode))
                {
                    if (!rec)
                    {
                        std::cerr << "cp: -r not specified; omitting directory '" << s << "'\n";
                        return 1;
                    }
                    return copy_tree(s, t);
                }
                else
                    return copy_file(s, t);
            }
            else
            {
                if (S_ISDIR(st.st_mode))
                {
                    if (!rec)
                    {
                        std::cerr << "cp: -r not specified; omitting directory '" << s << "'\n";
                        return 1;
                    }
                    return copy_tree(s, dest);
                }
                else
                    return copy_file(s, dest);
            }
        }
    }

} // namespace builtin
