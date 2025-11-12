// clear.cpp
#include <iostream>
#include <vector>
#include <string>

namespace builtin {

    int clear_cmd(const std::vector<std::string>&) {
        std::cout << "\033[2J\033[H";
        return 0;
    }

}
