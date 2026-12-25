// Rewinding (rewind.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "rewind.h"

#include <zlib.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>

#include "NDS.h"
#include "Savestate.h"
#include "game_host.h"
#include "host.h"

namespace past
{
namespace
{
const size_t kRoom = 24u << 20;             // for one state: more than any takes

struct Whole
{
    long frame = -1;
    size_t size = 0;                        // of raw, which has kRoom bytes: a multiple of 8
    std::vector<uint8_t> raw;               // the console's, then the modules', then the game's pages (their sizes first)
};
struct Older
{
    long frame;
    uint32_t size, words;                   // of the state, and of what is packed
    std::vector<uint8_t> packed;            // how it differs from the one after it
};

size_t budget = 256u << 20, used = 0;
Whole newest;
std::deque<Older> older;                    // the oldest first
std::deque<Input> inputs;                   // of the frames up to played
long played = 0;

// The thread that packs: it has `next` while busy, and everything above but the inputs.
std::mutex lock;
std::condition_variable cv;
Whole next;
bool busy = false, stop = false;
std::thread packer;
double keepTime = 0, packTime = 0, backTime = 0;

double Ms(std::chrono::steady_clock::time_point since)
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count();
}
void Mean(double& mean, double ms) { mean = mean ? mean * 0.95 + ms * 0.05 : ms; }

// How b differs from a, eight bytes at a time: how many are the same, how many are not, and those (one xor the other).
std::vector<uint64_t> Difference(const Whole& a, const Whole& b)
{
    const size_t words = std::max(a.size, b.size) / 8, both = std::min(a.size, b.size) / 8;
    const auto word = [](const Whole& v, size_t i) {
        uint64_t w = 0;
        if (i * 8 < v.size) memcpy(&w, &v.raw[i * 8], 8);
        return w;
    };
    std::vector<uint64_t> out;
    size_t at = 0;
    while (at < words)
    {
        const size_t from = at;
        while (at + 512 <= both && !memcmp(&a.raw[at * 8], &b.raw[at * 8], 4096)) at += 512;
        while (at < words && word(a, at) == word(b, at)) at++;
        if (at == words) break;
        size_t end = at + 1, same = 0;
        for (size_t i = end; i < words && same < 3; i++)
            if (word(a, i) == word(b, i)) same++;
            else same = 0, end = i + 1;
        out.push_back((uint64_t)(at - from) << 32 | (end - at));
        for (; at < end; at++) out.push_back(word(a, at) ^ word(b, at));
    }
    return out;
}

void Pack(Whole& now)
{
    const auto t = std::chrono::steady_clock::now();
    if (newest.frame >= 0)
    {
        const std::vector<uint64_t> d = Difference(newest, now);
        Older o;
        o.frame = newest.frame;
        o.size = (uint32_t)newest.size;
        o.words = (uint32_t)d.size();
        uLongf n = compressBound((uLong)(d.size() * 8));
        o.packed.resize(n);
        if (d.empty() || compress2(o.packed.data(), &n, (const Bytef*)d.data(), (uLong)(d.size() * 8), 1) != Z_OK) n = 0;
        o.packed.resize(n);
        o.packed.shrink_to_fit();
        used += o.packed.size();
        older.push_back(std::move(o));
    }
    std::swap(newest, now);
    while (used > budget && older.size() > 1)
    {
        used -= older.front().packed.size();
        older.pop_front();
    }
    Mean(packTime, Ms(t));
}

void Run()
{
    std::unique_lock<std::mutex> l(lock);
    for (;;)
    {
        cv.wait(l, [] { return busy || stop; });
        if (stop) return;
        l.unlock();
        Pack(next);
        l.lock();
        busy = false;
        cv.notify_all();
    }
}

void Wait()
{
    std::unique_lock<std::mutex> l(lock);
    cv.wait(l, [] { return !busy; });
}

// The state before the newest is the newest.
bool Unpack()
{
    if (older.empty()) return false;
    Older o = std::move(older.back());
    older.pop_back();
    used -= o.packed.size();
    std::vector<uint64_t> d(o.words);
    uLongf n = (uLongf)(d.size() * 8);
    if (!d.empty() && uncompress((Bytef*)d.data(), &n, o.packed.data(), (uLong)o.packed.size()) != Z_OK) return false;
    if (newest.size < o.size) memset(&newest.raw[newest.size], 0, o.size - newest.size);
    const size_t whole = std::max<size_t>(newest.size, o.size);
    size_t at = 0;
    for (size_t i = 0; i < d.size();)
    {
        const size_t same = (size_t)(d[i] >> 32), count = (size_t)(d[i] & 0xFFFFFFFF);
        i++;
        at += same;
        if (i + count > d.size() || (at + count) * 8 > whole) return false;
        for (size_t k = 0; k < count; k++, at++, i++)
        {
            uint64_t w;
            memcpy(&w, &newest.raw[at * 8], 8);
            w ^= d[i];
            memcpy(&newest.raw[at * 8], &w, 8);
        }
    }
    newest.size = o.size;
    newest.frame = o.frame;
    return true;
}

void ForgetAll()
{
    newest.frame = -1;
    older.clear();
    used = 0;
}
}

void SetBudget(size_t bytes)
{
    Wait();
    budget = bytes;
}

void Clear()
{
    Wait();
    ForgetAll();
    inputs.clear();
    played = 0;
}

long Played(Input in)
{
    inputs.push_back(in);
    // (no more of them than go with the states)
    if (inputs.size() > 4096 && !(played & 1023))
    {
        Wait();
        const long first = Oldest();
        while (first >= 0 && played + 1 - (long)inputs.size() < first) inputs.pop_front();
    }
    return ++played;
}

bool Due(long frame) { return frame % kEvery == 0; }

void Keep(melonDS::NDS& nds, long frame, const std::vector<uint8_t>& modules)
{
    const auto t = std::chrono::steady_clock::now();
    if (!packer.joinable()) packer = std::thread(Run);
    Wait();
    std::vector<uint8_t>& raw = next.raw;
    raw.resize(kRoom);
    melonDS::Savestate st(raw.data() + 16, (melonDS::u32)(kRoom - 16), true);
    st.Brief = true;
    if (!nds.DoSavestate(&st) || st.Error)
    {
        static bool told = false;
        if (!told) fprintf(stderr, "rewind: error: the console could not be kept\n");
        told = true;
        return;
    }
    static std::vector<uint8_t> native;
    native.clear();
    game::SaveState(native);
    const uint32_t sizes[4] = {st.Length(), (uint32_t)modules.size(), (uint32_t)native.size(), 0};
    const size_t size = 16 + (size_t)sizes[0] + sizes[1] + sizes[2];
    if (size + 8 > kRoom) return;
    memcpy(raw.data(), sizes, 16);
    uint8_t* to = raw.data() + 16 + sizes[0];
    if (sizes[1]) memcpy(to, modules.data(), sizes[1]);
    memcpy(to + sizes[1], native.data(), native.size());
    memset(raw.data() + size, 0, 8);
    next.size = (size + 7) & ~(size_t)7;
    next.frame = frame;
    {
        std::lock_guard<std::mutex> l(lock);
        busy = true;
    }
    cv.notify_all();
    Mean(keepTime, Ms(t));
}

long Newest() { return played; }

long Oldest()
{
    Wait();
    return older.empty() ? newest.frame : older.front().frame;
}

long GoBack(melonDS::NDS& nds, long at, std::vector<uint8_t>& modules)
{
    const auto t = std::chrono::steady_clock::now();
    const long first = Oldest();
    if (first < 0 || first > at) return -1;
    while (newest.frame > at)
        if (!Unpack())
        {
            fprintf(stderr, "rewind: error: a state could not be unpacked\n");
            ForgetAll();
            return -1;
        }
    uint32_t sizes[4];
    memcpy(sizes, newest.raw.data(), 16);
    // (the player's save is the one the console has now)
    std::vector<uint8_t> save;
    const uint32_t saveSize = nds.GetNDSSaveLength();
    if (nds.GetNDSSave() && saveSize) save.assign(nds.GetNDSSave(), nds.GetNDSSave() + saveSize);
    const bool blocked = host::SaveWritesBlocked;
    host::SaveWritesBlocked = true;
    melonDS::Savestate st(newest.raw.data() + 16, sizes[0], false);
    st.Brief = true;
    const bool ok = !st.Error && nds.DoSavestate(&st) && !st.Error;
    if (!save.empty() && nds.GetNDSSaveLength() == saveSize) nds.SetNDSSave(save.data(), saveSize);
    host::SaveWritesBlocked = blocked;
    const uint8_t* rest = newest.raw.data() + 16 + sizes[0];
    modules.assign(rest, rest + sizes[1]);
    game::LoadState(rest + sizes[1], sizes[2]);
    if (!ok) fprintf(stderr, "rewind: error: a state could not be put back\n");
    Mean(backTime, Ms(t));
    return newest.frame;
}

Input InputOf(long frame)
{
    const long first = played + 1 - (long)inputs.size();
    return frame >= first && frame <= played ? inputs[(size_t)(frame - first)] : Input{0, 0};
}

void Forget(long after)
{
    Wait();
    while (newest.frame > after)
        if (!Unpack())
        {
            ForgetAll();
            break;
        }
    while (played > after && !inputs.empty()) inputs.pop_back(), played--;
}

Numbers Report()
{
    Wait();
    return {used + newest.size, (int)older.size() + (newest.frame >= 0), keepTime, packTime, backTime};
}

void Stop()
{
    if (!packer.joinable()) return;
    Wait();
    {
        std::lock_guard<std::mutex> l(lock);
        stop = true;
    }
    cv.notify_all();
    packer.join();
}
}
