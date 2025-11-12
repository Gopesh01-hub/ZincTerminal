#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>

namespace
{
    bool is_dir(const std::string &p)
    {
        struct stat st{};
        return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    }
    // bool exists(const std::string& p){ struct stat st{}; return stat(p.c_str(),&st)==0; }
    std::string base(const std::string &p)
    {
        auto pos = p.find_last_of('/');
        return (pos == std::string::npos) ? p : p.substr(pos + 1);
    }

    int cp_file(const std::string &s, const std::string &t); // forward (reuse from cp if you prefer)
    int rm_path(const std::string &p);                       // forward (reuse from rm)

    int move_single(const std::string &src, const std::string &dst)
    {
        if (::rename(src.c_str(), dst.c_str()) == 0)
            return 0;
        if (errno == EXDEV)
        {
            // cross-device: copy then remove
            if (cp_file(src, dst) != 0)
                return 1;
            if (rm_path(src) != 0)
                return 1;
            return 0;
        }
        std::cerr << "mv: cannot move '" << src << "' to '" << dst << "': " << std::strerror(errno) << "\n";
        return 1;
    }

// Minimal, internal versions so this file is self-contained.
// If you prefer, call builtin::cp_cmd / rm_cmd with vectors instead.
#include <fcntl.h>
#include <dirent.h>

    int cp_file(const std::string &s, const std::string &t)
    {
        int in = ::open(s.c_str(), O_RDONLY);
        if (in < 0)
        {
            std::cerr << "mv(cp): " << s << ": " << std::strerror(errno) << "\n";
            return 1;
        }
        struct stat st{};
        fstat(in, &st);
        int out = ::open(t.c_str(), O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
        if (out < 0)
        {
            std::cerr << "mv(cp): " << t << ": " << std::strerror(errno) << "\n";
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
                    ::close(in);
                    ::close(out);
                    return 1;
                }
                off += w;
            }
        }
        ::close(in);
        ::close(out);
        return r < 0 ? 1 : 0;
    }
    int rm_path(const std::string &p)
    {
        struct stat st{};
        if (lstat(p.c_str(), &st) != 0)
            return 1;
        if (S_ISDIR(st.st_mode))
        {
            DIR *d = opendir(p.c_str());
            if (!d)
                return 1;
            dirent *ent;
            while ((ent = readdir(d)))
            {
                if (!std::strcmp(ent->d_name, ".") || !std::strcmp(ent->d_name, ".."))
                    continue;
                std::string c = p + "/" + ent->d_name;
                rm_path(c);
            }
            closedir(d);
            return (::rmdir(p.c_str()) == 0) ? 0 : 1;
        }
        else
            return (::unlink(p.c_str()) == 0) ? 0 : 1;
    }
}

namespace builtin
{

    // usage: mv SRC... DEST
    int mv_cmd(const std::vector<std::string> &args)
    {
        std::vector<std::string> ops;
        for (size_t i = 1; i < args.size(); ++i)
            ops.push_back(args[i]);
        if (ops.size() < 2)
        {
            std::cerr << "mv: missing file operand\n";
            return 1;
        }
        std::string dest = ops.back();
        ops.pop_back();

        if (ops.size() > 1)
        {
            if (!is_dir(dest))
            {
                std::cerr << "mv: target '" << dest << "' is not a directory\n";
                return 1;
            }
            int ec = 0;
            for (const auto &s : ops)
            {
                ec |= move_single(s, dest + "/" + base(s));
            }
            return ec ? 1 : 0;
        }
        else
        {
            const std::string &s = ops[0];
            std::string t = is_dir(dest) ? (dest + "/" + base(s)) : dest;
            return move_single(s, t);
        }
    }

} // namespace builtin
