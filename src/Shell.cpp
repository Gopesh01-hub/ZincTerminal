#include "Shell.h"
#include <iostream>
#include <sstream>
#include <unistd.h>     // For fork(), chdir(), getcwd()
#include <sys/wait.h>   // For waitpid()
#include <cstdlib>      // For getenv(), exit()

// Main REPL loop
void Shell::run() {
    while (is_running) {
        displayPrompt();
        std::string line = readCommand();
        if (std::cin.eof()) { // Handle Ctrl+D (EOF)
            std::cout << "exit" << std::endl;
            break;
        }
        if (!line.empty()) cmd_history.push_back(line);
        std::vector<std::string> args = parseCommand(line);
        executeCommand(args);
    }
}

// FR1.1: Displays the prompt
void Shell::displayPrompt() {
    std::cout << "> ";
    std::cout.flush(); // Ensure the prompt is displayed immediately
}

// FR1.2 & FR2.1: Reads a line of input from the user
std::string Shell::readCommand() {
    std::string line;
    std::getline(std::cin, line);
    return line;
}

// FR2.2: Parses the input line into a vector of arguments
std::vector<std::string> Shell::parseCommand(const std::string& line) {
    std::vector<std::string> args;
    std::stringstream ss(line);
    std::string token;
    while (ss >> token) {
        args.push_back(token);
    }
    return args;
}

// FR2.3: The main dispatcher for commands
void Shell::executeCommand(const std::vector<std::string>& args) {
    if (args.empty()) {
        return; // User just pressed Enter
    }

    const std::string& command = args[0];

    // FR4: Check for built-in commands first
    if (command == "exit") {
        is_running = false; // FR4.2
    } else if (command == "cd") {
        handle_cd(args); // FR4.1
    } else if (command == "pwd") {
        handle_pwd(); // FR4.3
    }else if (command == "ls") {                   // <<< add
        handle_ls(args);     
    }else if (command == "mkdir") {     // NEW
        handle_mkdir(args); 
    }else if (command == "rmdir") {          // NEW
        handle_rmdir(args);                   // NEW
    } else if (command == "rm")   { handle_rm(args);
    } else if (command == "cp")    { handle_cp(args);
    } else if (command == "mv")    { handle_mv(args);
    } else if (command == "touch") { handle_touch(args);
    }else if (command == "echo")   { handle_echo(args);
    } else if (command == "file")  { handle_file(args);
    } else if (command == "cat")   { handle_cat(args);
    } else if (command == "zip")   { handle_zip(args);
    } else if (command == "unzip") { handle_unzip(args);
    } else if (command == "tar")   { handle_tar(args);
    } else if (command == "head")  { handle_head(args);
    } else if (command == "tail")  { handle_tail(args);
    } else if (command == "sort")  { handle_sort(args);
    } else if (command == "chmod") { handle_chmod(args);
    } else if (command == "ps")    { handle_ps(args);
    } else if (command == "kill")  { handle_kill(args);
    } else if (command == "grep")  { handle_grep(args);
    } else if (command == "sed")   { handle_sed(args);
    } else if (command == "awk")   { handle_awk(args);
    }else if (command == "ping")       { handle_ping(args);
    } else if (command == "wget")       { handle_wget(args);
    } else if (command == "curl")       { handle_curl(args);
    } else if (command == "scp")        { handle_scp(args);
    } else if (command == "ip")         { handle_ip(args);
    } else if (command == "netstat")    { handle_netstat(args);
    } else if (command == "traceroute") { handle_traceroute(args);
    } else if (command == "dig")        { handle_dig(args);
    } else if (command == "history")    { handle_history();
    } else if (command == "man")        { handle_man(args);
    } else if (command == "ssh")        { handle_ssh(args);
    } else if (command == "clear")      { handle_clear(args);
    } else if (command == "sudo")       { handle_sudo(args);
    } else if (command == "chat") { handle_chat(args);
    } else {
            // FR3: If not a built-in, execute as an external command
            std::cout<<"error";
            //executeExternalCommand(args);
    }
}

void Shell::handle_rm(const std::vector<std::string>& args)    { (void)builtin::rm_cmd(args); }
void Shell::handle_cp(const std::vector<std::string>& args)    { (void)builtin::cp_cmd(args); }
void Shell::handle_mv(const std::vector<std::string>& args)    { (void)builtin::mv_cmd(args); }
void Shell::handle_touch(const std::vector<std::string>& args) { (void)builtin::touch_cmd(args); }
void Shell::handle_echo(const std::vector<std::string>& args)  { (void)builtin::echo_cmd(args);}
void Shell::handle_file(const std::vector<std::string>& args)  { (void)builtin::file_cmd(args); }
void Shell::handle_cat(const std::vector<std::string>& args)   { (void)builtin::cat_cmd(args); }
void Shell::handle_zip(const std::vector<std::string>& args)   { (void)builtin::zip_cmd(args); }
void Shell::handle_unzip(const std::vector<std::string>& args) { (void)builtin::unzip_cmd(args); }
void Shell::handle_tar(const std::vector<std::string>& args)   { (void)builtin::tar_cmd(args); }
void Shell::handle_rmdir(const std::vector<std::string>& args) { (void)builtin::rmdir_cmd(args); }
void Shell::handle_mkdir(const std::vector<std::string>& args) { (void)builtin::mkdir_cmd(args); }
void Shell::handle_ls(const std::vector<std::string>& args)    { (void)builtin::ls(args); }
void Shell::handle_head (const std::vector<std::string>& args) { (void)builtin::head_cmd(args); }
void Shell::handle_tail (const std::vector<std::string>& args) { (void)builtin::tail_cmd(args); }
void Shell::handle_chmod(const std::vector<std::string>& args) { (void)builtin::chmod_cmd(args); }
void Shell::handle_sort (const std::vector<std::string>& args) { (void)builtin::sort_cmd(args); }
void Shell::handle_ps   (const std::vector<std::string>& args) { (void)builtin::ps_cmd(args);   }
void Shell::handle_kill (const std::vector<std::string>& args) { (void)builtin::kill_cmd(args); }
void Shell::handle_grep (const std::vector<std::string>& args) { (void)builtin::grep_cmd(args); }
void Shell::handle_sed  (const std::vector<std::string>& args) { (void)builtin::sed_cmd(args);  }
void Shell::handle_awk  (const std::vector<std::string>& args) { (void)builtin::awk_cmd(args);  }
void Shell::handle_ping (const std::vector<std::string>& args){ (void)builtin::ping_cmd(args); }
void Shell::handle_wget (const std::vector<std::string>& args){ (void)builtin::wget_cmd(args); }
void Shell::handle_curl (const std::vector<std::string>& args){ (void)builtin::curl_cmd(args); }
void Shell::handle_scp  (const std::vector<std::string>& args){ (void)builtin::scp_cmd(args); }
void Shell::handle_ip   (const std::vector<std::string>& args){ (void)builtin::ip_cmd(args); }
void Shell::handle_netstat   (const std::vector<std::string>& args){ (void)builtin::netstat_cmd(args); }
void Shell::handle_traceroute(const std::vector<std::string>& args){ (void)builtin::traceroute_cmd(args); }
void Shell::handle_dig  (const std::vector<std::string>& args){ (void)builtin::dig_cmd(args); }
void Shell::handle_man  (const std::vector<std::string>& args){ (void)builtin::man_cmd(args); }
void Shell::handle_ssh  (const std::vector<std::string>& args){ (void)builtin::ssh_cmd(args); }
void Shell::handle_clear(const std::vector<std::string>& args){ (void)builtin::clear_cmd(args); }
void Shell::handle_sudo (const std::vector<std::string>& args){ (void)builtin::sudo_cmd(args); }
void Shell::handle_chat (const std::vector<std::string>& args){(void)builtin::chat_cmd(args);}

/* history needs access to the vector we stored */
void Shell::handle_history() {
    for (size_t i = 0; i < cmd_history.size(); ++i)
        std::cout << i+1 << ' ' << cmd_history[i] << '\n';
   // builtin::history_cmd(); // does nothing but keeps symmetry
}



// FR3: Handles external command execution
void Shell::executeExternalCommand(const std::vector<std::string>& args) {
    pid_t pid = fork(); // FR3.1: Create a child process

    if (pid == -1) {
        perror("fork"); // Error
    } else if (pid == 0) {
        // --- This code runs in the child process ---
        
        // Convert vector of strings to char* array for execvp
        std::vector<char*> c_args;
        for (const auto& arg : args) {
            c_args.push_back(const_cast<char*>(arg.c_str()));
        }
        c_args.push_back(nullptr);

        // FR3.2: Load and run the new program
        execvp(c_args[0], c_args.data());
        
        // If execvp returns, it means an error occurred
        // FR5.1: Command not found error
        perror(args[0].c_str());
        exit(EXIT_FAILURE);
    } else {
        // --- This code runs in the parent process ---
        // FR3.3: Wait for the child process to complete
        int status;
        waitpid(pid, &status, 0);
    }
}

// FR4.1: Implementation of the 'cd' command
void Shell::handle_cd(const std::vector<std::string>& args) {
    if (args.size() > 2) {
        std::cerr << "cd: too many arguments" << std::endl;
        return;
    }

    const char* path;
    if (args.size() == 1) {
        // FR4.1.3: cd with no arguments goes to HOME
        path = getenv("HOME");
        if (path == nullptr) {
            std::cerr << "cd: HOME environment variable not set" << std::endl;
            return;
        }
    } else {
        path = args[1].c_str();
    }

    // FR4.1.2: Use chdir() to change directory
    if (chdir(path) != 0) {
        // FR5.2: Report error if directory does not exist
        perror("cd");
    }
}

// FR4.3: Implementation of the 'pwd' command
void Shell::handle_pwd() {
    char buffer[1024];
    if (getcwd(buffer, sizeof(buffer)) != nullptr) {
        std::cout << buffer << std::endl;
    } else {
        perror("pwd");
    }
}