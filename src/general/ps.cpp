#include <iostream>
#include <dirent.h>
#include <fstream>
#include <string>
#include <vector>      // ← ADD
#include <iomanip>     // ← ADD

namespace builtin {
int ps_cmd(const std::vector<std::string>&) {
    std::cout << " PID  PPID CMD\n";
    DIR* d = opendir("/proc");
    if (!d) { perror("ps"); return 1; }

    dirent* e;
    while ((e = readdir(d))) {
        int pid = std::atoi(e->d_name);
        if (pid <= 0) continue;

        std::ifstream st("/proc/" + std::to_string(pid) + "/stat");
        int ppid; std::string comm; char state;
        if (st >> pid >> comm >> state >> ppid) {
            std::cout << std::setw(5) << pid  << " "
                      << std::setw(5) << ppid << " "
                      << comm << "\n";
        }
    }
    closedir(d);
    return 0;
}}
