// New versions (update.h).
//
// Nothing is sent but the requests themselves. For tests NSMB_UPDATE_LIST is another address for the list of releases, and has a copy
// built from source look for them too.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "update.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <zlib.h>
#endif

#include "http.h"
#include "json.h"

namespace fs = std::filesystem;

namespace update
{
namespace
{
const char* const kList = "https://api.github.com/repos/gminustwo/replumbed/releases?per_page=20";
#ifdef _WIN32
const char* const kEnd = "-windows-x64.zip";
const char* const kProgram = "replumbed.exe";       // (its name in the zip: here it may have another)
const char* const kWork = "replumbed-update";       // the folder that a new version is loaded into
#else
const char* const kEnd = "-linux-x86_64.AppImage";
const char* const kWork = ".replumbed-update";      // the AppImage's name with this: the new one while it is loaded
#endif
const char* const kOld = ".replumbed-old";          // what an update has replaced, until the next start

struct Release
{
    std::string url, sha256;
    uint64_t size = 0;
};

// (never destroyed: a thread may outlive main)
struct Shared
{
    std::mutex lock;
    View view;
    Release release;
    std::atomic<bool> stop{false};
    fs::path program;                               // the folder it is in
    std::string version, agent;
    std::atomic<bool> looking{false};
};
Shared& S()
{
    static Shared& s = *new Shared;
    return s;
}

void Say(State state, const std::string& problem = "")
{
    std::lock_guard<std::mutex> l(S().lock);
    S().view.state = state;
    S().view.problem = problem;
}

// "v0.0.8" as 0, 0, 8. (A playtest build's letter after it doesn't count.)
bool Numbers(const std::string& version, std::array<int, 3>& to)
{
    return sscanf(version.c_str() + (version[0] == 'v'), "%d.%d.%d", &to[0], &to[1], &to[2]) == 3;
}

// The file that this program is: the exe, or the AppImage ("": neither, or not one that updates itself).
fs::path Own()
{
    std::error_code e;
#ifdef _WIN32
    wchar_t path[2048];
    const DWORD n = GetModuleFileNameW(nullptr, path, 2048);
    if (!n || n >= 2048) return {};
    const fs::path own = path;
    if (!fs::exists(own, e)) return {};
    if (!getenv("NSMB_UPDATE_LIST") && fs::exists(own.parent_path() / "CMakeCache.txt", e)) return {};      // (built from source)
    return own;
#else
    const char* image = getenv("APPIMAGE");
    return image && *image && fs::exists(image, e) ? fs::path(image) : fs::path();
#endif
}

// ---------------------------------------------------------------- SHA-256

struct Sha256
{
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t held[64];
    uint64_t length = 0;

    static uint32_t Turn(uint32_t x, int n) { return x >> n | x << (32 - n); }
    void Block(const uint8_t* p)
    {
        // (the first 32 bits of the fractional parts of the cube roots of the first 64 primes)
        static const uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
            0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
            0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
            0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
            0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
            0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        uint32_t w[64], v[8];
        for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4 * i] << 24 | (uint32_t)p[4 * i + 1] << 16 | (uint32_t)p[4 * i + 2] << 8 | p[4 * i + 3];
        for (int i = 16; i < 64; i++)
            w[i] = w[i - 16] + (Turn(w[i - 15], 7) ^ Turn(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (Turn(w[i - 2], 17) ^ Turn(w[i - 2], 19) ^ w[i - 2] >> 10);
        memcpy(v, h, sizeof v);
        for (int i = 0; i < 64; i++)
        {
            const uint32_t a = v[7] + (Turn(v[4], 6) ^ Turn(v[4], 11) ^ Turn(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
            const uint32_t b = (Turn(v[0], 2) ^ Turn(v[0], 13) ^ Turn(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
            for (int j = 7; j > 0; j--) v[j] = v[j - 1];
            v[4] += a;
            v[0] = a + b;
        }
        for (int i = 0; i < 8; i++) h[i] += v[i];
    }
    void Add(const void* data, size_t n)
    {
        const uint8_t* p = (const uint8_t*)data;
        while (n)
        {
            const size_t at = length % 64, part = std::min(n, 64 - at);
            memcpy(held + at, p, part);
            p += part, n -= part, length += part;
            if (length % 64 == 0) Block(held);
        }
    }
    std::string End()
    {
        const uint64_t bits = length * 8;
        const uint8_t one = 0x80, zero = 0;
        Add(&one, 1);
        while (length % 64 != 56) Add(&zero, 1);
        uint8_t last[8];
        for (int i = 0; i < 8; i++) last[i] = (uint8_t)(bits >> (56 - 8 * i));
        Add(last, 8);
        char hex[65];
        for (int i = 0; i < 8; i++) snprintf(hex + 8 * i, 9, "%08x", h[i]);
        return hex;
    }
};

// ---------------------------------------------------------------- looking for one

// The titles of the notes' points ("- **Title.** more"), or the points' first sentences.
std::vector<std::string> News(const std::string& notes)
{
    std::vector<std::string> out;
    for (size_t at = 0; at < notes.size() && out.size() < 8;)
    {
        size_t end = notes.find('\n', at);
        if (end == std::string::npos) end = notes.size();
        std::string line = notes.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.size() < 4 || (line.compare(0, 2, "- ") && line.compare(0, 2, "* "))) continue;
        line.erase(0, 2);
        if (line.compare(0, 2, "**") == 0 && line.find("**", 2) != std::string::npos) line = line.substr(2, line.find("**", 2) - 2);
        else if (const size_t stop = line.find(". "); stop != std::string::npos) line.erase(stop);
        while (!line.empty() && (line.back() == '.' || line.back() == ':')) line.pop_back();
        if (!line.empty()) out.push_back(line);
    }
    return out;
}

void Look()
{
    Shared& s = S();
    struct Done { ~Done() { S().looking = false; } } done;
    const char* list = getenv("NSMB_UPDATE_LIST");
    const http::Reply reply = http::Get(list && *list ? list : kList, s.agent);
    if (reply.status != 200)
    {
        fprintf(stderr, "update: GitHub's list of versions could not be read (status %d, error %lu)\n", reply.status, reply.error);
        return;
    }
    // (GitHub's own "latest" leaves out the ones marked as pre-releases)
    std::array<int, 3> best{}, now{};
    if (!Numbers(s.version, now)) return;
    best = now;
    View view;
    Release release;
    const json::Value releases = json::Parse(reply.body);
    for (const json::Value& r : releases.items)
    {
        std::array<int, 3> n{};
        const std::string& tag = r["tag_name"].text;
        if (r["draft"].yes || !Numbers(tag, n) || !(n > best)) continue;
        for (const json::Value& a : r["assets"].items)
        {
            const std::string &name = a["name"].text, &url = a["browser_download_url"].text, &digest = a["digest"].text;
            const size_t end = strlen(kEnd);
            if (name.size() <= end || name.compare(name.size() - end, end, kEnd) || url.empty()) continue;
            best = n;
            release = {url, digest.compare(0, 7, "sha256:") ? "" : digest.substr(7), (uint64_t)std::max(0.0, a["size"].number)};
            view.version = tag.substr(tag[0] == 'v');
            view.news = News(r["body"].text);
            break;
        }
    }
    if (best == now)
    {
        fprintf(stderr, "update: this is the newest version\n");
        return;
    }
    view.state = State::Found;
    fprintf(stderr, "update: version %s is there (%.1f MB)\n", view.version.c_str(), (double)release.size / 1048576.0);
    std::lock_guard<std::mutex> l(s.lock);
    if (s.view.state != State::None && s.view.state != State::Found) return;
    s.view = view;
    s.release = release;
}

// ---------------------------------------------------------------- loading and installing it

// "": it is there, complete and as it was released.
std::string Load(const Release& release, const fs::path& to)
{
    Shared& s = S();
    std::ofstream file(to, std::ios::binary | std::ios::trunc);
    if (!file) return "The program's folder can't be written to.";
    Sha256 sum;
    uint64_t came = 0;
    bool written = true;
    const http::Reply reply = http::Get(release.url, s.agent, [&](const char* data, size_t n) {
        if (s.stop) return false;
        written = (bool)file.write(data, (std::streamsize)n);
        sum.Add(data, n);
        came += n;
        std::lock_guard<std::mutex> l(s.lock);
        s.view.progress = release.size ? std::min(1.0f, (float)((double)came / (double)release.size)) : 0.0f;
        return written;
    });
    file.close();
    if (!written || !file) return "There is not enough room on the disk.";
    if (reply.status != 200)
    {
        fprintf(stderr, "update: loading it ended with status %d, error %lu, after %llu bytes\n", reply.status, reply.error, (unsigned long long)came);
        return "The download did not finish.";
    }
    if (const std::string got = sum.End(); (release.size && came != release.size) || (!release.sha256.empty() && got != release.sha256))
    {
        fprintf(stderr, "update: it is not the file that was released: %llu bytes of %llu, SHA-256 %s\n", (unsigned long long)came, (unsigned long long)release.size, got.c_str());
        return "The download was damaged.";
    }
    return "";
}

#ifdef _WIN32
uint32_t At32(const std::vector<uint8_t>& d, size_t at) { return d[at] | d[at + 1] << 8 | d[at + 2] << 16 | (uint32_t)d[at + 3] << 24; }
uint32_t At16(const std::vector<uint8_t>& d, size_t at) { return d[at] | d[at + 1] << 8; }

// The zip's files into this folder, without the folder that they are all in. false: it isn't whole.
bool Unpack(const fs::path& zip, const fs::path& to)
{
    std::ifstream file(zip, std::ios::binary);
    const std::vector<uint8_t> d((std::istreambuf_iterator<char>(file)), {});
    if (d.size() < 22) return false;
    size_t end = d.size() - 22;
    while (At32(d, end) != 0x06054b50)
        if (!end--) return false;
    const uint32_t count = At16(d, end + 10);
    std::error_code e;
    size_t at = At32(d, end + 16);
    for (uint32_t i = 0; i < count; i++)
    {
        if (at + 46 > d.size() || At32(d, at) != 0x02014b50) return false;
        const uint32_t way = At16(d, at + 10), crc = At32(d, at + 16), packed = At32(d, at + 20), size = At32(d, at + 24), names = At16(d, at + 28);
        const size_t from = At32(d, at + 42), next = at + 46 + names + At16(d, at + 30) + At16(d, at + 32);
        if (next > d.size() || from + 30 > d.size()) return false;
        std::string name((const char*)&d[at + 46], names);
        at = next;
        name.erase(0, name.find('/') == std::string::npos ? name.size() : name.find('/') + 1);
        if (name.empty() || name.back() == '/') continue;
        const fs::path path = fs::u8path(name);
        if (path.is_absolute() || path.has_root_name() || std::find(path.begin(), path.end(), "..") != path.end()) return false;
        const size_t data = from + 30 + At16(d, from + 26) + At16(d, from + 28);
        if (data + packed > d.size()) return false;
        std::vector<uint8_t> out(size);
        if (way == 0 && packed == size) std::copy_n(d.begin() + (ptrdiff_t)data, size, out.begin());
        else if (way == 8)
        {
            z_stream z{};
            z.next_in = (Bytef*)&d[data], z.avail_in = packed, z.next_out = out.data(), z.avail_out = size;
            if (inflateInit2(&z, -15) != Z_OK) return false;
            const int r = inflate(&z, Z_FINISH);
            inflateEnd(&z);
            if (r != Z_STREAM_END || z.total_out != size) return false;
        }
        else return false;
        if (crc32(0, out.data(), size) != crc) return false;
        fs::create_directories((to / path).parent_path(), e);
        std::ofstream file(to / path, std::ios::binary);
        if (!file.write((const char*)out.data(), size) || (file.close(), !file)) return false;
    }
    return count > 0;
}

// (a moment later, when an antivirus program is still reading it or a program that has just ended had it)
bool Move(const fs::path& from, const fs::path& to)
{
    std::error_code e;
    for (int i = 0; i < 30; i++)
    {
        fs::rename(from, to, e);
        if (!e) return true;
        Sleep(100);
    }
    fprintf(stderr, "update: error: %s could not be renamed: %s\n", from.filename().u8string().c_str(), e.message().c_str());
    return false;
}

// Each new file goes where the old one is, which gets another name (a running program can be renamed, but not written over). The HD
// maker's folder goes as a whole; user/ is never touched. false: everything is as it was.
bool Swap(const fs::path& fresh, const fs::path& program)
{
    struct Change
    {
        fs::path from, to, old;
        bool hadOld = false, done = false;
    };
    std::vector<Change> changes;
    std::error_code e;
    const auto add = [&](const fs::path& from, const fs::path& to) {
        Change c{from, to, to};
        c.old += kOld;
        for (int i = 2; fs::remove_all(c.old, e), fs::exists(c.old, e); i++) (c.old = to) += kOld + std::to_string(i);     // (still in use)
        changes.push_back(c);
    };
    for (const auto& top : fs::directory_iterator(fresh, e))
    {
        const fs::path name = top.path().filename();
        if (name == "user" || name == kProgram) continue;
        if (!top.is_directory(e) || name == "hd") add(top.path(), program / name);
        else
            for (const auto& f : fs::recursive_directory_iterator(top.path(), e))
                if (!f.is_directory(e)) add(f.path(), program / f.path().lexically_relative(fresh));
    }
    add(fresh / kProgram, program / Own().filename());
    bool good = true;
    for (Change& c : changes)
    {
        fs::create_directories(c.to.parent_path(), e);
        if (fs::exists(c.to, e)) good = c.hadOld = Move(c.to, c.old);
        if (good) good = c.done = Move(c.from, c.to);
        if (!good) break;
    }
    for (Change& c : changes)
    {
        if (good) fs::remove_all(c.old, e);         // (what is in use goes at the next start)
        if (!good && c.done) Move(c.to, c.from);
        if (!good && c.hadOld) Move(c.old, c.to);
    }
    return good;
}
#endif

void Fetch(Release release)
{
    Shared& s = S();
    std::error_code e;
#ifdef _WIN32
    const fs::path work = s.program / kWork, loaded = work / "new.zip";
    fs::remove_all(work, e);
    fs::create_directories(work, e);
#else
    const fs::path own = Own();
    fs::path loaded = own;
    loaded += kWork;
#endif
    std::string problem = Load(release, loaded);
    if (problem.empty() && !s.stop)
    {
        Say(State::Installing);
#ifdef _WIN32
        if (!Unpack(loaded, work / "new") || !fs::exists(work / "new" / kProgram, e)) problem = "The download was damaged.";
        else if (!Swap(work / "new", s.program)) problem = "The program's files could not be replaced.";
#else
        fs::permissions(loaded, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec | fs::perms::others_read | fs::perms::others_exec, e);
        if (!e) fs::rename(loaded, own, e);
        if (e) problem = "The AppImage could not be replaced.";
#endif
    }
    std::error_code none;
#ifdef _WIN32
    fs::remove_all(work, none);
#else
    fs::remove(loaded, none);
#endif
    if (s.stop)
    {
        fprintf(stderr, "update: stopped\n");
        Say(State::Found);
    }
    else if (!problem.empty())
    {
        fprintf(stderr, "update: error: %s\n", problem.c_str());
        Say(State::Failed, problem);
    }
    else
    {
        fprintf(stderr, "update: version %s is installed\n", Now().version.c_str());
        Say(State::Installed);
    }
}
}

void Start(const std::string& programDir, const std::string& version)
{
    Shared& s = S();
    s.program = fs::u8path(programDir);
    s.version = version;
#ifdef _WIN32
    s.agent = "Replumbed/" + version + " (Windows; x86-64; +https://github.com/gminustwo/replumbed)";
#else
    s.agent = "Replumbed/" + version + " (Linux; x86-64; +https://github.com/gminustwo/replumbed)";
#endif
    fs::path own = Own();
    if (own.empty()) return;
    std::error_code e;
#ifdef _WIN32
    // (what is still in use, by the program that this one was started from, stays until the next start)
    std::vector<fs::path> old;
    for (const auto& f : fs::directory_iterator(s.program, e))
        if (f.path().filename().u8string().find(kOld) != std::string::npos) old.push_back(f.path());
    for (const fs::path& f : old) fs::remove_all(f, e);
    fs::remove_all(s.program / kWork, e);
#else
    fs::remove(own += kWork, e);
#endif
}

void Check()
{
    if (Own().empty() || S().looking.exchange(true)) return;
    std::thread(Look).detach();
}

View Now()
{
    std::lock_guard<std::mutex> l(S().lock);
    return S().view;
}

bool Busy()
{
    const State state = Now().state;
    return state == State::Loading || state == State::Installing || state == State::Installed;
}

void Install()
{
    Shared& s = S();
    Release release;
    {
        std::lock_guard<std::mutex> l(s.lock);
        if (s.view.state != State::Found && s.view.state != State::Failed) return;
        s.view.state = State::Loading;
        s.view.progress = 0;
        release = s.release;
    }
    s.stop = false;
    fprintf(stderr, "update: loading version %s\n", Now().version.c_str());
    std::thread(Fetch, release).detach();
}

void Stop()
{
    if (Now().state == State::Loading) S().stop = true;
}

void Finish()
{
    Stop();
    for (int i = 0; i < 1500 && (Now().state == State::Loading || Now().state == State::Installing); i++) std::this_thread::sleep_for(std::chrono::milliseconds(20));
}
}
