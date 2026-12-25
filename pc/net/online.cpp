// The link's way over the internet (carrier.h): the gminustwo ports' room service and WebRTC connections (netrelay.cpp).
//
// The host opens a room on the service (a Cloudflare Worker, wss://relay.gminustwo.workers.dev), which gives it a code of six
// characters and keeps the room while the host's socket is open. Who joins looks the code up, takes a seat and makes the offer; the
// two pass WebRTC's few messages through the service, then the joining side lets its socket go. Play never passes through the
// service: each connection is encrypted from end to end and goes through Cloudflare's TURN relay, so that no player learns another's
// address. Of its two channels only "play" is used, unordered and never sent again: the link sees to what is lost.
//
// The log names no address, and shows two characters of a code.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/select.h>
#endif

#include "carrier.h"
#include "json.h"
#include "link.h"
#include "netrelay.h"

namespace together
{
namespace
{
constexpr const char* kService = "wss://relay.gminustwo.workers.dev";
constexpr const char* kGame = "4132444500000000";       // the service's name for this game ("A2DE")
constexpr const char* kProto = "1";
constexpr const char* kCodeLetters = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";     // (no I, L, O, 0, 1)
constexpr double kAnswer = 15;                          // seconds for the service to answer
constexpr double kAttempt = 30;                         // to connect, once the seat is taken
constexpr double kTries[] = {6, 10, kAttempt};          // so long each try has: some networks (VPNs) never answer one connection and do the next
constexpr int kMostTries = (int)(sizeof kTries / sizeof kTries[0]);
constexpr double kRoomWaits = 55;                       // so long the service keeps a room whose host is gone
enum { PlayChannel = 1 };

const char* const kNoService = "The room service can't be reached.";
const char* const kNoRelay = "The relay isn't available. Try again later.";
const char* const kNoWay = "The other player can't be reached.";

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// What the program shows and asks for; one for all, as only one carrier is in use at a time.
std::mutex viewLock;
OnlineView view;
std::string entered;                                    // the code to join, once there is one
int enteredNumber = 0;

std::string Base64(const std::string& s)
{
    static const char kLetters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (size_t i = 0; i < s.size(); i += 3)
    {
        uint32_t v = 0;
        for (size_t k = 0; k < 3; k++) v = v << 8 | (i + k < s.size() ? (uint8_t)s[i + k] : 0);
        for (size_t k = 0; k < 4; k++) out += i + k > s.size() ? '=' : kLetters[v >> (18 - 6 * k) & 63];
    }
    return out;
}

std::string Why(const std::string& why)
{
    if (why == "no-room") return "There is no room with this code.";
    if (why == "full") return "This room is full.";
    if (why == "closed" || why == "host-closed" || why == "host-left" || why == "expired") return "This room is closed.";
    if (why == "update") return "This version is too old. Update the game.";
    if (why == "busy" || why == "limit" || why == "capacity") return "The room service is busy. Try again in a minute.";
    return "The room service can't open a room now.";
}

class Online : public Carrier
{
public:
    Online(const Setup& s, uint32_t mark) : setup(s)
    {
        service = s.service.empty() ? kService : s.service;
        char text[24];
        snprintf(text, sizeof text, "NV1 %08X", mark);
        about = Base64(text);
    }

    ~Online() override
    {
        const std::lock_guard<std::mutex> hold(lock);
        for (auto& c : ways) nr_pc_close(c.second.pc);
        CloseService();
        Show(OnlineView::Off, "");
    }

    bool Open(bool asHost, int players) override
    {
        const std::lock_guard<std::mutex> hold(lock);
        if (!nr_available())
        {
            fprintf(stderr, "online: error: this program was built without it\n");
            return false;
        }
        host = asHost;
        most = std::clamp(players, 2, 8);
        if (host)
        {
            Show(OnlineView::Opening, "");
            CallService(std::string("/v1/host?game=") + kGame + "&proto=" + kProto);
            if (!socket) Fail(kNoService);
        }
        else
        {
            const std::lock_guard<std::mutex> see(viewLock);
            enteredSeen = enteredNumber;                // (one from before doesn't count)
            view.phase = OnlineView::AskCode;
            view.trouble.clear();
        }
        return true;
    }

    void Send(uint64_t to, const std::vector<uint8_t>& data) override
    {
        const std::lock_guard<std::mutex> hold(lock);
        const auto c = ways.find(to);
        if (c != ways.end() && c->second.up) nr_pc_send(c->second.pc, PlayChannel, data.data(), (int)data.size());
    }

    void SendAll(const std::vector<uint8_t>& data) override
    {
        const std::lock_guard<std::mutex> hold(lock);
        for (auto& c : ways)
            if (c.second.up) nr_pc_send(c.second.pc, PlayChannel, data.data(), (int)data.size());
    }

    void Players(int count, bool open) override
    {
        const std::lock_guard<std::mutex> hold(lock);
        inRoom = count, roomOpen = open;
        TellRoom();
    }

    void Wait(int ms, const Take& take) override
    {
        const intptr_t wake = nr_wake_socket();
        if (wake >= 0)
        {
            fd_set f;
            FD_ZERO(&f);
#ifdef _WIN32
            FD_SET((SOCKET)wake, &f);
#else
            FD_SET((int)wake, &f);
#endif
            timeval wait{0, ms * 1000};
            select((int)wake + 1, &f, nullptr, nullptr, &wait);
            nr_wake_drain();
        }
        else std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        const std::lock_guard<std::mutex> hold(lock);
        for (NrEvent e{}; nr_next(&e); e = NrEvent())
        {
            OnEvent(e, take);
            free(e.text);
            free(e.data);
        }
        Tick(Now());
    }

    std::vector<uint64_t> Gone() override
    {
        const std::lock_guard<std::mutex> hold(lock);
        return std::exchange(gone, {});
    }

private:
    struct Way                                          // to another player
    {
        int pc = 0, seat = 0, go = 1;                   // go: which try to connect this is; who joins counts
        bool up = false, channel[2] = {false, false};
        double since = 0;
    };

    std::mutex lock;
    Setup setup;
    std::string service, about;
    bool host = false, failed = false;
    int most = 2, inRoom = 1;
    bool roomOpen = true;
    int socket = 0;                                     // the service's
    bool socketOpen = false, created = false, relay = false;
    double socketAt = 0, lostAt = 0, retryAt = 0;
    std::string code, token;
    int enteredSeen = 0;
    std::vector<NrIce> ice;
    std::map<uint64_t, Way> ways;
    uint64_t lastAddress = 0;
    double joinedAt = 0;                                // (joining: when the seat was taken)
    std::vector<uint64_t> gone;

    void Show(OnlineView::Phase phase, const std::string& trouble)
    {
        const std::lock_guard<std::mutex> see(viewLock);
        view.phase = phase;
        view.trouble = trouble;
        view.host = host;
        view.code = phase == OnlineView::Off || !host ? std::string() : code;
    }

    // ---- the service
    void Say(const std::string& message) { if (socket) nr_ws_send(socket, message.c_str()); }
    void CallService(const std::string& path)
    {
        CloseService();
        socketAt = Now();
        socket = nr_ws_open((service + path).c_str());
    }
    void CloseService()
    {
        if (socket)
        {
            if (host && created && socketOpen) Say("{\"t\":\"close\"}");
            nr_ws_close(socket);
        }
        socket = 0;
        socketOpen = false;
    }
    void TellRoom()
    {
        if (!host || !created || !socketOpen) return;
        Say("{\"t\":\"info\",\"players\":" + std::to_string(std::clamp(inRoom, 1, 8)) + ",\"open\":" + (roomOpen ? "true" : "false") +
            ",\"info\":" + json::Quote(about) + "}");
    }
    void TakeIce(const json::Value& m)
    {
        ice.clear();
        for (const json::Value& s : m["ice"].items)
            for (const json::Value& u : s["urls"].items)
            {
                const std::string &url = u.text, &user = s["username"].text, &pass = s["credential"].text;
                NrIce one{};
                if ((url.rfind("stun:", 0) && url.rfind("turn:", 0)) || ice.size() >= 8 || url.size() >= sizeof one.url ||
                    user.size() >= sizeof one.user || pass.size() >= sizeof one.pass)
                    continue;
                snprintf(one.url, sizeof one.url, "%s", url.c_str());
                snprintf(one.user, sizeof one.user, "%s", user.c_str());
                snprintf(one.pass, sizeof one.pass, "%s", pass.c_str());
                ice.push_back(one);
            }
        relay = m["relay"].yes;
    }

    // Hosting: that's the end of it. Joining: the code can be entered again.
    void Fail(const std::string& why)
    {
        fprintf(stderr, "online: stopped: %s\n", why.c_str());
        while (!ways.empty()) Drop(ways.begin()->first);
        CloseService();
        created = false;
        failed = host;
        Show(host ? OnlineView::Failed : OnlineView::AskCode, why);
    }

    void FromService(const std::string& text)
    {
        const json::Value m = json::Parse(text);
        const std::string& t = m["t"].text;
        if (t == "hello" && host)
            Say("{\"t\":\"create\",\"scene\":0,\"max\":" + std::to_string(most) + ",\"name\":\"Player\",\"public\":false,\"info\":" + json::Quote(about) + "}");
        else if (t == "created" && host)
        {
            code = m["code"].text, token = m["token"].text;
            TakeIce(m);
            fprintf(stderr, "online: room %.2s**** open (%.0f ms); relay %s\n", code.c_str(), 1000 * (Now() - socketAt), relay ? "ready" : "not available");
            if (!relay && !setup.direct) return Fail(kNoRelay);
            created = true;
            Show(OnlineView::Waiting, "");
            TellRoom();
        }
        else if (t == "resumed" && host)
        {
            fprintf(stderr, "online: back on the room service\n");
            lostAt = 0;
            TellRoom();
        }
        else if (t == "left" && host)
        {
            for (auto& c : ways)
                if (c.second.seat == m["id"].Int() && !c.second.up) { Drop(c.first); break; }       // (they gave up)
        }
        else if (t == "signal") OnSignal(m);
        else if (t == "room" && !host)
        {
            if (!ways.empty()) return;
            if (m["info"].text != about) return Fail("That room has another game or version.");
            if (m["open"].type == json::Value::Bool && !m["open"].yes) return Fail(Why("full"));
            Say("{\"t\":\"join\"}");
        }
        else if (t == "joined" && !host)
        {
            TakeIce(m);
            if (!relay && !setup.direct) return Fail(kNoRelay);
            joinedAt = Now();
            NewWay(0);
        }
        else if (t == "error" || t == "closed")
        {
            const std::string why = m["why"].text;
            const bool playing = std::any_of(ways.begin(), ways.end(), [](const auto& c) { return c.second.up; });
            if (!playing) return Fail(Why(why));
            created = false;                            // (the game goes on; no one else can join)
            CloseService();
        }
    }

    void OnSignal(const json::Value& m)
    {
        const json::Value& data = m["data"];
        const int seat = host ? m["from"].Int() : 0, go = std::max(1, data["try"].Int());
        auto way = std::find_if(ways.begin(), ways.end(), [&](const auto& c) { return c.second.seat == seat; });
        if (!data["cand"].text.empty())
        {
            if (way != ways.end() && way->second.go == go) nr_pc_candidate(way->second.pc, data["mid"].text.c_str(), data["cand"].text.c_str());
            return;
        }
        const std::string &type = data["type"].text, &sdp = data["sdp"].text;
        if (sdp.empty()) return;
        if (host && type == "offer" && seat)
        {
            if (way != ways.end()) Drop(way->first);    // (the seat has someone new)
            if (Way* w = NewWay(seat, go)) nr_pc_remote(w->pc, "offer", sdp.c_str());
        }
        else if (!host && type == "answer" && way != ways.end() && way->second.go == go) nr_pc_remote(way->second.pc, "answer", sdp.c_str());
    }

    void ServiceLost()
    {
        socket = 0;
        socketOpen = false;
        if (failed) return;
        if (host && created)
        {
            if (!lostAt) lostAt = Now(), fprintf(stderr, "online: the room service's connection dropped: again\n");
            retryAt = Now() + 3;
        }
        else if (host || ways.empty()) Fail(kNoService);
    }

    // ---- the ways to the others
    Way* NewWay(int seat, int go = 1)
    {
        Way w;
        w.seat = seat, w.go = go;
        w.since = Now();
        w.pc = nr_pc_new(ice.data(), (int)ice.size(), !setup.direct, !host);
        if (!w.pc)
        {
            fprintf(stderr, "online: error: a connection could not be set up\n");
            if (!host) Fail(kNoWay);
            return nullptr;
        }
        if (!host) Show(OnlineView::Connecting, "");
        return &(ways[++lastAddress] = w);
    }
    // Joining: once more, with a new connection, while there is time. The host takes a new offer from the same seat in place of the old.
    bool Again()
    {
        if (host || ways.empty() || !socketOpen) return false;
        const int go = ways.begin()->second.go;
        if (go >= kMostTries || Now() - joinedAt >= kAttempt) return false;
        fprintf(stderr, "online: no connection in %.1f s, try %d\n", Now() - ways.begin()->second.since, go + 1);
        Drop(ways.begin()->first);
        NewWay(0, go + 1);
        return true;
    }
    void Drop(uint64_t address)
    {
        const auto c = ways.find(address);
        if (c == ways.end()) return;
        nr_pc_close(c->second.pc);
        if (c->second.up) gone.push_back(address);
        ways.erase(c);
    }

    void OnEvent(const NrEvent& e, const Take& take)
    {
        if (e.kind <= NR_WS_CLOSED)
        {
            if (!socket || e.id != socket) return;
            if (e.kind == NR_WS_OPEN) socketOpen = true;
            else if (e.kind == NR_WS_CLOSED) ServiceLost();
            else if (e.text) FromService(e.text);
            return;
        }
        const auto c = std::find_if(ways.begin(), ways.end(), [&](const auto& w) { return w.second.pc == e.id; });
        if (c == ways.end()) return;
        const uint64_t address = c->first;
        Way& w = c->second;
        switch (e.kind)
        {
        case NR_PC_DESC:
        case NR_PC_CAND:
            if (const char* line = e.text ? strchr(e.text, '\n') : nullptr)
            {
                const std::string head(e.text, (size_t)(line - e.text));
                std::string data = e.kind == NR_PC_DESC ? "{\"type\":" + json::Quote(head) + ",\"sdp\":" + json::Quote(line + 1) + "}"
                                                        : "{\"mid\":" + json::Quote(head) + ",\"cand\":" + json::Quote(line + 1) + "}";
                data.insert(1, "\"try\":" + std::to_string(w.go) + ",");
                Say("{\"t\":\"signal\"," + (host ? "\"to\":" + std::to_string(w.seat) + "," : std::string()) + "\"data\":" + data + "}");
            }
            break;
        case NR_PC_STATE:
            if (e.value != 4 && e.value != 5) break;    // failed, closed
            fprintf(stderr, "online: a connection %s\n", e.value == 5 ? "closed" : w.up ? "failed" : "could not be made");
            if (host || w.up) Drop(address);
            else if (!Again()) Fail(kNoWay);
            break;
        case NR_CH_OPEN:
        {
            w.channel[e.value & 1] = true;
            if (!w.channel[0] || !w.channel[1] || w.up) break;
            w.up = true;
            char route[16];
            int trip = -1;
            nr_pc_route(w.pc, route, sizeof route, &trip);
            fprintf(stderr, "online: connected in %.0f ms (%s)\n", 1000 * (Now() - w.since), strcmp(route, "relay") ? "directly" : "through the relay");
            if (!host)
            {
                CloseService();                         // (its part is done)
                Show(OnlineView::Linked, "");
            }
            break;
        }
        case NR_CH_CLOSED: Drop(address); break;
        case NR_CH_MSG:
            if (e.value == PlayChannel && e.data && e.len > 0) take(address, e.data, (size_t)e.len);
            break;
        }
    }

    void Tick(double now)
    {
        if (failed) return;
        for (auto c = ways.begin(); c != ways.end();)
        {
            const auto one = c++;
            if (one->second.up) continue;
            if (!host && now - one->second.since >= kTries[std::min(one->second.go, kMostTries) - 1] && Again()) break;
            if (now - (host ? one->second.since : joinedAt) < kAttempt) continue;
            fprintf(stderr, "online: a connection could not be made in %.0f s\n", kAttempt);
            if (!host) return Fail(kNoWay);
            Drop(one->first);
        }
        if (host)
        {
            if (!created && socket && now - socketAt > kAnswer) return Fail(kNoService);
            if (created && !socket && now >= retryAt)   // back to the room, with its token
            {
                if (now - lostAt > kRoomWaits)
                {
                    created = false;
                    if (ways.empty()) Fail(kNoService);
                    return;
                }
                retryAt = now + 5;
                CallService("/v1/host/" + code + "?token=" + token + "&proto=" + kProto);
            }
            return;
        }
        if (socket && ways.empty() && now - socketAt > kAnswer) return Fail(kNoService);
        std::string wanted;
        {
            const std::lock_guard<std::mutex> see(viewLock);
            if (enteredNumber != enteredSeen) enteredSeen = enteredNumber, wanted = entered;
        }
        if (wanted.empty() || !ways.empty()) return;
        code = wanted;
        fprintf(stderr, "online: looking for room %.2s****\n", code.c_str());
        Show(OnlineView::Connecting, "");
        CallService("/v1/join/" + code + "?proto=" + kProto);
        if (!socket) Fail(kNoService);
    }
};
}

std::unique_ptr<Carrier> MakeOnline(const Setup& setup, uint32_t mark) { return std::make_unique<Online>(setup, mark); }

OnlineView OnlineNow()
{
    const std::lock_guard<std::mutex> see(viewLock);
    return view;
}

std::string CleanCode(const std::string& typed)
{
    std::string out;
    for (char c : typed)
    {
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c && strchr(kCodeLetters, c) && out.size() < kCodeLength) out += c;
    }
    return out;
}

bool EnterCode(const std::string& typed)
{
    const std::string clean = CleanCode(typed);
    if (clean.size() != kCodeLength) return false;
    const std::lock_guard<std::mutex> see(viewLock);
    entered = clean;
    enteredNumber++;
    return true;
}
}
