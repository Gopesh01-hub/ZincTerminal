// ssh.cpp — builtin::ssh_cmd()  (password, interactive)
#include "Shell.h"
#include <libssh2.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <unistd.h>
#include <iostream>

using vs = std::vector<std::string>;

static int tcp_connect(const std::string& host, int port)
{
    addrinfo hints{}, *ai = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &ai)) return -1;
    sockaddr_in sin = *reinterpret_cast<sockaddr_in*>(ai->ai_addr);
    sin.sin_port = htons(port);
    freeaddrinfo(ai);

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;
    if (connect(s, (sockaddr*)&sin, sizeof(sin)) < 0) { close(s); return -1; }
    return s;
}

int builtin::ssh_cmd(const vs& a)
{
    if (a.size() < 2) { std::cerr << "ssh user@host\n"; return 1; }
    const std::string spec = a[1];
    auto at = spec.find('@');
    if (at == std::string::npos) { std::cerr << "ssh: need user@host\n"; return 1; }
    const std::string user = spec.substr(0, at);
    const std::string host = spec.substr(at + 1);

    libssh2_init(0);
    int sock = tcp_connect(host, 22);
    if (sock < 0) { perror("ssh: connect"); libssh2_exit(); return 1; }

    LIBSSH2_SESSION* ses = libssh2_session_init();
    if (libssh2_session_handshake(ses, sock)) {
        std::cerr << "ssh: handshake failed\n";
        libssh2_session_free(ses); close(sock); libssh2_exit(); return 1;
    }

    std::string pwd;
    std::cout << user << '@' << host << "'s password: ";
    std::cin  >> pwd;

    if (libssh2_userauth_password(ses, user.c_str(), pwd.c_str())) {
        std::cerr << "ssh: auth failed\n";
        libssh2_session_free(ses); close(sock); libssh2_exit(); return 1;
    }

    LIBSSH2_CHANNEL* ch = libssh2_channel_open_session(ses);
    if (!ch) {
        std::cerr << "ssh: channel open failed\n";
        libssh2_session_free(ses); close(sock); libssh2_exit(); return 1;
    }
    libssh2_channel_request_pty(ch, "xterm");
    libssh2_channel_shell(ch);

    pollfd pfds[2] = {{STDIN_FILENO,POLLIN,0},{sock,POLLIN,0}};
    char buf[4096];

    while (true) {
        poll(pfds, 2, -1);
        if (pfds[0].revents & POLLIN) {           // user input → remote
            ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
            if (n <= 0) break;
            libssh2_channel_write(ch, buf, n);
        }
        if (pfds[1].revents & POLLIN) {           // remote output → local
            ssize_t n = libssh2_channel_read(ch, buf, sizeof(buf));
            if (n > 0) (void)write(STDOUT_FILENO, buf, n);
            else if (n == 0) break;               // EOF from server
        }
    }

    libssh2_channel_close(ch);
    libssh2_channel_free(ch);
    libssh2_session_disconnect(ses, "bye");
    libssh2_session_free(ses);
    close(sock);
    libssh2_exit();
    return 0;
}
