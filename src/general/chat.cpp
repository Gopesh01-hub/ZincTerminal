// chat.cpp  –  built-in that sends a prompt to OpenRouter
// ────────────────────────────────────────────────────────────
#include "Shell.h"
#include <curl/curl.h>
#include <json.hpp>                // single-header nlohmann/json
#include <iostream>
#include <sstream>

/* type shortcuts */
using vs   = std::vector<std::string>;
using json = nlohmann::json;

/* ----------------------------------- libcurl callback */
static size_t write_to_string(void* ptr, size_t sz, size_t nmemb, void* userdata)
{
    auto* out = static_cast<std::string*>(userdata);
    out->append(static_cast<char*>(ptr), sz * nmemb);
    return sz * nmemb;
}

/* ----------------------------------- built-in entry */
int builtin::chat_cmd(const vs& argv)
{
    /* grab user prompt -------------------------------------------------- */
    if (argv.size() < 2) {
        std::cerr << "chat: you must supply a prompt\n";
        return 1;
    }
    std::ostringstream oss;
    for (size_t i = 1; i < argv.size(); ++i) {
        if (i > 1) oss << ' ';
        oss << argv[i];
    }
    const std::string prompt = oss.str();

    /* API key & model --------------------------------------------------- */
    const char* key ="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";// std::getenv("OPENROUTER_API_KEY");
    if (!key || !*key) {
        std::cerr << "chat: OPENROUTER_API_KEY not set\n";
        return 1;
    }

    /* pick a model (must exist in your account’s model list) */
    const char* model = "deepseek/deepseek-chat-v3.1:free";
    // e.g. "mistralai/Mixtral-8x7B-Instruct-v0.1", "deepseek-ai/DeepSeek-V3-0324", …

    /* JSON request body ------------------------------------------------- */
    json body = {
        {"model", model},
        {"messages", {
            { {"role","user"}, {"content", prompt} }
        }}
        // add "stream": true here if you later implement streaming
    };
    const std::string body_str = body.dump();

    /* libcurl POST ------------------------------------------------------ */
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "chat: curl init failed\n";
        return 1;
    }
    struct curl_slist* hdrs = nullptr;
    hdrs = curl_slist_append(hdrs, "Content-Type: application/json");
    hdrs = curl_slist_append(hdrs, (std::string("Authorization: Bearer ") + key).c_str());
    hdrs = curl_slist_append(hdrs, "HTTP-Referer: http://localhost");   // optional but polite
    hdrs = curl_slist_append(hdrs, "X-Title: zinc-terminal-shell");     // optional

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL,
                     "https://openrouter.ai/api/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body_str.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, body_str.size());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_to_string);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    CURLcode rc = curl_easy_perform(curl);
    curl_slist_free_all(hdrs);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK) {
        std::cerr << "chat: network error – " << curl_easy_strerror(rc) << '\n';
        return 1;
    }

    /* JSON decode & print ---------------------------------------------- */
    try {
        json j = json::parse(response);

        if (j.contains("choices")) {
            std::cout << j["choices"][0]["message"]["content"] << '\n';
        } else if (j.contains("error")) {
            std::cerr << "chat: API error – "
                      << j["error"]["message"] << '\n';
            return 1;
        } else {
            std::cerr << "chat: unexpected response shape\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "chat: JSON parse failed – " << e.what() << '\n';
        return 1;
    }
    return 0;
}
