// The link to other consoles (link.h).
//
// A datagram: "NV", the protocol's version, its kind, the game program's checksum, its number, when it was sent, and when the last
// one that came from there was sent with how long that is ago (for the round trip); then what belongs to the kind.
//   Scan     anyone there?
//   Here     a host's answer: its session, and what the game tells about it
//   Join     to a host: its session, and a number of one's own (sent until there is an answer)
//   Wait     the host has it, and measures the way
//   Welcome  the way in: Frames::WriteWelcome
//   No       the host doesn't take anyone else
//   Play     Frames::Write, how early the other's packets are here, and a checksum of the game's state after a set
//   Bye
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "link.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <random>
#include <thread>
#include <utility>

#include "carrier.h"
#include "netrelay.h"

namespace together
{
namespace
{
constexpr uint8_t kVersion = 1;
constexpr double kFrame = 1 / 59.83;
constexpr double kSilent = 6;                           // seconds without a word: they are gone
constexpr double kStuck = 25;                           // seconds without a set, though they are there
constexpr double kStale = 3;                            // a host that has not answered for so long is off the list
constexpr double kJoinTime = 6;                         // for an answer to Join
constexpr double kAgain = 0.020;                        // what is not confirmed is sent again after so long
constexpr double kAlive = 0.100;
constexpr double kPatience = 0.012;                     // how long a frame waits for the others' packets
constexpr int kSamples = 5;                             // of the round trip, before the delay is chosen
constexpr double kReport = 30;

enum Kind : uint8_t { Scan, Here, Join, Hold, Welcome, No, Play, Bye };
enum class State { Off, Hosting, Looking, Joining, Joined, Failed };

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
uint32_t Stamp(double now) { const uint32_t t = (uint32_t)(uint64_t)(now * 10000); return t ? t : 1; }         // 0.1 ms

struct Peer
{
    uint64_t address = 0;
    uint32_t nonce = 0;
    int console = 0;                                    // 0 with the host: not in yet
    double heard = 0, wrote = 0, asked = 0;
    uint32_t sent = 0;                                  // datagrams
    uint32_t stamp = 0;                                 // the last one's from there ...
    double stampAt = 0;                                 // ... and when it came
    uint32_t newest = 0, came = 0, expected = 0;        // for the loss
    double trip = 0, swing = 0;                         // of the round trip, seconds: about, and how much it varies
    int samples = 0;
    double slack = 0;                                   // how early this side's packets are there
    std::vector<uint8_t> welcome;
};
struct HostSeen
{
    uint64_t address = 0;
    uint32_t session = 0;
    double seen = 0;
    int size = 0;
    uint8_t info[kInfo] = {};
};
struct LateOne
{
    double at;
    uint64_t to;
    std::vector<uint8_t> data;
};

struct Shared
{
    std::mutex lock;                                    // for all of it
    std::condition_variable news;
    std::thread thread;
    bool stop = false;
    Setup setup;
    Way way = Way::Local;
    State state = State::Off;
    std::unique_ptr<Carrier> carrier;
    std::vector<std::unique_ptr<Carrier>> old;          // closed by the thread
    std::mt19937 dice{std::random_device{}()};
    uint32_t mark = 0;                                  // the program and which of its games
    uint32_t session = 0;
    bool entry = false;
    int most = 1;
    int infoSize = 0;
    uint8_t info[kInfo] = {};
    std::vector<Peer> peers;                            // the host's; of who joined: the host
    HostSeen hosts[kHosts];
    double scanned = 0, joinSince = 0;
    int joinResult = 0;
    std::unique_ptr<Frames> frames = std::make_unique<Frames>();
    bool given = false;
    double waitSince = 0;
    double slack = 0;                                   // how early the others' packets are here
    bool slackKnown = false;
    // The game's state after each set, to see whether all have the same.
    struct { uint32_t set = 0xFFFFFFFF, sum = 0; } checks[64];
    uint32_t differing = 0;
    std::multimap<double, std::pair<uint64_t, std::vector<uint8_t>>> late;
    // for the log
    double reported = 0;
    uint32_t steps = 0, stalls = 0;
    double stalled = 0, worst = 0;
    double waited = 0;                                  // since the program last asked
};
Shared& g = *new Shared;                                // (never destroyed: the thread may still run at the end)

// ---- sending (all of what follows: under the lock)
void Post(uint64_t to, std::vector<uint8_t> data)
{
    if (!g.carrier) return;
    if (g.setup.lossPercent > 0 && (int)(g.dice() % 100) < g.setup.lossPercent) return;
    if (g.setup.lagMs > 0 || g.setup.jitterMs > 0)
    {
        const double lag = (g.setup.lagMs + (g.setup.jitterMs ? (double)(g.dice() % 1000) / 1000 * g.setup.jitterMs : 0)) / 1000;
        g.late.emplace(Now() + lag, std::make_pair(to, std::move(data)));
        return;
    }
    if (to) g.carrier->Send(to, data);
    else g.carrier->SendAll(data);
}

std::vector<uint8_t> Head(Kind kind, Peer* peer)
{
    std::vector<uint8_t> out;
    Writer w{out};
    const double now = Now();
    w.Put('N', 1), w.Put('V', 1), w.Put(kVersion, 1), w.Put(kind, 1), w.Put(g.mark, 4);
    w.Put(peer ? ++peer->sent : 0, 4);
    w.Put(Stamp(now), 4);
    const double held = peer ? (now - peer->stampAt) * 10000 : 0;
    const bool answers = peer && peer->stamp && held < 60000;
    w.Put(answers ? peer->stamp : 0, 4), w.Put(answers ? (uint32_t)held : 0, 2);
    if (peer) peer->wrote = now;
    return out;
}

void SendPlay(Peer& p)
{
    std::vector<uint8_t> d = Head(Play, &p);
    Writer w{d};
    w.Put(g.session, 4), w.Put(p.nonce, 4);
    w.Put((uint16_t)(int16_t)std::clamp(g.slack * 10000, -30000.0, 30000.0), 2);
    const uint32_t set = g.frames->Taken() - 1;
    const auto& check = g.checks[set % 64];
    w.Put(check.set == set ? set : 0xFFFFFFFF, 4), w.Put(check.sum, 4);
    g.frames->Write(p.console, d);
    Post(p.address, std::move(d));
}

void SendHere(uint64_t to, Peer* p)
{
    std::vector<uint8_t> d = Head(Here, p);
    Writer w{d};
    w.Put(g.session, 4), w.Put((uint32_t)g.infoSize, 1), w.Put(g.info, (size_t)g.infoSize);
    Post(to, std::move(d));
}

void SendJoin(Peer& p)
{
    std::vector<uint8_t> d = Head(Join, &p);
    Writer w{d};
    w.Put(g.session, 4), w.Put(p.nonce, 4);
    Post(p.address, std::move(d));
    p.asked = Now();
}

void SendShort(Kind kind, Peer& p)
{
    std::vector<uint8_t> d = Head(kind, &p);
    Writer w{d};
    w.Put(g.session, 4), w.Put(p.nonce, 4);
    Post(p.address, std::move(d));
}

int Joined()
{
    int count = 0;
    for (const Peer& p : g.peers) count += p.console > 0 || g.state == State::Joined;
    return count;
}

// How many frames of delay hide the way to that console: half the round trip, what it varies by, and a frame.
int DelayFor(double way) { return std::clamp((int)std::ceil((way + 0.004) / kFrame) + 1, 2, kMostDelay); }
double OneWay(const Peer& p) { return p.trip / 2 + 2 * p.swing; }
int WantedDelay(const Peer* one)
{
    // Two that both joined are as far from each other as both are from the host.
    double first = 0, second = 0;
    for (const Peer& p : g.peers)
    {
        if (!p.console && &p != one) continue;
        const double way = OneWay(p);
        if (way > first) second = first, first = way;
        else second = std::max(second, way);
    }
    return DelayFor(first + second);
}

void PlayersChanged() { if (g.carrier) g.carrier->Players(1 + Joined(), g.entry && Joined() < g.most); }

void Lose(size_t i, const char* why)
{
    Peer& p = g.peers[i];
    if (g.state == State::Hosting)
    {
        if (p.console)
        {
            fprintf(stderr, "link: player %d is gone (%s)\n", p.console + 1, why);
            g.frames->Drop(p.console);
        }
        g.peers.erase(g.peers.begin() + (ptrdiff_t)i);
        PlayersChanged();
    }
    else
    {
        fprintf(stderr, "link: the other player is gone (%s)\n", why);
        g.state = State::Failed;
    }
    g.news.notify_all();
}

// ---- receiving
void MeasureTrip(Peer& p, uint32_t echo, uint32_t held, double now)
{
    if (!echo) return;
    const double trip = (int32_t)(Stamp(now) - echo - held) / 10000.0;
    if (trip < -0.001 || trip > 10) return;
    const double t = std::max(trip, 0.0);
    if (p.samples++ == 0) p.trip = t, p.swing = t / 8;
    else
    {
        p.swing += (std::fabs(t - p.trip) - p.swing) / 8;
        p.trip += (t - p.trip) / 8;
    }
}

void OnPlay(Peer& p, Reader& in, double now)
{
    const double slack = (int16_t)in.Get(2) / 10000.0;
    const uint32_t set = in.Get(4), sum = in.Get(4);
    if (!in.good || !g.frames->Read(g.state == State::Hosting ? p.console : 0, in, now)) return;
    p.slack = slack;
    const auto& mine = g.checks[set % 64];
    if (set != 0xFFFFFFFF && mine.set == set && mine.sum != sum && mine.sum && sum && g.differing++ < 5)
        fprintf(stderr, "link: error: the games are not the same after set %u (%08X here, %08X there)\n", set, mine.sum, sum);
    g.news.notify_all();
}

void HostReceive(uint64_t from, Kind kind, uint32_t number, uint32_t stamp, uint32_t echo, uint32_t held, Reader& in, double now)
{
    if (kind == Scan)
    {
        if (g.entry && Joined() < g.most) SendHere(from, nullptr);
        return;
    }
    const uint32_t session = in.Get(4), nonce = in.Get(4);
    if (!in.good || session != g.session) return;
    size_t i = 0;
    while (i < g.peers.size() && (g.peers[i].address != from || g.peers[i].nonce != nonce)) i++;
    if (i == g.peers.size())
    {
        if (kind != Join) return;
        Peer p;
        p.address = from, p.nonce = nonce;
        if (!g.entry || (int)g.peers.size() >= g.most) { SendShort(No, p); return; }
        g.peers.push_back(p);
    }
    Peer& p = g.peers[i];
    p.heard = now, p.stamp = stamp, p.stampAt = now;
    if (number > p.newest) p.expected += p.newest ? number - p.newest : 1, p.newest = number;
    p.came++;
    MeasureTrip(p, echo, held, now);
    switch (kind)
    {
    case Join:
        if (!p.console && p.samples >= kSamples)
        {
            const int console = g.entry ? g.frames->Admit(WantedDelay(&p)) : 0;
            if (console)
            {
                p.console = console;
                g.frames->WriteWelcome(console, p.welcome);
                fprintf(stderr, "link: player %d joined, round trip %.1f ms (+-%.1f), delay %d frames\n", console + 1, p.trip * 1000,
                        p.swing * 1000, g.frames->Delay());
                PlayersChanged();
            }
        }
        if (p.console)
        {
            std::vector<uint8_t> d = Head(Welcome, &p);
            Writer w{d};
            w.Put(g.session, 4), w.Put(p.nonce, 4), w.Put(p.welcome.data(), p.welcome.size());
            Post(p.address, std::move(d));
        }
        else SendShort(g.entry ? Hold : No, p);
        break;
    case Play:
        if (p.console) OnPlay(p, in, now);
        break;
    case Bye: Lose(i, "left"); break;
    default: break;
    }
}

void OtherReceive(uint64_t from, Kind kind, uint32_t number, uint32_t stamp, uint32_t echo, uint32_t held, Reader& in, double now)
{
    if (kind == Here)
    {
        const uint32_t session = in.Get(4), size = in.Get(1);
        const uint8_t* info = in.Take(size);
        if (!info || size > kInfo || g.state != State::Looking) return;
        HostSeen* place = nullptr;
        for (HostSeen& h : g.hosts)
            if (h.seen && h.session == session) place = &h;     // (the same by another way in: the first one stays)
        for (HostSeen& h : g.hosts)
            if (!place && !h.seen) place = &h;
        if (!place) return;
        if (!place->seen) place->address = from, place->session = session, fprintf(stderr, "link: found a game\n");
        if (place->address != from) return;
        place->seen = now;
        place->size = (int)size;
        memcpy(place->info, info, size);
        return;
    }
    if (g.peers.empty() || g.peers[0].address != from) return;
    Peer& p = g.peers[0];
    const uint32_t session = in.Get(4), nonce = in.Get(4);
    if (!in.good || session != g.session || nonce != p.nonce) return;
    p.heard = now, p.stamp = stamp, p.stampAt = now;
    if (number > p.newest) p.expected += p.newest ? number - p.newest : 1, p.newest = number;
    p.came++;
    MeasureTrip(p, echo, held, now);
    switch (kind)
    {
    case Hold:
        if (g.state == State::Joining) SendJoin(p);
        break;
    case Welcome:
        if (g.state != State::Joining) break;
        if (!g.frames->Join(in)) break;
        g.state = State::Joined;
        g.given = false;
        g.joinResult = 1;
        fprintf(stderr, "link: joined as player %d, round trip %.1f ms (+-%.1f), delay %d frames\n", g.frames->Me() + 1, p.trip * 1000,
                p.swing * 1000, g.frames->Delay());
        break;
    case No:
        if (g.state == State::Joining) g.joinResult = -1;
        break;
    case Play:
        if (g.state == State::Joined) OnPlay(p, in, now);
        break;
    case Bye:
        if (g.state == State::Joined) Lose(0, "left");
        else if (g.state == State::Joining) g.joinResult = -1;
        break;
    default: break;
    }
}

void Receive(uint64_t from, const uint8_t* data, size_t size)
{
    const double now = Now();
    Reader in{data, size};
    const uint32_t mark = in.Get(2), version = in.Get(1), kind = in.Get(1), program = in.Get(4);
    const uint32_t number = in.Get(4), stamp = in.Get(4), echo = in.Get(4), held = in.Get(2);
    if (!in.good || mark != ('N' | 'V' << 8) || version != kVersion || program != g.mark || kind > Bye) return;
    if (g.state == State::Hosting) HostReceive(from, (Kind)kind, number, stamp, echo, held, in, now);
    else if (g.state != State::Off) OtherReceive(from, (Kind)kind, number, stamp, echo, held, in, now);
}

// ---- the thread
std::string Describe(bool reset)
{
    if (g.state != State::Hosting && g.state != State::Joined) return {};
    if (!Joined()) return {};
    char text[400];
    double trip = 0, swing = 0;
    uint32_t came = 0, expected = 0;
    for (Peer& p : g.peers)
    {
        trip = std::max(trip, p.trip), swing = std::max(swing, p.swing);
        came += p.came, expected += p.expected;
        if (reset) p.came = p.expected = 0;
    }
    snprintf(text, sizeof text, "%d players, round trip %.1f ms (+-%.1f), delay %d frames, %.1f%% lost, packets %.1f ms early here and %.1f there; "
             "%u frames, %u waited for the others (%.0f ms in all, %.0f at most)%s", g.state == State::Joined ? __builtin_popcount((unsigned)g.frames->Consoles()) : 1 + Joined(), trip * 1000,
             swing * 1000, g.frames->Delay(), expected > came ? 100.0 * (expected - came) / expected : 0.0, g.slack * 1000,
             g.peers.empty() ? 0 : g.peers[0].slack * 1000, g.steps, g.stalls, g.stalled * 1000, g.worst * 1000, g.differing ? "; error: the games are not the same" : "");
    if (reset) g.steps = g.stalls = 0, g.stalled = g.worst = 0;
    return text;
}

void Tick(double now)
{
    while (!g.late.empty() && g.late.begin()->first <= now)
    {
        auto one = std::move(g.late.begin()->second);
        g.late.erase(g.late.begin());
        if (!g.carrier) continue;
        if (one.first) g.carrier->Send(one.first, one.second);
        else g.carrier->SendAll(one.second);
    }
    switch (g.state)
    {
    case State::Looking:
        if (now - g.scanned > 0.5) g.scanned = now, Post(0, Head(Scan, nullptr));
        for (HostSeen& h : g.hosts)
            if (h.seen && now - h.seen > kStale) h = HostSeen();
        break;
    case State::Joining:
        if (g.joinResult) break;
        if (now - g.joinSince > kJoinTime) g.joinResult = -1;
        else if (now - g.peers[0].asked > 0.05) SendJoin(g.peers[0]);
        break;
    case State::Hosting:
    case State::Joined:
        for (size_t i = g.peers.size(); i-- > 0;)
        {
            Peer& p = g.peers[i];
            const bool in = p.console || g.state == State::Joined;
            if (now - p.heard > (in ? kSilent : 2)) { Lose(i, "nothing heard from there"); continue; }
            if (in && now - p.wrote > (g.frames->Owes(p.console) ? kAgain : kAlive)) SendPlay(p);
        }
        if (Joined() && now - g.reported > kReport)
        {
            if (g.reported) fprintf(stderr, "link: %s\n", Describe(true).c_str());
            g.reported = now;
        }
        break;
    default: break;
    }
}

void Run()
{
    for (;;)
    {
        std::vector<std::unique_ptr<Carrier>> closing;
        std::vector<std::pair<uint64_t, std::vector<uint8_t>>> got;
        Carrier* c = nullptr;
        {
            std::lock_guard<std::mutex> hold(g.lock);
            if (g.stop) return;
            closing.swap(g.old);
            c = g.carrier.get();                        // (only this thread destroys one)
        }
        closing.clear();
        const auto take = [&](uint64_t from, const uint8_t* data, size_t size) { got.emplace_back(from, std::vector<uint8_t>(data, data + size)); };
        if (c) c->Wait(g.setup.lagMs || g.setup.jitterMs ? 1 : 4, take);
        else std::this_thread::sleep_for(std::chrono::milliseconds(10));
        const std::vector<uint64_t> lost = c ? c->Gone() : std::vector<uint64_t>();
        std::lock_guard<std::mutex> hold(g.lock);
        if (g.carrier.get() == c)
        {
            for (const auto& d : got) Receive(d.first, d.second.data(), d.second.size());
            for (const uint64_t address : lost)
                for (size_t i = g.peers.size(); i-- > 0;)
                    if (g.peers[i].address == address) Lose(i, "the connection closed");
        }
        Tick(Now());
    }
}

void Close()
{
    if (g.state == State::Hosting || g.state == State::Joined || g.state == State::Joining)
        for (Peer& p : g.peers)
            for (int i = 0; i < 3; i++) SendShort(Bye, p);
    if (const std::string line = Describe(true); !line.empty()) fprintf(stderr, "link: closed: %s\n", line.c_str());
    // (what a test sends late still goes, but for these)
    for (auto& one : g.late)
        if (g.carrier && one.second.first) g.carrier->Send(one.second.first, one.second.second);
    g.late.clear();
    if (g.carrier) g.old.push_back(std::move(g.carrier));
    g.peers.clear();
    for (HostSeen& h : g.hosts) h = HostSeen();
    g.state = State::Off;
    g.given = g.entry = g.slackKnown = false;
    g.slack = g.reported = g.waitSince = 0;
    g.joinResult = 0;
    g.differing = 0;
    for (auto& c : g.checks) c.set = 0xFFFFFFFF;
    g.news.notify_all();
}

bool OpenCarrier(bool host, uint32_t game)
{
    Close();
    g.mark = g.setup.program ^ game * 0x9E3779B1u;
    g.carrier = g.way == Way::Online ? MakeOnline(g.setup, g.mark) : MakeLan(g.setup.loopback, g.setup.port);
    if (g.carrier && g.carrier->Open(host, 1 + g.most))
    {
        if (!g.thread.joinable()) g.thread = std::thread(Run);
        return true;
    }
    fprintf(stderr, "link: error: the network could not be used\n");
    g.carrier.reset();
    return false;
}
}

void Begin(const Setup& setup)
{
    std::lock_guard<std::mutex> hold(g.lock);
    g.setup = setup;
}

void Finish()
{
    {
        std::lock_guard<std::mutex> hold(g.lock);
        Close();
        g.stop = true;
    }
    if (g.thread.joinable()) g.thread.join();
    g.old.clear();
    nr_shutdown();
}

void SetWay(Way way)
{
    std::lock_guard<std::mutex> hold(g.lock);
    g.way = way;
}

Way GetWay()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return g.way;
}

bool Host(uint32_t game, const void* info, int size, int most)
{
    std::lock_guard<std::mutex> hold(g.lock);
    g.most = std::clamp(most, 1, kConsoles - 1);
    if (!OpenCarrier(true, game)) return false;
    g.session = (uint32_t)g.dice() | 1;
    g.infoSize = std::clamp(size, 0, kInfo);
    memcpy(g.info, info, (size_t)g.infoSize);
    g.frames->Host();
    g.entry = true;
    g.state = State::Hosting;
    fprintf(stderr, "link: waiting for %s\n", g.most > 1 ? "other players" : "another player");
    PlayersChanged();
    return true;
}

bool Look(uint32_t game)
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (!OpenCarrier(false, game)) return false;
    g.scanned = 0;
    g.state = State::Looking;
    fprintf(stderr, "link: looking for a game\n");
    return true;
}

void Hosts(Found (&found)[kHosts])
{
    std::lock_guard<std::mutex> hold(g.lock);
    for (int i = 0; i < kHosts; i++)
    {
        const HostSeen& h = g.hosts[i];
        found[i] = Found();
        if (!h.seen) continue;
        found[i].there = true;
        memcpy(found[i].id, &h.session, 4);
        found[i].id[4] = 'P', found[i].id[5] = 'C';
        found[i].size = h.size;
        memcpy(found[i].info, h.info, sizeof h.info);
    }
}

int Connect(int which)
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (g.state == State::Looking)
    {
        if (which < 0 || which >= kHosts || !g.hosts[which].seen) return -1;
        Peer p;
        p.address = g.hosts[which].address;
        p.nonce = (uint32_t)g.dice();
        p.heard = Now();
        g.session = g.hosts[which].session;
        g.peers.assign(1, p);
        g.joinSince = Now();
        g.joinResult = 0;
        g.state = State::Joining;
        SendJoin(g.peers[0]);
        return 0;
    }
    if (g.state == State::Joined) return 1;
    if (g.state != State::Joining) return -1;
    if (g.joinResult < 0) fprintf(stderr, "link: that game could not be joined\n");
    return g.joinResult;
}

void CloseEntry()
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (g.state != State::Hosting || !g.entry) return;
    g.entry = false;
    for (size_t i = g.peers.size(); i-- > 0;)
        if (!g.peers[i].console) SendShort(No, g.peers[i]), g.peers.erase(g.peers.begin() + (ptrdiff_t)i);
    // The way is known better by now.
    g.frames->SetDelay(WantedDelay(nullptr));
    fprintf(stderr, "link: the game begins: %s\n", Describe(false).c_str());
    PlayersChanged();
}

int Step(const uint8_t* packet, uint8_t (*packets)[kPacket], uint32_t check)
{
    std::unique_lock<std::mutex> hold(g.lock);
    if (g.state != State::Hosting && g.state != State::Joined) return 0;
    if (!g.given)
    {
        const uint32_t set = g.frames->Taken() - 1;
        g.checks[set % 64] = {set, check};
        g.frames->Give(packet);
        g.given = true;
        for (Peer& p : g.peers)
            if (p.console || g.state == State::Joined) SendPlay(p);
    }
    const double began = Now();
    const auto until = std::chrono::steady_clock::now() + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(kPatience));
    int mask = 0;
    double slack = -1;
    bool waited = false;
    for (;;)
    {
        mask = g.frames->Take(packets, Now(), slack);
        if (mask || g.state == State::Failed || g.state == State::Off) break;
        waited = true;
        if (g.news.wait_until(hold, until) == std::cv_status::timeout && !(mask = g.frames->Take(packets, Now(), slack))) break;
        if (mask) break;
    }
    const double took = Now() - began;
    if (waited)
    {
        if (!g.waitSince) g.waitSince = began, g.stalls++;
        g.stalled += took;
        g.waited += took;
    }
    if (!mask)
    {
        if (g.waitSince && Now() - g.waitSince > kStuck && g.state != State::Off && !g.peers.empty()) Lose(0, "their game stopped");
        return 0;
    }
    if (g.waitSince) g.worst = std::max(g.worst, Now() - g.waitSince), slack = -(Now() - g.waitSince), g.waitSince = 0;
    g.given = false;
    g.steps++;
    if (slack != -1)
    {
        const double s = std::clamp(slack, -0.05, 0.3);
        if (!g.slackKnown) g.slack = s, g.slackKnown = true;
        else g.slack += (s - g.slack) / (s < g.slack ? 8 : 32);
    }
    return mask;
}

void End()
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (g.state != State::Off) Close();
}

int Me()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return g.state == State::Joined ? g.frames->Me() : 0;
}

bool Failed()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return g.state == State::Failed || g.state == State::Off;
}

int Quality()
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (g.state != State::Hosting && g.state != State::Joined) return 0;
    double trip = 0;
    for (const Peer& p : g.peers) trip = std::max(trip, p.trip);
    return trip < 0.080 ? 3 : trip < 0.160 ? 2 : 1;
}

bool Open()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return g.state != State::Off && g.state != State::Failed;
}

bool Together()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return (g.state == State::Hosting && Joined()) || g.state == State::Joined;
}

double Later()
{
    std::lock_guard<std::mutex> hold(g.lock);
    if (!g.slackKnown) return 0;
    double behind = 0;
    for (const Peer& p : g.peers) behind = std::max(behind, p.slack - g.slack);
    return behind < 0.002 ? 0 : std::min(behind * 0.02, 0.0004);
}

double Waited()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return std::exchange(g.waited, 0.0);
}

std::string Line()
{
    std::lock_guard<std::mutex> hold(g.lock);
    return Describe(false);
}
}
