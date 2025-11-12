// curl.cpp
#include "Shell.h"
#include <curl/curl.h>
#include <fstream>
#include <iostream>
#include <sstream>

using vs = std::vector<std::string>;

struct Ctx
{
    std::ostream *out;
};
static size_t wr(char *p, size_t s, size_t n, void *ud)
{
    Ctx *c = static_cast<Ctx *>(ud);
    c->out->write(p, s * n);
    return s * n;
}

int builtin::curl_cmd(const vs &a)
{
    if (a.size() < 2)
    {
        std::cerr << "curl: usage: curl URL [-o file]\n";
        return 1;
    }
    std::string url, outfile;
    for (size_t i = 1; i < a.size(); ++i)
    {
        if (a[i] == "-o" && i + 1 < a.size())
            outfile = a[++i];
        else if (url.empty())
            url = a[i];
        else
        {
            std::cerr << "curl: extra arg " << a[i] << '\n';
            return 1;
        }
    }
    std::ofstream fout;
    Ctx ctx;
    if (!outfile.empty())
    {
        fout.open(outfile, std::ios::binary);
        ctx.out = &fout;
    }
    else
        ctx.out = &std::cout;

    CURL *c = curl_easy_init();
    if (!c)
    {
        std::cerr << "curl: init fail\n";
        return 1;
    }
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_USERAGENT, "zinc-mini-curl/1.0");
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, wr);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &ctx);

    CURLcode rc = curl_easy_perform(c);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK)
    {
        std::cerr << "curl: " << curl_easy_strerror(rc) << '\n';
        return 1;
    }
    return 0;
}
