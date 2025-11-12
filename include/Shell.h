#pragma once // Prevents the file from being included multiple times

#include <string>
#include <vector>

namespace builtin {
    void ls(const std::vector<std::string>& args);
    int  mkdir_cmd(const std::vector<std::string>& args);
    int  rmdir_cmd(const std::vector<std::string>& args);
    int  rm_cmd(const std::vector<std::string>& args);
    int  cp_cmd(const std::vector<std::string>& args);
    int  mv_cmd(const std::vector<std::string>& args);
    int  touch_cmd(const std::vector<std::string>& args);
    int echo_cmd(const std::vector<std::string>& args);
    int  file_cmd(const std::vector<std::string>& args);
    int  cat_cmd(const std::vector<std::string>& args);
    int  zip_cmd(const std::vector<std::string>& args);
    int  unzip_cmd(const std::vector<std::string>& args);
    int  tar_cmd(const std::vector<std::string>& args);
    int head_cmd (const std::vector<std::string>& args);
    int tail_cmd (const std::vector<std::string>& args);
    int sort_cmd (const std::vector<std::string>& args);
    int chmod_cmd(const std::vector<std::string>& args);
    int ps_cmd   (const std::vector<std::string>& args);
    int kill_cmd (const std::vector<std::string>& args);

    int grep_cmd (const std::vector<std::string>& args); // wrapper
    int sed_cmd  (const std::vector<std::string>& args); // wrapper
    int awk_cmd  (const std::vector<std::string>& args); // wrapper


    int  ping_cmd      (const std::vector<std::string>& args);
    int  wget_cmd      (const std::vector<std::string>& args);
    int  curl_cmd      (const std::vector<std::string>& args);
    int  scp_cmd       (const std::vector<std::string>& args);
    int  ip_cmd        (const std::vector<std::string>& args);
    int  netstat_cmd   (const std::vector<std::string>& args);
    int  traceroute_cmd(const std::vector<std::string>& args);
    int  dig_cmd       (const std::vector<std::string>& args);
    int  history_cmd   (); // prints shell history
    int  man_cmd       (const std::vector<std::string>& args);
    int  ssh_cmd       (const std::vector<std::string>& args);
    int  clear_cmd     (const std::vector<std::string>& args); // clears screen
    int  sudo_cmd      (const std::vector<std::string>& args);
    int  chat_cmd      (const std::vector<std::string>& args);
}

class Shell {
public:
    // The main method to start the shell's Read-Eval-Print Loop (REPL).
    void run();

private:
    // --- Core REPL Methods ---
    void displayPrompt();
    std::string readCommand();
    std::vector<std::string> parseCommand(const std::string& line);
    void executeCommand(const std::vector<std::string>& args);

    // --- Command Handlers ---
    void executeExternalCommand(const std::vector<std::string>& args);

    // --- Built-in Command Implementations ---
    void handle_cd(const std::vector<std::string>& args);
    void handle_pwd();
    void handle_ls(const std::vector<std::string>& args);
    void handle_mkdir(const std::vector<std::string>& args);
    void handle_rmdir(const std::vector<std::string>& args);
    void handle_rm(const std::vector<std::string>& args);
    void handle_cp(const std::vector<std::string>& args);
    void handle_mv(const std::vector<std::string>& args);
    void handle_touch(const std::vector<std::string>& args);
    void handle_echo(const std::vector<std::string>& args);
    void handle_file(const std::vector<std::string>& args);
    void handle_cat(const std::vector<std::string>& args);
    void handle_zip(const std::vector<std::string>& args);
    void handle_unzip(const std::vector<std::string>& args);
    void handle_tar(const std::vector<std::string>& args);
    void handle_head (const std::vector<std::string>& args);
    void handle_tail (const std::vector<std::string>& args);
    void handle_sort (const std::vector<std::string>& args);
    void handle_chmod(const std::vector<std::string>& args);
    void handle_ps   (const std::vector<std::string>& args);
    void handle_kill (const std::vector<std::string>& args);
    void handle_grep (const std::vector<std::string>& args);
    void handle_sed  (const std::vector<std::string>& args);
    void handle_awk  (const std::vector<std::string>& args);
    void handle_ping      (const std::vector<std::string>& args);
    void handle_wget      (const std::vector<std::string>& args);
    void handle_curl      (const std::vector<std::string>& args);
    void handle_scp       (const std::vector<std::string>& args);
    void handle_ip        (const std::vector<std::string>& args);
    void handle_netstat   (const std::vector<std::string>& args);
    void handle_traceroute(const std::vector<std::string>& args);
    void handle_dig       (const std::vector<std::string>& args);
    void handle_history   (); 
    void handle_man       (const std::vector<std::string>& args);
    void handle_ssh       (const std::vector<std::string>& args);
    void handle_clear     (const std::vector<std::string>& args);
    void handle_sudo      (const std::vector<std::string>& args);
    void handle_chat      (const std::vector<std::string>& args);
    std::vector<std::string> cmd_history;
    // --- State ---
    bool is_running = true; // Flag to control the main loop.
};