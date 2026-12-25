// The Discord app's local connection: \\.\pipe\discord-ipc-N on Windows, a Unix socket discord-ipc-N in the runtime or a temporary folder
// elsewhere (Flatpak's and Snap's too). A message is an opcode, a length and JSON: a handshake with the application's number, then
// SET_ACTIVITY; the app's pings are answered. (The same as in the other ports: Red Two, Reluxe.)
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "discord.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <mutex>
#include <thread>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

namespace discord
{
const char* const kInvite = "https://discord.gg/Rhee3R4sZH";

namespace
{
const char* const kApplication = "1586109809143586828";         // (its name is what the profile says is played)
const char* const kPage = "https://github.com/gminustwo/replumbed";
const char* const kPicture = "https://raw.githubusercontent.com/gminustwo/replumbed/main/pc/icon/icon.png";

struct Shared
{
    std::mutex lock;
    std::condition_variable wake;
    std::thread thread;
    std::string version, details, state, standIn;
    int64_t since = 0;
    bool on = false, ends = false, logOnly = false;
};
Shared& S()
{
    static Shared* s = new Shared;              // (the thread may outlive main's end)
    return *s;
}

std::string Quoted(const std::string& s)
{
    std::string out = "\"";
    for (unsigned char c : s)
    {
        if (c == '"' || c == '\\') out += '\\', out += (char)c;
        else if (c < 0x20)
        {
            char b[8];
            snprintf(b, sizeof b, "\\u%04x", c);
            out += b;
        }
        else out += (char)c;
    }
    return out + "\"";
}

// "key":"value" in a message, the first one; "" when there is none.
std::string Field(const std::string& body, const char* key)
{
    const std::string k = std::string("\"") + key + "\"";
    const size_t at = body.find(k);
    if (at == std::string::npos) return "";
    const size_t v = body.find_first_not_of(" :", at + k.size());
    if (v == std::string::npos) return "";
    if (body[v] == '"')
    {
        const size_t end = body.find('"', v + 1);
        return end == std::string::npos ? "" : body.substr(v + 1, end - v - 1);
    }
    const size_t end = body.find_first_of(",}", v);
    return body.substr(v, end == std::string::npos ? end : end - v);
}

enum Op : uint32_t { Handshake, Message, Close, Ping, Pong };

class Connection
{
public:
    ~Connection() { Shut(); }
    bool Open() const
    {
#ifdef _WIN32
        return pipe != INVALID_HANDLE_VALUE;
#else
        return fd >= 0;
#endif
    }
    void Shut()
    {
#ifdef _WIN32
        if (pipe != INVALID_HANDLE_VALUE) CloseHandle(pipe);
        pipe = INVALID_HANDLE_VALUE;
#else
        if (fd >= 0) close(fd);
        fd = -1;
#endif
        in.clear();
    }
    bool Connect(const std::string& standIn)
    {
        for (int i = 0; i < (standIn.empty() ? 10 : 1); i++)
        {
            const std::string name = standIn.empty() ? "discord-ipc-" + std::to_string(i) : standIn;
#ifdef _WIN32
            pipe = CreateFileA(("\\\\.\\pipe\\" + name).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (pipe != INVALID_HANDLE_VALUE) return true;
#else
            std::vector<std::string> folders;
            for (const char* variable : {"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP"})
                if (const char* v = getenv(variable); v && *v) folders.push_back(v);
            folders.push_back("/tmp");
            for (const std::string& folder : folders)
                for (const char* sub : {"", "app/com.discordapp.Discord/", "app/dev.vencord.Vesktop/", "snap.discord/",
                                        ".flatpak/com.discordapp.Discord/xdg-run/", ".flatpak/dev.vencord.Vesktop/xdg-run/",
                                        "app/com.discordapp.DiscordCanary/", "snap.discord-canary/"})
                {
                    const std::string path = folder + "/" + sub + name;
                    sockaddr_un address{};
                    address.sun_family = AF_UNIX;
                    if (path.size() >= sizeof address.sun_path) continue;
                    memcpy(address.sun_path, path.c_str(), path.size() + 1);
                    const int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
                    if (s < 0) return false;
                    if (connect(s, (sockaddr*)&address, sizeof address) == 0)
                    {
                        fd = s;
                        return true;
                    }
                    close(s);
                }
#endif
        }
        return false;
    }
    bool Send(uint32_t op, const std::string& body)
    {
        const uint32_t head[2] = {op, (uint32_t)body.size()};
        std::string all((const char*)head, sizeof head);
        all += body;
        for (size_t done = 0; done < all.size();)
        {
#ifdef _WIN32
            DWORD n = 0;
            if (!WriteFile(pipe, all.data() + done, (DWORD)(all.size() - done), &n, nullptr)) n = 0;
#else
            const ssize_t n = send(fd, all.data() + done, all.size() - done, MSG_NOSIGNAL);
#endif
            if (n <= 0) return Shut(), false;
            done += (size_t)n;
        }
        return true;
    }
    // Takes what has come, without waiting; false: the other side is gone. (No read is ever under way in another thread, so asking
    // the pipe how much there is doesn't wait.)
    bool Receive()
    {
        for (char part[4096];;)
        {
#ifdef _WIN32
            DWORD there = 0, n = 0;
            if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &there, nullptr)) return Shut(), false;
            if (!there) return true;
            if (!ReadFile(pipe, part, std::min<DWORD>(there, sizeof part), &n, nullptr) || !n) return Shut(), false;
#else
            pollfd p{fd, POLLIN, 0};
            const int ready = poll(&p, 1, 0);
            if (!ready) return true;
            const ssize_t n = ready > 0 ? recv(fd, part, sizeof part, 0) : 0;
            if (n <= 0) return Shut(), false;
#endif
            in.append(part, (size_t)n);
        }
    }
    bool Next(uint32_t& op, std::string& body)
    {
        uint32_t head[2];
        if (in.size() < sizeof head) return false;
        memcpy(head, in.data(), sizeof head);
        if (head[1] > 1u << 20) return Shut(), false;           // (that isn't Discord)
        if (in.size() < sizeof head + head[1]) return false;
        op = head[0];
        body = in.substr(sizeof head, head[1]);
        in.erase(0, sizeof head + head[1]);
        return true;
    }

private:
#ifdef _WIN32
    HANDLE pipe = INVALID_HANDLE_VALUE;
#else
    int fd = -1;
#endif
    std::string in;
};

std::string Activity(const std::string& version, const std::string& details, const std::string& state, int64_t since)
{
    std::string a = "{\"details\":" + Quoted(details);
    if (!state.empty()) a += ",\"state\":" + Quoted(state);
    a += ",\"timestamps\":{\"start\":" + std::to_string(since) + "}";
    a += ",\"assets\":{\"large_image\":" + Quoted(kPicture) + ",\"large_text\":" + Quoted("Replumbed " + version) + "}";
    a += ",\"buttons\":[{\"label\":\"Get Replumbed\",\"url\":" + Quoted(kPage) + "},{\"label\":\"Join the Discord\",\"url\":" + Quoted(kInvite) + "}]}";
    return a;
}

std::string Command(const std::string& activity)        // ("": none anymore)
{
    static unsigned count = 0;
#ifdef _WIN32
    const unsigned long process = GetCurrentProcessId();
#else
    const unsigned long process = (unsigned long)getpid();
#endif
    return "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" + std::to_string(process) + (activity.empty() ? "" : ",\"activity\":" + activity) +
           "},\"nonce\":\"" + std::to_string(++count) + "\"}";
}

// The handshake, and its answer. "": it was taken, else why not.
std::string Greet(Connection& c)
{
    if (!c.Send(Handshake, std::string("{\"v\":1,\"client_id\":") + Quoted(kApplication) + "}")) return "it closed the connection";
    for (int waited = 0; waited < 5000; waited += 50)
    {
        if (!c.Receive()) return "it closed the connection";
        uint32_t op;
        std::string body;
        while (c.Next(op, body))
        {
            if (op == Message && Field(body, "evt") == "READY") return "";
            if (op == Close || Field(body, "evt") == "ERROR") return Field(body, "message") + " (" + Field(body, "code") + ")";
        }
        std::unique_lock<std::mutex> l(S().lock);
        if (S().wake.wait_for(l, std::chrono::milliseconds(50), [] { return S().ends; })) return "the program ends";
    }
    return "no answer";
}

void Run()
{
    using Clock = std::chrono::steady_clock;
    Connection c;
    Clock::time_point nextTry{}, lastSent{};
    std::string shown;
    bool toldMissing = false, toldShown = false;
    int refused = 0, errors = 0;
    std::unique_lock<std::mutex> l(S().lock);
    for (;; S().wake.wait_for(l, std::chrono::seconds(S().ends ? 0 : 1)))
    {
        const bool on = S().on, ends = S().ends, logOnly = S().logOnly;
        const std::string details = S().details, state = S().state, standIn = S().standIn;
        const std::string activity = details.empty() ? "" : Activity(S().version, details, state, S().since);
        l.unlock();
        const Clock::time_point now = Clock::now();
        const std::string said = details + (state.empty() ? "" : ", " + state);
        if (logOnly)
        {
            if (ends) return;
            if (on && activity != shown) fprintf(stderr, "discord: test, not sent: \"%s\"\n", said.c_str());
            shown = on ? activity : "";
        }
        else if (!on || ends)
        {
            if (c.Open())
            {
                if (!shown.empty()) c.Send(Message, Command(""));
                c.Shut();
                fprintf(stderr, "discord: the status is taken away (%s)\n", ends ? "the program ends" : "switched off");
            }
            shown.clear();
            nextTry = {};
            toldMissing = false;
        }
        else if (!c.Open() && now >= nextTry)
        {
            nextTry = now + std::chrono::seconds(refused >= 3 ? 120 : 20);
            if (!c.Connect(standIn))
            {
                if (!toldMissing) fprintf(stderr, "discord: no Discord app is running here (looked for every 20 s)\n");
                toldMissing = true;
            }
            else if (const std::string why = Greet(c); !why.empty())
            {
                c.Shut();
                if (++refused <= 3) fprintf(stderr, "discord: the Discord app did not take the connection: %s\n", why.c_str());
            }
            else
            {
                refused = 0;
                toldMissing = toldShown = false;
                shown.clear();
                fprintf(stderr, "discord: connected to the Discord app\n");
            }
        }
        if (c.Open())
        {
            uint32_t op;
            std::string body;
            c.Receive();
            while (c.Open() && c.Next(op, body))
            {
                if (op == Ping) c.Send(Pong, body);
                else if (op == Close) c.Shut();
                else if (Field(body, "evt") == "ERROR")
                {
                    if (++errors <= 5) fprintf(stderr, "discord: the status was refused: %s (%s)\n", Field(body, "message").c_str(), Field(body, "code").c_str());
                }
                else if (Field(body, "cmd") == "SET_ACTIVITY" && !toldShown)
                {
                    toldShown = true;
                    fprintf(stderr, "discord: the Discord app shows it\n");
                }
            }
            if (!c.Open())
            {
                fprintf(stderr, "discord: the Discord app closed the connection\n");
                nextTry = now + std::chrono::seconds(20);
            }
            // (Discord takes five in 20 seconds)
            else if (!activity.empty() && activity != shown && now - lastSent >= std::chrono::seconds(4) && c.Send(Message, Command(activity)))
            {
                shown = activity;
                lastSent = now;
                fprintf(stderr, "discord: showing \"%s\"\n", said.c_str());
            }
        }
        l.lock();
        if (S().ends && !c.Open()) return;
    }
}
}

void Start(const std::string& version, bool test, bool on)
{
    const char* wish = getenv("NSMB_DISCORD");
    if (test && !wish) return;
    Shared& s = S();
    s.version = version;
    s.on = on;
    s.since = (int64_t)time(nullptr);
    if (wish && !strcmp(wish, "log")) s.logOnly = true;
    else if (wish && strcmp(wish, "on")) s.standIn = wish;
    fprintf(stderr, "discord: the status is %s\n", on ? "on" : "off");
    s.thread = std::thread(Run);
}

void SetOn(bool on)
{
    std::lock_guard<std::mutex> l(S().lock);
    S().on = on;
    S().wake.notify_one();
}

void Show(const std::string& details, const std::string& state)
{
    std::lock_guard<std::mutex> l(S().lock);
    S().details = details;
    S().state = state;
}

void Finish()
{
    {
        std::lock_guard<std::mutex> l(S().lock);
        S().ends = true;
        S().wake.notify_one();
    }
    if (S().thread.joinable()) S().thread.join();
}
}
