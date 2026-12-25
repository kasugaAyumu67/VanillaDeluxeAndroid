// Plays the exchange of frames.h between made-up consoles over a made-up network, in made-up time.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "frames.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <random>

using namespace together;

struct Way
{
    double lag, jitter, loss;
};

static bool Run(int consoles, Way way, int delay, uint32_t seed, bool drops)
{
    struct Datagram { int from, to; std::vector<uint8_t> data; };
    struct Console
    {
        std::unique_ptr<Frames> f = std::make_unique<Frames>();
        bool there = false, joined = false, given = false, asked = false;
        double turn = 0;
        long steps = 0, waits = 0;
        std::vector<uint8_t> welcome;
        std::map<uint32_t, std::vector<uint8_t>> sets;          // what it got: its number of steps since the host's start
    };
    std::mt19937 dice(seed);
    auto chance = [&] { return (dice() & 0xFFFF) / 65536.0; };
    std::multimap<double, Datagram> air;
    Console c[kConsoles];
    c[0].f->Host();
    c[0].there = c[0].joined = true;
    for (int i = 1; i < consoles; i++) c[i].there = true, c[i].turn = 0.3 * i + chance() / 60;
    double now = 0;
    auto post = [&](int from, int to) {
        Datagram d{from, to, {}};
        c[from].f->Write(from ? 0 : to, d.data);
        if (chance() < way.loss) return;
        air.emplace(now + way.lag + way.jitter * chance(), std::move(d));
    };
    int problems = 0;
    long compared = 0;
    for (long tick = 0; tick < 60000; tick++, now += 0.0005)
    {
        while (!air.empty() && air.begin()->first <= now)
        {
            const Datagram d = air.begin()->second;
            air.erase(air.begin());
            if (!c[d.to].joined || !c[d.to].there) continue;
            Reader in{d.data.data(), d.data.size()};
            if (!c[d.to].f->Read(d.from, in, now) && problems++ < 5) printf("  a datagram from %d to %d made no sense\n", d.from, d.to);
        }
        for (int i = 0; i < consoles; i++)
        {
            Console& k = c[i];
            if (!k.there || now < k.turn) continue;
            if (!k.joined)
            {
                if (!k.asked)
                {
                    const int number = c[0].f->Admit(delay);
                    if (!number) { k.turn += 0.03; continue; }
                    if (number != i && problems++ < 5) printf("  console %d got number %d\n", i, number);
                    c[0].f->WriteWelcome(number, k.welcome);
                    k.asked = true, k.turn += 2 * way.lag;
                    continue;
                }
                Reader in{k.welcome.data(), k.welcome.size()};
                if (!k.f->Join(in)) { problems++; printf("  console %d could not join\n", i); return false; }
                k.joined = true;
            }
            if (!k.given)
            {
                uint8_t packet[kPacket] = {};
                const uint32_t n = k.f->Given();
                memcpy(packet, &n, 4), packet[4] = (uint8_t)i, packet[5 + n % 50] = (uint8_t)dice();
                k.f->Give(packet);
                k.given = true;
                for (int to = 0; to < consoles; to++)
                    if (to != i && (i == 0 ? c[to].joined && c[to].there : to == 0)) post(i, to);
            }
            uint8_t sets[kConsoles][kPacket];
            double slack;
            const uint32_t taken = k.f->Taken();
            const int mask = k.f->Take(sets, now, slack);
            if (!mask) { k.waits++; k.turn = now + 0.001; continue; }
            k.given = false;
            k.steps++;
            k.turn = std::max(k.turn + 1 / 59.83, now - 0.05);
            if (k.f->Taken() == taken) continue;            // (the same again)
            std::vector<uint8_t> all{(uint8_t)mask};
            for (int s = 0; s < kConsoles; s++)
                if (mask >> s & 1)
                {
                    uint32_t n;
                    memcpy(&n, sets[s], 4);
                    if ((n != taken || sets[s][4] != s) && problems++ < 5) printf("  set %u of console %d has packet %u of %d\n", taken, i, n, s);
                    all.insert(all.end(), sets[s], sets[s] + kPacket);
                }
            k.sets[taken] = all;
        }
        if (tick % 40 == 39)
            for (int i = 1; i < consoles; i++)
                if (c[i].joined && c[i].there)
                {
                    if (c[0].f->Owes(i)) post(0, i);
                    if (c[i].f->Owes(0)) post(i, 0);
                }
        if (drops && tick == 30000) c[1].there = false;
        if (drops && tick == 32000) c[0].f->Drop(1);
    }
    for (int i = 1; i < consoles; i++)
        for (const auto& [n, set] : c[i].sets)
        {
            const auto host = c[0].sets.find(n);
            if (host == c[0].sets.end()) continue;
            compared++;
            if (host->second != set && problems++ < 5) printf("  set %u differs between the host and %d\n", n, i);
        }
    printf("%d consoles, %3.0f ms (+%2.0f) one way, %2.0f%% lost, delay %d%s: ", consoles, way.lag * 1000, way.jitter * 1000, way.loss * 100, delay, drops ? ", one leaves" : "");
    for (int i = 0; i < consoles; i++) printf("%ld frames (%ld ms waited) ", c[i].steps, c[i].waits);
    const bool good = problems == 0 && compared > 500 && (c[0].steps > 1400 || (consoles > 2 && way.lag > 0.1));
    printf("%ld sets compared: %s\n", compared, good ? "good" : "BAD");
    return good;
}

int main()
{
    bool good = true;
    for (int consoles = 2; consoles <= 4; consoles++)
        for (const auto& [way, delay] : {std::pair<Way, int>{{0.0003, 0.0002, 0}, 2}, {{0.020, 0.005, 0.02}, 4}, {{0.060, 0.010, 0.05}, 10}, {{0.150, 0.040, 0.10}, 15}})
            for (int drops = 0; drops < 2; drops++) good &= Run(consoles, way, delay, 7u + (uint32_t)consoles, drops != 0);
    // What makes no sense must not do harm.
    std::mt19937 dice(3);
    Frames host, child;
    host.Host();
    uint8_t packet[kPacket] = {};
    for (int i = 0; i < 40; i++) host.Give(packet);
    host.Admit(3);
    std::vector<uint8_t> welcome, sent;
    host.WriteWelcome(1, welcome);
    Reader w{welcome.data(), welcome.size()};
    good &= child.Join(w);
    for (int i = 0; i < 20; i++) child.Give(packet);
    child.Write(0, sent);
    for (int i = 0; i < 300000; i++)
    {
        std::vector<uint8_t> bad = sent;
        for (int k = 0; k < 1 + i % 9; k++) bad[dice() % bad.size()] = (uint8_t)dice();
        if (i % 3 == 0) bad.resize(dice() % bad.size());
        Reader in{bad.data(), bad.size()};
        host.Read(1, in, 0);
        Reader again{bad.data(), bad.size()};
        child.Read(0, again, 0);
        Frames other;
        Reader join{bad.data(), bad.size()};
        if (i % 50 == 0) other.Join(join);
    }
    printf("%s\n", good ? "all good" : "something is wrong");
    return good ? 0 : 1;
}
