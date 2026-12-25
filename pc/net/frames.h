// The packets of a game for several consoles, kept in step: every frame each console gives one and gets one of every console, the
// same ones on all of them. Only the order of things is here, no sockets and no clock (link.h has those).
//
// Packets are numbered. The host (console 0) is there first and counts from 0; who joins starts at a number that the host sets.
// After a console has given packet n it gets set n - delay: the delay hides how long a packet takes to the others. It is the same
// for all, and it changes at a number that all know before they get there; for those frames the last set comes again. A set is
// there when the packets of all who take part in it are. Those that joined know only the host, which passes the others' on.
// Everything a console has not confirmed is in every datagram again, so a lost one costs nothing but its size.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <vector>

namespace together
{
constexpr int kConsoles = 4;
constexpr int kPacket = 62;             // Net::Packet of the game
constexpr int kMostDelay = 15;

// Reads what came from outside: past the end it gives zeros and is not good.
struct Reader
{
    const uint8_t* data;
    size_t size, at = 0;
    bool good = true;
    uint32_t Get(int bytes)
    {
        if (at + (size_t)bytes > size) { good = false; return 0; }
        uint32_t v = 0;
        for (int i = 0; i < bytes; i++) v |= (uint32_t)data[at++] << (8 * i);
        return v;
    }
    const uint8_t* Take(size_t bytes)
    {
        if (at + bytes > size) { good = false; return nullptr; }
        at += bytes;
        return data + at - bytes;
    }
};
struct Writer
{
    std::vector<uint8_t>& out;
    void Put(uint32_t v, int bytes) { for (int i = 0; i < bytes; i++) out.push_back((uint8_t)(v >> (8 * i))); }
    void Put(const void* from, size_t bytes) { out.insert(out.end(), (const uint8_t*)from, (const uint8_t*)from + bytes); }
};

class Frames
{
public:
    void Host();                                // begins as the host
    // The host lets a console join, with the delay that all should have from then on; its number, 0: not now.
    int Admit(int delay);
    void WriteWelcome(int console, std::vector<uint8_t>& out) const;    // what it has to know
    bool Join(Reader& in);                      // begins as the one that got this
    void Drop(int console);                     // it is gone (the host only)
    void SetDelay(int delay);                   // from soon on, a longer one (the host only)

    void Give(const uint8_t* packet);           // this console's next
    // The set that is due after the last Give(): a bit for each console that is in it, 0: something has not come yet.
    int Take(uint8_t (*packets)[kPacket], double now, double& slack);   // slack: seconds that its last packet waited

    // A datagram for that console (for one that joined: 0), and one that came from it. False: it makes no sense.
    void Write(int to, std::vector<uint8_t>& out) const;
    bool Read(int from, Reader& in, double now);
    bool Owes(int to) const;                    // it has not confirmed everything yet

    int Me() const { return me; }
    int Consoles() const;                       // a bit for each that takes part now
    int Delay() const { return delay; }
    bool Settled() const { return next > change; }      // the last change of the delay is behind this console
    uint32_t Given() const { return next; }
    uint32_t Taken() const { return want; }

private:
    static constexpr uint32_t kOpen = 0xFFFFFFFF;
    static constexpr uint32_t kSlots = 256, kAtOnce = 40;
    static constexpr size_t kLargest = 1100;    // of a datagram, about
    struct Slot
    {
        uint32_t index = kOpen;
        double at = 0;
        uint8_t data[kPacket];
    };
    struct Stream
    {
        uint32_t start = 0, end = 0;            // the numbers of its packets: from start to before end
        uint32_t have = 0;                      // all before this are here
        Slot slots[kSlots];
    };
    int me = 0;
    uint32_t next = 0, want = 0;                // the number of this console's next packet, and of the next set
    uint32_t change = 0;                        // where the delay became what it is
    int before = 0, delay = 0;
    uint32_t version = 0;                       // of who takes part and the delay, counted by the host
    Stream streams[kConsoles];
    uint32_t confirmed[kConsoles][kConsoles] = {};      // [who][whose]: the same as have, as that console said last
    uint8_t last[kConsoles][kPacket] = {};      // the last set
    int lastMask = 1;

    bool In(int console, uint32_t index) const { return index >= streams[console].start && index < streams[console].end; }
    void Store(int console, uint32_t index, const uint8_t* packet, double now);
    void WriteTable(Writer& w) const;
    bool ReadTable(Reader& in);
};
}
