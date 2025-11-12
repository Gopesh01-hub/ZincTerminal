#pragma once
#include <vector>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
#include <iostream>

inline int spawn(const std::vector<std::string> &argv){
    std::vector<char *> c;
    c.reserve(argv.size() + 1);
    for (auto &s : argv)
        c.push_back(const_cast<char *>(s.c_str()));
    c.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return 1;
    }
    if (pid == 0){                           // child
        execvp(c[0], c.data()); // try to run the real tool
        perror(c[0]);
        _exit(127); // only if execvp failed
    }
    int st = 0;
    if (waitpid(pid, &st, 0) < 0){
        perror("waitpid");
        return 1;
    }
    return WIFEXITED(st) ? WEXITSTATUS(st) : 1;
}
