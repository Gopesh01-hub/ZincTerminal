#include "Shell.h"

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <limits.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>

namespace
{

    char typeChar(mode_t m)
    {
        if (S_ISDIR(m))
            return 'd';
        if (S_ISLNK(m))
            return 'l';
        if (S_ISCHR(m))
            return 'c';
        if (S_ISBLK(m))
            return 'b';
        if (S_ISSOCK(m))
            return 's';
        if (S_ISFIFO(m))
            return 'p';
        return '-';
    }

    std::string permString(mode_t m)
    {
        std::string s;
        s += typeChar(m);
        s += (m & S_IRUSR) ? 'r' : '-';
        s += (m & S_IWUSR) ? 'w' : '-';
        s += (m & S_IXUSR) ? ((m & S_ISUID) ? 's' : 'x') : ((m & S_ISUID) ? 'S' : '-');
        s += (m & S_IRGRP) ? 'r' : '-';
        s += (m & S_IWGRP) ? 'w' : '-';
        s += (m & S_IXGRP) ? ((m & S_ISGID) ? 's' : 'x') : ((m & S_ISGID) ? 'S' : '-');
        s += (m & S_IROTH) ? 'r' : '-';
        s += (m & S_IWOTH) ? 'w' : '-';
        s += (m & S_IXOTH) ? ((m & S_ISVTX) ? 't' : 'x') : ((m & S_ISVTX) ? 'T' : '-');
        return s;
    }

    std::string userName(uid_t uid)
    {
        if (passwd *pw = getpwuid(uid))
            return pw->pw_name;
        return std::to_string(uid);
    }

    std::string groupName(gid_t gid)
    {
        if (group *gr = getgrgid(gid))
            return gr->gr_name;
        return std::to_string(gid);
    }

    std::string timeString(time_t t)
    {
        char buf[64];
        std::tm lt{};
        localtime_r(&t, &lt);
        std::strftime(buf, sizeof(buf), "%b %e %H:%M", &lt);
        return buf;
    }

    bool isHidden(const char *name) { return name && name[0] == '.'; }

    void printEntryLong(const std::string &full, const std::string &name, const struct stat &st)
    {
        std::cout << permString(st.st_mode) << " "
                  << std::setw(2) << st.st_nlink << " "
                  << userName(st.st_uid) << " "
                  << groupName(st.st_gid) << " "
                  << std::setw(6) << st.st_size << " "
                  << timeString(st.st_mtime) << " "
                  << name;

        if (S_ISLNK(st.st_mode))
        {
            char target[PATH_MAX];
            ssize_t n = readlink(full.c_str(), target, sizeof(target) - 1);
            if (n >= 0)
            {
                target[n] = '\0';
                std::cout << " -> " << target;
            }
        }
        std::cout << "\n";
    }

} // namespace

namespace builtin
{

    void ls(const std::vector<std::string> &args)
    {
        bool show_all = false; // -a
        bool long_fmt = false; // -l
        std::vector<std::string> paths;

        // Parse flags and paths from args (args[0] == "ls")
        for (size_t i = 1; i < args.size(); ++i)
        {
            const std::string &a = args[i];
            if (!a.empty() && a[0] == '-')
            {
                for (size_t j = 1; j < a.size(); ++j)
                {
                    if (a[j] == 'a')
                        show_all = true;
                    else if (a[j] == 'l')
                        long_fmt = true;
                    else
                    {
                        std::cerr << "ls: invalid option -- '" << a[j] << "'\n";
                        return;
                    }
                }
            }
            else
            {
                paths.push_back(a);
            }
        }
        if (paths.empty())
            paths.push_back(".");

        bool multiple = paths.size() > 1;

        for (size_t pi = 0; pi < paths.size(); ++pi)
        {
            const std::string &p = paths[pi];
            struct stat st{};
            if (lstat(p.c_str(), &st) != 0)
            {
                perror(("ls: " + p).c_str());
                continue;
            }

            if (S_ISDIR(st.st_mode))
            {
                if (multiple)
                    std::cout << p << ":\n";

                DIR *dir = opendir(p.c_str());
                if (!dir)
                {
                    perror(("ls: " + p).c_str());
                    continue;
                }

                std::vector<std::string> names;
                for (dirent *ent = readdir(dir); ent; ent = readdir(dir))
                {
                    if (!show_all && isHidden(ent->d_name))
                        continue;
                    names.emplace_back(ent->d_name);
                }
                closedir(dir);
                std::sort(names.begin(), names.end());

                if (long_fmt)
                {
                    for (const auto &name : names)
                    {
                        std::string full = p;
                        if (!full.empty() && full.back() != '/')
                            full += "/";
                        full += name;

                        struct stat st2{};
                        if (lstat(full.c_str(), &st2) != 0)
                        {
                            perror(("ls: " + full).c_str());
                            continue;
                        }
                        printEntryLong(full, name, st2);
                    }
                }
                else
                {
                    for (size_t i = 0; i < names.size(); ++i)
                    {
                        std::cout << names[i] << (i + 1 < names.size() ? "  " : "");
                    }
                    std::cout << "\n";
                }

                if (multiple && pi + 1 < paths.size())
                    std::cout << "\n";
            }
            else
            {
                // Single file
                if (long_fmt)
                    printEntryLong(p, p, st);
                else
                    std::cout << p << "\n";
            }
        }
    }

} // namespace builtin
