#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace {

// Return true if path exists; optionally tell if it’s a directory
bool pathExists(const std::string& path, bool* isDir = nullptr) {
    struct stat st{};
    if (stat(path.c_str(), &st) == 0) {
        if (isDir) *isDir = S_ISDIR(st.st_mode);
        return true;
    }
    return false;
}

// Create intermediate directories like `mkdir -p`
// Returns 0 on success; -1 on failure (errno set)
int mkdir_p(const std::string& raw, mode_t mode) {
    if (raw.empty()) { errno = ENOENT; return -1; }

    std::string path = raw;
    while (path.size() > 1 && path.back() == '/') path.pop_back();

    std::string accum;
    if (!path.empty() && path[0] == '/') accum = "/";

    size_t i = 0;
    while (i < path.size()) {
        size_t j = path.find('/', i);
        std::string part = (j == std::string::npos) ? path.substr(i) : path.substr(i, j - i);
        i = (j == std::string::npos) ? path.size() : j + 1;

        if (part.empty() || part == ".") continue;

        if (!accum.empty() && accum.back() != '/') accum += '/';
        accum += part;

        bool isDir = false;
        if (pathExists(accum, &isDir)) {
            if (!isDir) { errno = ENOTDIR; return -1; } // exists but not a directory
            continue; // directory already there
        }

        if (::mkdir(accum.c_str(), mode) != 0) {
            if (errno == EEXIST) {
                // race: check what exists
                if (!pathExists(accum, &isDir) || !isDir) { errno = ENOTDIR; return -1; }
                continue;
            }
            return -1;
        }
    }
    return 0;
}

// Join a polite error message like GNU coreutils
void print_err(const std::string& what) {
    std::cerr << "mkdir: cannot create directory '" << what
              << "': " << std::strerror(errno) << "\n";
}

} // namespace

namespace builtin {

// Usage supported: mkdir [-p] DIR...
// -p : create parent directories as needed
int mkdir_cmd(const std::vector<std::string>& args) {
    bool parents = false;
    std::vector<std::string> paths;

    // Parse flags and operands (args[0] == "mkdir")
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (!a.empty() && a[0] == '-') {
            // Support only -p; treat lone "-" as operand (like real mkdir)
            if (a == "-") { 
                paths.push_back(a); continue; 
            }
            for (size_t j = 1; j < a.size(); ++j) {
                if (a[j] == 'p') parents = true;
                else {
                    std::cerr << "mkdir: invalid option -- '" << a[j] << "'\n";
                    std::cerr << "usage: mkdir [-p] dir...\n";
                    return 1;
                }
            }
        } else {
            paths.push_back(a);
        }
    }

    if (paths.empty()) {
        std::cerr << "mkdir: missing operand\n";
        std::cerr << "usage: mkdir [-p] dir...\n";
        return 1;
    }

    int exit_code = 0;
    mode_t mode = 0777; // final permissions will be masked by umask

    for (const auto& p : paths) {
        if (parents) {
            if (mkdir_p(p, mode) != 0) {
                print_err(p);
                exit_code = 1;
            }
        } else {
            if (::mkdir(p.c_str(), mode) != 0) {
                print_err(p);
                exit_code = 1;
            }
        }
    }

    return exit_code;
}

} // namespace builtin
