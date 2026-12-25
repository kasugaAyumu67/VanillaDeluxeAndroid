// One HTTP request, with Windows' own client or the system's libcurl. Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <functional>
#include <string>

namespace http
{
struct Reply
{
    int status = 0;             // 0: none came
    unsigned long error = 0;    // Windows' or libcurl's, then
    std::string body;
};
Reply Post(const std::string& url, const std::string& data, const std::string& contentType, const std::string& userAgent);
// take: gets what comes, piece by piece, in place of the reply's body, and ends the request with false.
using Taker = std::function<bool(const char* data, size_t size)>;
Reply Get(const std::string& url, const std::string& userAgent, const Taker& take = nullptr);
}
