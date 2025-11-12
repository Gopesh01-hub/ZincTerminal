#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <limits.h>

namespace
{

    bool isDotOrDotDot(const std::string &s){
        return (s == "." || s == "..");
    }

    // Trim trailing slashes except when the path is exactly "/"
    std::string trimTrailingSlashes(std::string p){
        while (p.size() > 1 && p.back() == '/')
            p.pop_back();
        return p;
    }

    std::string parentOf(const std::string &p){
        if (p.empty())
            return ".";
        if (p == "/")
            return "/";
        auto pos = p.find_last_of('/');
        if (pos == std::string::npos)
            return ".";
        if (pos == 0)
            return "/"; // parent of "/foo" is "/"
        return p.substr(0, pos);
    }

    void print_err(const std::string &what){
        std::cerr << "rmdir: failed to remove '" << what
                  << "': " << std::strerror(errno) << "\n";
    }

    int remove_one(const std::string &path){
        if (::rmdir(path.c_str()) != 0)
        {
            print_err(path);
            return 1;
        }
        return 0;
    }

    // rmdir -p semantics: remove target, then try removing parents while empty.
    // Stop silently when a parent isn't empty or cannot be removed for common reasons.
    int remove_with_parents(std::string path){
        path = trimTrailingSlashes(path);
        if (path.empty() || path == "/" || isDotOrDotDot(path))
        {
            errno = EINVAL;
            print_err(path.empty() ? std::string(".") : path);
            return 1;
        }
        if (remove_one(path) != 0)
            return 1;

        // Walk up attempting to remove empty parents
        std::string cur = parentOf(path);
        while (!cur.empty() && cur != "/" && cur != ".")
        {
            if (::rmdir(cur.c_str()) != 0)
            {
                // Stop quietly on "not empty"/"exists"/"busy"/"no such" — typical cases
                if (errno == ENOTEMPTY || errno == EEXIST || errno == EBUSY || errno == ENOENT)
                {
                    break;
                }
                // Other errors: report and stop
                print_err(cur);
                break;
            }
            cur = parentOf(cur);
        }
        return 0;
    }

} // namespace

namespace builtin{

    // usage: rmdir [-p] DIR...
    // -p : remove each component of the path if they become empty
    int rmdir_cmd(const std::vector<std::string> &args){
        bool parents = false;
        std::vector<std::string> paths;

        // Parse flags and operands
        for (size_t i = 1; i < args.size(); ++i){
            const std::string &a = args[i];
            if (!a.empty() && a[0] == '-'){
                if (a == "-"){
                    paths.push_back(a);
                    continue;
                }
                for (size_t j = 1; j < a.size(); ++j){
                    if (a[j] == 'p')
                        parents = true;
                    else
                    {
                        std::cerr << "rmdir: invalid option -- '" << a[j] << "'\n"
                                  << "usage: rmdir [-p] dir...\n";
                        return 1;
                    }
                }
            }
            else{
                paths.push_back(a);
            }
        }

        if (paths.empty()){
            std::cerr << "rmdir: missing operand\n"
                      << "usage: rmdir [-p] dir...\n";
            return 1;
        }

        int exit_code = 0;
        for (auto p : paths){
            p = trimTrailingSlashes(p);
            if (p.empty() || p == "/" || isDotOrDotDot(p)){
                errno = EINVAL;
                print_err(p.empty() ? std::string(".") : p);
                exit_code = 1;
                continue;
            }
            if (parents){
                if (remove_with_parents(p) != 0)
                    exit_code = 1;
            }
            else{
                if (remove_one(p) != 0)
                    exit_code = 1;
            }
        }
        return exit_code;
    }

} // namespace builtin
