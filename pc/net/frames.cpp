// The packets of a game for several consoles, kept in step (frames.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "frames.h"

#include <algorithm>
#include <cstring>

namespace together
{
namespace
{
// A packet as its difference from the one before: which bytes differ, and those.
void Pack(Writer& w, const uint8_t* before, const uint8_t* packet)
{
    uint8_t bits[(kPacket + 7) / 8] = {}, bytes[kPacket];
    int count = 0;
    for (int i = 0; i < kPacket; i++)
    {
        const uint8_t d = packet[i] ^ (before ? before[i] : 0);
        if (d) bits[i / 8] |= (uint8_t)(1 << i % 8), bytes[count++] = d;
    }
    w.Put(bits, sizeof bits);
    w.Put(bytes, (size_t)count);
}

bool Unpack(Reader& in, const uint8_t* before, uint8_t* packet)
{
    const uint8_t* bits = in.Take((kPacket + 7) / 8);
    if (!bits) return false;
    for (int i = 0; i < kPacket; i++)
        packet[i] = (uint8_t)((before ? before[i] : 0) ^ (bits[i / 8] >> i % 8 & 1 ? in.Get(1) : 0));
    return in.good;
}
}

void Frames::Host()
{
    *this = Frames();
    streams[0].end = kOpen;
}

int Frames::Admit(int wanted)
{
    if (!Settled()) return 0;
    for (int c = 1; c < kConsoles; c++)
    {
        Stream& s = streams[c];
        if (s.end == kOpen || s.end > want) continue;           // (it is there, or was a moment ago)
        SetDelay(std::max(wanted, delay));
        // Its first set is one that this console has not given a packet for yet.
        s.start = s.have = std::max(change, next) + (uint32_t)delay + 2;
        s.end = kOpen;
        version++;
        for (int a = 0; a < kConsoles; a++) confirmed[c][a] = std::max(streams[a].start, s.start - (uint32_t)delay);
        return c;
    }
    return 0;
}

void Frames::SetDelay(int wanted)
{
    wanted = std::clamp(wanted, 0, kMostDelay);
    if (wanted <= delay || !Settled()) return;
    before = delay;
    change = next + (uint32_t)delay + 2;
    delay = wanted;
    version++;
}

void Frames::Drop(int console)
{
    Stream& s = streams[console];
    if (console == me || s.end != kOpen) return;
    s.end = s.have;                             // (nobody has more of it than the host)
    version++;
}

void Frames::WriteTable(Writer& w) const
{
    for (int c = 0; c < kConsoles; c++) w.Put(streams[c].start, 4), w.Put(streams[c].end, 4);
    w.Put(version, 4), w.Put(change, 4), w.Put((uint32_t)before, 1), w.Put((uint32_t)delay, 1);
}

bool Frames::ReadTable(Reader& in)
{
    uint32_t start[kConsoles], end[kConsoles];
    for (int c = 0; c < kConsoles; c++) start[c] = in.Get(4), end[c] = in.Get(4);
    const uint32_t count = in.Get(4), at = in.Get(4);
    const int old = (int)in.Get(1), now = (int)in.Get(1);
    if (!in.good || old > kMostDelay || now > kMostDelay) return false;
    if (count <= version) return true;          // (known, or a datagram that came late)
    for (int c = 0; c < kConsoles; c++)
    {
        Stream& s = streams[c];
        if (c == me) continue;
        if (start[c] != s.start)
        {
            s.start = start[c];
            s.have = std::max(start[c], want);
        }
        s.end = end[c];
    }
    version = count, change = at, before = old, delay = now;
    return true;
}

void Frames::WriteWelcome(int console, std::vector<uint8_t>& out) const
{
    Writer w{out};
    w.Put((uint32_t)console, 1);
    WriteTable(w);
}

bool Frames::Join(Reader& in)
{
    Frames f;
    f.me = (int)in.Get(1);
    if (f.me <= 0 || f.me >= kConsoles) return false;
    Reader table = in;
    for (int c = 0; c < kConsoles; c++)
    {
        f.streams[c].start = table.Get(4);
        f.streams[c].end = table.Get(4);
    }
    f.version = table.Get(4), f.change = table.Get(4), f.before = (int)table.Get(1), f.delay = (int)table.Get(1);
    const uint32_t start = f.streams[f.me].start;
    if (!table.good || f.before > kMostDelay || f.delay > kMostDelay || f.change > start || start < (uint32_t)f.delay) return false;
    f.next = start;
    f.want = start - (uint32_t)f.delay;
    f.streams[f.me].end = kOpen;
    for (int c = 0; c < kConsoles; c++)
    {
        f.streams[c].have = std::max(f.streams[c].start, f.want);
        for (int a = 0; a < kConsoles; a++) f.confirmed[c][a] = f.streams[a].start;
    }
    f.lastMask = 0;
    *this = f;
    in = table;
    return true;
}

void Frames::Store(int console, uint32_t index, const uint8_t* packet, double now)
{
    Stream& s = streams[console];
    if (index < s.have || index >= s.have + kSlots / 2 || index >= s.end) return;
    Slot& slot = s.slots[index % kSlots];
    if (slot.index == index) return;
    slot.index = index;
    slot.at = now;
    memcpy(slot.data, packet, kPacket);
    while (s.have < s.end && s.slots[s.have % kSlots].index == s.have) s.have++;
}

void Frames::Give(const uint8_t* packet) { Store(me, next, packet, 0); next++; }

int Frames::Take(uint8_t (*packets)[kPacket], double now, double& slack)
{
    slack = -1;
    const uint32_t given = next - 1, held = (uint32_t)(given >= change ? delay : before);
    if (given < want + held)                    // the delay has grown: the same again
    {
        memcpy(packets, last, sizeof last);
        return lastMask ? lastMask : 1 << me;
    }
    int mask = 0;
    double came = -1;
    for (int c = 0; c < kConsoles; c++)
    {
        if (!In(c, want)) continue;
        const Slot& slot = streams[c].slots[want % kSlots];
        if (slot.index != want) return 0;
        if (c != me) came = std::max(came, slot.at);
        mask |= 1 << c;
    }
    if (!mask) return 0;
    for (int c = 0; c < kConsoles; c++)
        if (mask >> c & 1) memcpy(last[c], streams[c].slots[want % kSlots].data, kPacket);
    memcpy(packets, last, sizeof last);
    if (came >= 0) slack = now - came;
    lastMask = mask;
    want++;
    return mask;
}

bool Frames::Owes(int to) const
{
    for (int c = 0; c < kConsoles; c++)
        if (c != to && (me == 0 || c == me) && confirmed[to][c] < streams[c].have) return true;
    return false;
}

void Frames::Write(int to, std::vector<uint8_t>& out) const
{
    Writer w{out};
    if (me == 0) WriteTable(w);
    for (int c = 0; c < kConsoles; c++) w.Put(streams[c].have, 4);
    const size_t countAt = out.size();
    w.Put(0, 1);
    for (int c = 0; c < kConsoles; c++)
    {
        if (c == to || (me != 0 && c != me)) continue;
        const Stream& s = streams[c];
        const uint32_t first = std::max(confirmed[to][c], s.start);
        if (first >= s.have || s.have - first > kSlots / 2) continue;
        if (out.size() > kLargest) break;
        out[countAt]++;
        w.Put((uint32_t)c, 1), w.Put(first, 4), w.Put(0, 1);
        const size_t packetsAt = out.size() - 1;
        const uint8_t* previous = nullptr;
        for (uint32_t i = first; i < s.have && out[packetsAt] < kAtOnce && out.size() <= kLargest; i++)
        {
            Pack(w, previous, s.slots[i % kSlots].data);
            previous = s.slots[i % kSlots].data;
            out[packetsAt]++;
        }
    }
}

bool Frames::Read(int from, Reader& in, double now)
{
    if (from == 0 && !ReadTable(in)) return false;
    uint32_t has[kConsoles];
    for (uint32_t& h : has) h = in.Get(4);
    if (!in.good) return false;
    for (int c = 0; c < kConsoles; c++)
        if (has[c] <= streams[c].have) confirmed[from][c] = std::max(confirmed[from][c], has[c]);
    const uint32_t groups = in.Get(1);
    if (groups > kConsoles) return false;
    for (uint32_t g = 0; g < groups; g++)
    {
        const uint32_t whose = in.Get(1), first = in.Get(4), count = in.Get(1);
        if (!in.good || whose >= kConsoles || count > kAtOnce) return false;
        // (one that joined speaks for itself only)
        if ((int)whose == me || (from != 0 && (int)whose != from)) return false;
        uint8_t packet[kPacket], previous[kPacket];
        for (uint32_t i = 0; i < count; i++)
        {
            if (!Unpack(in, i ? previous : nullptr, packet)) return false;
            Store((int)whose, first + i, packet, now);
            memcpy(previous, packet, kPacket);
        }
    }
    return in.good;
}

int Frames::Consoles() const
{
    int mask = 0;
    for (int c = 0; c < kConsoles; c++)
        if (streams[c].end == kOpen) mask |= 1 << c;
    return mask;
}
}
