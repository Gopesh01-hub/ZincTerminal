// wget.cpp  –  mini-wget implementation using libcurl
#include "Shell.h"
#include <curl/curl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;
using vs = std::vector<std::string>;

/* ---------------- write-callback: stream network bytes -> std::ofstream ---- */
struct DLContext {
    std::ofstream file;
};

static size_t write_cb(char* ptr, size_t size, size_t nmemb, void* userdata)
{
    DLContext* ctx = static_cast<DLContext*>(userdata);
    ctx->file.write(ptr, size * nmemb);
    return size * nmemb;                 // tell libcurl we consumed everything
}

/* -------------------------------------------------------------------------- */
int builtin::wget_cmd(const vs& args)
{
    /* simple CLI:  wget URL  [ -O outfile ] */
    if (args.size() < 2) {
        std::cerr << "wget: usage: wget URL [-O outfile]\n";
        return 1;
    }

    std::string url;
    std::string outname;
    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-O" && i + 1 < args.size()) {
            outname = args[++i];
        } else if (url.empty()) {
            url = args[i];
        } else {
            std::cerr << "wget: extra argument: " << args[i] << '\n';
            return 1;
        }
    }

    if (url.empty()) {
        std::cerr << "wget: no URL given\n";
        return 1;
    }

    /* derive default filename from URL if -O not supplied */
    if (outname.empty()) {
        auto pos = url.find_last_of('/');
        std::string tail = (pos == std::string::npos) ? url : url.substr(pos + 1);
        if (tail.empty()) tail = "index.html";
        outname = tail;
    }

    /* ensure we don’t overwrite a directory */
    if (fs::is_directory(outname)) {
        std::cerr << "wget: " << outname << " is a directory\n";
        return 1;
    }

    DLContext ctx;
    ctx.file.open(outname, std::ios::binary);
    if (!ctx.file) {
        std::perror(("wget: cannot open " + outname).c_str());
        return 1;
    }

    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "wget: curl init failed\n";
        return 1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);   // handle redirects
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "zinc-terminal-miniwget/1.0");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &ctx);

    std::cout << "Downloading '" << url << "' -> " << outname << " … ";
    std::cout.flush();

    CURLcode rc = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    ctx.file.close();

    if (rc != CURLE_OK) {
        std::cerr << "\nwget: transfer failed – "
                  << curl_easy_strerror(rc) << '\n';
        fs::remove(outname);             // delete partial file
        return 1;
    }

    std::cout << "done.\n";
    return 0;
}
