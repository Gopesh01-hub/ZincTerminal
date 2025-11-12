// scp.cpp — minimal local → remote copy via libssh2 (password auth)
#include "Shell.h"
#include <libssh2.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fstream>
#include <iostream>

using vs = std::vector<std::string>;

/* -------------------- helper: open TCP + SSH session ----------------- */
static bool open_session(const std::string &host, int port,
                         LIBSSH2_SESSION *&sess, int &sock)
{
    addrinfo hints{}, *ai = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &ai) != 0)
        return false;

    sockaddr_in sin = *reinterpret_cast<sockaddr_in *>(ai->ai_addr);
    sin.sin_port = htons(port);
    freeaddrinfo(ai);

    sock = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0 || connect(sock, (sockaddr *)&sin, sizeof(sin)) < 0)
        return false;

    sess = libssh2_session_init();
    return libssh2_session_handshake(sess, sock) == 0;
}

/* -------------------- builtin entry ---------------------------------- */
int builtin::scp_cmd(const vs &a)
{
    if (a.size() != 3)
    {
        std::cerr << "scp: usage: scp LOCALFILE user@host:/path\n";
        return 1;
    }
    const std::string local = a[1];
    const std::string spec = a[2];

    /* split user@host:/path */
    auto at = spec.find('@'), colon = spec.find(':');
    if (at == std::string::npos || colon == std::string::npos || colon < at)
    {
        std::cerr << "scp: bad destination format\n";
        return 1;
    }
    const std::string user = spec.substr(0, at);
    const std::string host = spec.substr(at + 1, colon - at - 1);
    const std::string rpath = spec.substr(colon + 1);

    /* init libssh2 */
    libssh2_init(0);
    LIBSSH2_SESSION *session = nullptr;
    int sock = -1;
    if (!open_session(host, 22, session, sock))
    {
        perror("scp: connect");
        libssh2_exit();
        return 1;
    }

    /* password prompt */
    std::string pwd;
    std::cout << user << '@' << host << "'s password: ";
    std::cin >> pwd;

    if (libssh2_userauth_password(session, user.c_str(), pwd.c_str()))
    {
        std::cerr << "scp: authentication failed\n";
        libssh2_session_free(session);
        close(sock);
        libssh2_exit();
        return 1;
    }

    /* stat + open local file */
    struct stat st{};
    if (stat(local.c_str(), &st) != 0)
    {
        perror("scp: stat");
        libssh2_session_free(session);
        close(sock);
        libssh2_exit();
        return 1;
    }
    std::ifstream fin(local, std::ios::binary);
    if (!fin)
    {
        std::cerr << "scp: cannot open " << local << '\n';
        libssh2_session_free(session);
        close(sock);
        libssh2_exit();
        return 1;
    }

    /* open remote file via SCP */
    LIBSSH2_CHANNEL *chan =
        libssh2_scp_send(session, rpath.c_str(), st.st_mode & 0644, st.st_size);
    if (!chan)
    {
        std::cerr << "scp: cannot open remote path\n";
        libssh2_session_free(session);
        close(sock);
        libssh2_exit();
        return 1;
    }

    /* copy loop */
    char buf[16384];
    while (fin)
    {
        fin.read(buf, sizeof(buf));
        std::streamsize n = fin.gcount();
        if (n > 0 && libssh2_channel_write(chan, buf, n) < 0)
        {
            std::cerr << "scp: write error\n";
            libssh2_channel_free(chan);
            libssh2_session_free(session);
            close(sock);
            libssh2_exit();
            return 1;
        }
    }

    libssh2_channel_send_eof(chan);
    libssh2_channel_wait_eof(chan);
    libssh2_channel_free(chan);

    std::cout << "Copied to " << host << ':' << rpath << '\n';

    libssh2_session_disconnect(session, "bye");
    libssh2_session_free(session);
    close(sock);
    libssh2_exit();
    return 0;
}
