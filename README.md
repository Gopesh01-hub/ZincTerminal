# Zinc Terminal

Zinc Terminal is a teaching shell implemented in modern C++17.  It ships with
dozens of built-in commands that cover everything from basic file manipulation
to network diagnostics and AI chat completion.  The goal is to keep the codebase
approachable while demonstrating how classic UNIX utilities can be embedded
directly in an interactive REPL.

The entry point lives in `src/main.cpp`, the REPL and dispatch logic are inside
`src/Shell.cpp`, and individual built-ins sit under `src/general/`.

## Features at a Glance

- Minimal REPL with history, `cd`, `pwd`, and `exit` (see `include/Shell.h`).
- Rich file utilities: `ls`, `touch`, `cp`, `mv`, `rm`, `mkdir -p`, `rmdir -p`,
  `chmod`, `file`, `cat`, `head`, `tail`, `sort`, and archive helpers for `zip`,
  `unzip`, and `tar`.
- Text filters that either run internally (`echo`, `sort`) or proxy to the host
  binaries through the shared `spawn.hpp` helper (`grep`, `sed`, `awk`).
- Process and system helpers such as `ps`, `kill`, and `history`.
- Networking toolbox: `ping`, `traceroute`, `dig`, `ip`, `netstat`, `curl`,
  `wget`, `scp`, `ssh`, and a `chat` command that calls OpenRouter.
- Quality-of-life conveniences like `clear`, `sudo`, and a tiny `man` page for
  the built-ins.

## Requirements

| Requirement            | Notes |
|------------------------|-------|
| Linux or a POSIX layer | Uses `fork`, raw sockets, `/proc`, etc. Tested on Linux/WSL. |
| `g++` 9+ with C++17    | Controlled via `CXX` in the `Makefile`. |
| GNU `make`             | Drives the build (`make`, `make debug`, `make run`). |
| `libcurl`              | Needed for `curl`, `wget`, and `chat`.  Auto-detected through `pkg-config`. |
| `libssh2`              | Powers `ssh` and `scp`. Detected via `pkg-config`, otherwise `-lssh2` is used. |
| `pkg-config` (optional)| Helps locate the above libraries' include/link flags. |

Some commands need elevated privileges:

- `ping` and `traceroute` use raw sockets and usually need `sudo` or the
  `CAP_NET_RAW` capability.
- `/proc`-based commands (`ps`, `netstat`) require a Linux-style `/proc` tree.

## Building

```bash
# Release build
make

# Debug build with symbols and extra logging
make debug

# Run the shell after building
make run

# Clean build and bin artifacts
make clean
```

Compiled objects are placed under `build/`, and the final shell binary is
`bin/shell`.

## Running the Shell

```bash
./bin/shell
```

You will see the `>` prompt.  Type commands exactly as you would in a normal
terminal.  The shell first checks its built-in registry (see
`Shell::executeCommand`), then falls back to external commands via `execvp`.

### Command History

Every non-empty line is stored in memory and can be revisited with the `history`
command.  History is not persisted across runs (see `Shell::handle_history`).

## Built-in Command Catalog

| Command | Description | File |
|---------|-------------|------|
| `cd`, `pwd`, `exit`, `history` | Core REPL utilities handled directly in `Shell.cpp`. | `src/Shell.cpp` |
| `ls [-al] [PATH...]` | Lists files with long-format and hidden-file support. | `src/general/ls.cpp` |
| `mkdir [-p] DIR...`, `rmdir [-p] DIR...` | Create or remove directory trees with helpful diagnostics. | `src/general/mkdir.cpp`, `src/general/rmdir.cpp` |
| `rm [-rf] PATH...`, `cp [-r] SRC... DEST`, `mv SRC... DEST` | Standard file lifecycle commands, including recursive copies/moves. | `src/general/rm.cpp`, `src/general/cp.cpp`, `src/general/mv.cpp` |
| `touch FILE...`, `chmod MODE FILE...`, `file PATH...` | Metadata utilities. | `src/general/touch.cpp`, `src/general/chmod.cpp`, `src/general/file_cmd.cpp` |
| `cat`, `head [-n N]`, `tail [-n N]`, `sort`, `echo [-ne] [>file]` | Text-oriented filters. | `src/general/*.cpp` |
| `zip`, `unzip`, `tar` | Wrappers that delegate to the system binaries via `spawn.hpp`. | `src/general/zip_cmd.cpp`, `src/general/unzip_cmd.cpp`, `src/general/tar_cmd.cpp` |
| `grep`, `sed`, `awk` | Run the host tools with whatever flags you supply. | `src/general/*_cmd.cpp` |
| `ps`, `kill` | Process listing and signal sending using `/proc` and `::kill`. | `src/general/ps.cpp`, `src/general/kill.cpp` |
| `ping`, `traceroute`, `dig`, `ip`, `netstat` | Network diagnostics implemented directly with sockets and `/proc`. | `src/general/*.cpp` |
| `curl`, `wget` | HTTP(S) downloaders backed by libcurl. | `src/general/curl_cmd.cpp`, `src/general/wget_cmd.cpp` |
| `ssh`, `scp` | Password-based remote login/copy implemented on top of libssh2. | `src/general/ssh.cpp`, `src/general/scp.cpp` |
| `sudo`, `clear`, `man` | Convenience wrappers for common workflows. | `src/general/*.cpp` |
| `chat PROMPT...` | Sends the prompt to OpenRouter and prints the response. | `src/general/chat.cpp` |

> Tip: Commands that proxy to external binaries (e.g., `grep`) assume those
> tools are installed on your system.

## Configuration and Environment

- **Chat/AI access**: Set `OPENROUTER_API_KEY` (or edit `src/general/chat.cpp`)
  to contain a valid OpenRouter key.  Keep API keys out of source control.
- **Networking**: `scp`/`ssh` default to port 22 and prompt for passwords.  Key
  support can be added by extending `src/general/ssh.cpp`.
- **Proxy settings**: libcurl honours standard `http_proxy`/`https_proxy`
  environment variables if you need to route traffic through a proxy.

## Contributing / Next Steps

- Add more built-ins under `src/general/` and register them inside
  `Shell::executeCommand`.
- Improve parsing (quoted strings, pipelines, redirection) by extending
  `Shell::parseCommand`.
- Persist history to disk or integrate with the host's readline facilities.

Issues and feature ideas can be tracked directly in this repository.  Have fun
experimenting with the shell!
