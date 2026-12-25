// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "http.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

namespace http
{
namespace
{
std::wstring Wide(const std::string& s)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

struct Handle
{
    HINTERNET h;
    ~Handle() { if (h) WinHttpCloseHandle(h); }
};
constexpr size_t kMost = 16 << 20;

// data: what is sent, or null (GET).
Reply Ask(const std::string& url, const std::string* data, const std::string& contentType, const std::string& userAgent, const Taker& take)
{
    Reply r;
    const std::wstring wide = Wide(url);
    wchar_t host[256], path[2048];
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof parts;
    parts.lpszHostName = host, parts.dwHostNameLength = 256;
    parts.lpszUrlPath = path, parts.dwUrlPathLength = 2048;
    const auto failed = [&] { r.status = 0; r.error = GetLastError(); return r; };
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts)) return failed();
    const Handle session{WinHttpOpen(Wide(userAgent).c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)};
    if (!session.h || !WinHttpSetTimeouts(session.h, 10000, 10000, 15000, 30000)) return failed();
    const Handle connection{WinHttpConnect(session.h, host, parts.nPort, 0)};
    if (!connection.h) return failed();
    const Handle request{WinHttpOpenRequest(connection.h, data ? L"POST" : L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0)};
    if (!request.h) return failed();
    const std::wstring header = L"Content-Type: " + Wide(contentType);
    const DWORD size = data ? (DWORD)data->size() : 0;
    if (!WinHttpSendRequest(request.h, data ? header.c_str() : WINHTTP_NO_ADDITIONAL_HEADERS, data ? (DWORD)-1 : 0, data ? (void*)data->data() : nullptr, size, size, 0)
        || !WinHttpReceiveResponse(request.h, nullptr)) return failed();
    DWORD status = 0, statusSize = sizeof status;
    if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                             WINHTTP_NO_HEADER_INDEX)) return failed();
    r.status = (int)status;
    for (;;)
    {
        char part[16384];
        DWORD got = 0;
        if (!WinHttpReadData(request.h, part, sizeof part, &got)) return failed();
        if (!got) return r;
        if (take && r.status == 200)
        {
            if (!take(part, got)) return r.status = 0, r;
            continue;
        }
        r.body.append(part, got);
        if (r.body.size() > kMost) return r.status = 0, r;
    }
}
}
}
#else
#include <dlfcn.h>
#include <mutex>

namespace http
{
namespace
{
// libcurl as every system has it (its numbers have not changed since they exist), looked for when it is needed.
struct Curl
{
    int (*init)(long) = nullptr;
    void* (*open)() = nullptr;
    int (*set)(void*, int, ...) = nullptr;
    int (*perform)(void*) = nullptr;
    int (*info)(void*, int, ...) = nullptr;
    void (*close)(void*) = nullptr;
    void* (*append)(void*, const char*) = nullptr;
    void (*freeList)(void*) = nullptr;
    bool ok = false;

    Curl()
    {
        void* lib = nullptr;
        for (const char* name : {"libcurl.so.4", "libcurl-gnutls.so.4"})
            if ((lib = dlopen(name, RTLD_NOW | RTLD_LOCAL))) break;
        if (!lib) return;
        const auto get = [&](auto& f, const char* name) { return (f = (std::decay_t<decltype(f)>)dlsym(lib, name)) != nullptr; };
        ok = get(init, "curl_global_init") && get(open, "curl_easy_init") && get(set, "curl_easy_setopt") && get(perform, "curl_easy_perform")
             && get(info, "curl_easy_getinfo") && get(close, "curl_easy_cleanup") && get(append, "curl_slist_append")
             && get(freeList, "curl_slist_free_all") && init(3) == 0;
    }
};
constexpr int kUrl = 10002, kPostFields = 10015, kPostSize = 60, kHeaders = 10023, kUserAgent = 10018, kWriteFunction = 20011, kWriteData = 10001,
              kNoSignal = 99, kTimeout = 13, kConnectTimeout = 78, kStatus = 0x200002, kFollow = 52, kSlowest = 19, kSlowFor = 20, kProtocols = 181,
              kFollowProtocols = 182, kOnlyHttps = 2, kFailOnError = 45;
constexpr size_t kMost = 16 << 20;

struct Into
{
    std::string* body;
    const Taker* take;
};

size_t Take(const char* data, size_t one, size_t count, void* into)
{
    const Into& to = *(const Into*)into;
    if (*to.take) return (*to.take)(data, one * count) ? one * count : 0;
    if (to.body->size() + one * count > kMost) return 0;
    to.body->append(data, one * count);
    return one * count;
}

// data: what is sent, or null (GET).
Reply Ask(const std::string& url, const std::string* data, const std::string& contentType, const std::string& userAgent, const Taker& take)
{
    static const Curl curl;
    Reply r;
    void* const c = curl.ok ? curl.open() : nullptr;
    if (!c) return r.error = 2, r;
    void* const headers = data ? curl.append(nullptr, ("Content-Type: " + contentType).c_str()) : nullptr;
    const Into into{&r.body, &take};
    curl.set(c, kUrl, url.c_str());
    if (data)
    {
        curl.set(c, kPostFields, data->c_str());
        curl.set(c, kPostSize, (long)data->size());
        curl.set(c, kHeaders, headers);
    }
    else
    {
        curl.set(c, kFollow, 1L);
        if (url.compare(0, 8, "https://") == 0) curl.set(c, kProtocols, (long)kOnlyHttps), curl.set(c, kFollowProtocols, (long)kOnlyHttps);
        if (take) curl.set(c, kFailOnError, 1L);        // (what comes is the file or nothing)
    }
    curl.set(c, kUserAgent, userAgent.c_str());
    curl.set(c, kWriteFunction, Take);
    curl.set(c, kWriteData, &into);
    curl.set(c, kNoSignal, 1L);
    curl.set(c, kConnectTimeout, 10L);
    if (take) curl.set(c, kSlowest, 1000L), curl.set(c, kSlowFor, 30L);     // (a file takes as long as it takes)
    else curl.set(c, kTimeout, 45L);
    long status = 0;
    const int error = curl.perform(c);
    if (error) r.error = (unsigned long)error;
    else if (curl.info(c, kStatus, &status) == 0) r.status = (int)status;
    if (headers) curl.freeList(headers);
    curl.close(c);
    return r;
}
}
}
#endif

namespace http
{
Reply Post(const std::string& url, const std::string& data, const std::string& contentType, const std::string& userAgent)
{
    return Ask(url, &data, contentType, userAgent, nullptr);
}

Reply Get(const std::string& url, const std::string& userAgent, const Taker& take) { return Ask(url, nullptr, "", userAgent, take); }
}
