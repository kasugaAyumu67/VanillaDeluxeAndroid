// Save states (savestate.h).
//
// The file: "NSMBSTAT", a format number, a text header (key=value lines: the program, the ROM,
// the game's program, when and where it was saved), the picture (zlib), melonDS's
// snapshot with the game's stacks and fast memories (host/game_host.h) before it (zlib), and the modules' records.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "savestate.h"

#include <zlib.h>

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <map>
#include <mutex>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include "GPU3D.h"
#include "NDS.h"
#include "Savestate.h"
#include "host.h"
#include "game_host.h"

namespace states
{
namespace
{
const char kMagic[8] = {'N', 'S', 'M', 'B', 'S', 'T', 'A', 'T'};
const uint32_t kFormat = 1;

std::string folder, romSha1, program, identity;
std::atomic<uint32_t> generation{0};

// The background writer: compresses a snapshot and writes it, one file at a time.
struct Job
{
    int slot;
    std::vector<uint8_t> raw;
    Extra extra;
    int64_t savedAt;
};
std::mutex lock;
std::condition_variable cv;
std::deque<Job> jobs;
bool busy = false;
std::thread writer;

void Put32(std::vector<uint8_t>& out, uint32_t v)
{
    const uint8_t b[4] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24)};
    out.insert(out.end(), b, b + 4);
}

bool Get32(const std::vector<uint8_t>& in, size_t& at, uint32_t& v)
{
    if (at + 4 > in.size()) return false;
    v = (uint32_t)in[at] | (uint32_t)in[at + 1] << 8 | (uint32_t)in[at + 2] << 16 | (uint32_t)in[at + 3] << 24;
    at += 4;
    return true;
}

std::vector<uint8_t> Deflate(const void* data, size_t len, int level)
{
    uLongf n = compressBound((uLong)len);
    std::vector<uint8_t> out(n);
    if (compress2(out.data(), &n, (const Bytef*)data, (uLong)len, level) != Z_OK) return {};
    out.resize(n);
    return out;
}

bool Inflate(const uint8_t* data, size_t len, std::vector<uint8_t>& out, size_t rawLen)
{
    out.resize(rawLen);
    uLongf n = (uLongf)rawLen;
    return uncompress(out.data(), &n, data, (uLong)len) == Z_OK && n == rawLen;
}

bool WriteAtomic(const std::string& path, const std::vector<uint8_t>& data)
{
    const std::string tmp = path + ".tmp";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = fclose(f) == 0 && ok;
    if (!ok) { remove(tmp.c_str()); return false; }
#ifdef _WIN32
    return MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(tmp.c_str(), path.c_str()) == 0;
#endif
}

bool ReadAll(const std::string& path, std::vector<uint8_t>& out, size_t limit = SIZE_MAX)
{
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0) { fclose(f); return false; }
    out.resize(std::min((size_t)len, limit));
    const bool ok = fread(out.data(), 1, out.size(), f) == out.size();
    fclose(f);
    return ok;
}

std::string When(int64_t t)
{
    const time_t tt = (time_t)t;
    struct tm tm = *localtime(&tt);
    static const char* const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    char buf[64];
    const int h = tm.tm_hour % 12 == 0 ? 12 : tm.tm_hour % 12;
    snprintf(buf, sizeof buf, "%s %d, %d:%02d %s", months[tm.tm_mon % 12], tm.tm_mday, h, tm.tm_min, tm.tm_hour < 12 ? "AM" : "PM");
    return buf;
}

void WriterLoop()
{
    std::unique_lock<std::mutex> l(lock);
    for (;;)
    {
        cv.wait(l, [] { return !jobs.empty(); });
        Job job = std::move(jobs.front());
        jobs.pop_front();
        if (job.slot < 0) return;   // (the end)
        busy = true;
        l.unlock();
        const auto t0 = std::chrono::steady_clock::now();
        std::string header = "program=" + program + "\nrom=" + romSha1 + "\nidentity=" + identity + "\nsaved=" +
                             std::to_string(job.savedAt) + "\nwhere=" + job.extra.where + "\nplaces=kept\n";
        std::vector<uint8_t> out(kMagic, kMagic + 8);
        Put32(out, kFormat);
        Put32(out, (uint32_t)header.size());
        out.insert(out.end(), header.begin(), header.end());
        const std::vector<uint8_t> thumb =
            job.extra.thumb.empty() ? std::vector<uint8_t>() : Deflate(job.extra.thumb.data(), job.extra.thumb.size() * 4, 6);
        Put32(out, thumb.empty() ? 0 : (uint32_t)job.extra.thumbW);
        Put32(out, thumb.empty() ? 0 : (uint32_t)job.extra.thumbH);
        Put32(out, (uint32_t)thumb.size());
        out.insert(out.end(), thumb.begin(), thumb.end());
        const std::vector<uint8_t> state = Deflate(job.raw.data(), job.raw.size(), 1);
        Put32(out, (uint32_t)job.raw.size());
        Put32(out, (uint32_t)state.size());
        out.insert(out.end(), state.begin(), state.end());
        Put32(out, (uint32_t)job.extra.modules.size());
        out.insert(out.end(), job.extra.modules.begin(), job.extra.modules.end());
        const bool ok = !state.empty() && WriteAtomic(SlotPath(job.slot), out);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ok)
            fprintf(stderr, "states: slot %d written (%zu KB, the console's %zu KB compressed, %.0f ms)\n", job.slot,
                    out.size() >> 10, job.raw.size() >> 10, ms);
        else
            fprintf(stderr, "states: error: slot %d could not be written to %s\n", job.slot, SlotPath(job.slot).c_str());
        generation++;
        l.lock();
        busy = false;
        cv.notify_all();
    }
}

// The start of a state file: its header's keys, and where the picture starts.
bool ReadHeader(const std::vector<uint8_t>& in, std::map<std::string, std::string>& keys, size_t& at)
{
    if (in.size() < 16 || memcmp(in.data(), kMagic, 8)) return false;
    at = 8;
    uint32_t format = 0, len = 0;
    if (!Get32(in, at, format) || format != kFormat || !Get32(in, at, len) || at + len > in.size()) return false;
    const std::string text((const char*)in.data() + at, len);
    at += len;
    size_t p = 0;
    while (p < text.size())
    {
        size_t nl = text.find('\n', p);
        if (nl == std::string::npos) nl = text.size();
        const std::string line = text.substr(p, nl - p);
        const size_t eq = line.find('=');
        if (eq != std::string::npos) keys[line.substr(0, eq)] = line.substr(eq + 1);
        p = nl + 1;
    }
    return true;
}

std::string Problem(const std::map<std::string, std::string>& keys)
{
    auto get = [&](const char* k) { auto it = keys.find(k); return it == keys.end() ? std::string() : it->second; };
    if (get("rom") != romSha1) return "It was saved with another copy of the game.";
    if (get("identity") != identity) return "It was saved by another version of the program (" + get("program") + ").";
    // (up to v0.0.1m the title's memory has pointers to where that version had its changed functions)
    if (get("places") != "kept" && get("program") != program && get("where").rfind("the title screen", 0) == 0)
        return "It was saved on the title screen by another version of the program (" + get("program") + ").";
    return {};
}
}

void Setup(const std::string& userDir, const std::string& rom, const std::string& programVersion)
{
    folder = userDir + "/states";
    romSha1 = rom;
    program = programVersion;
    char buf[128];
    snprintf(buf, sizeof buf, "game %08X, melonDS state %d.%d, 3D %u/%u", game::Program(), SAVESTATE_MAJOR, SAVESTATE_MINOR,
             (unsigned)melonDS::GPU3D::MaxPolygons, (unsigned)melonDS::GPU3D::MaxVertices);
    identity = buf;
#ifdef _WIN32
    CreateDirectoryA(folder.c_str(), nullptr);
#else
    mkdir(folder.c_str(), 0755);
#endif
    if (!writer.joinable()) writer = std::thread(WriterLoop);
}

std::string SlotPath(int slot) { return folder + "/slot_" + std::to_string(slot) + ".state"; }

uint32_t Generation() { return generation.load(); }

Info ReadInfo(int slot)
{
    Info info;
    std::vector<uint8_t> in;
    // (the header and the picture are at the start: 1 MB holds them)
    if (!ReadAll(SlotPath(slot), in, 1 << 20)) return info;
    info.used = true;
    std::map<std::string, std::string> keys;
    size_t at = 0;
    if (!ReadHeader(in, keys, at))
    {
        info.why = "It is not a save state this program can read.";
        return info;
    }
    info.savedAt = atoll(keys["saved"].c_str());
    info.when = When(info.savedAt);
    info.where = keys["where"];
    info.version = keys["program"];
    info.why = Problem(keys);
    info.usable = info.why.empty();
    uint32_t w = 0, h = 0, len = 0;
    if (Get32(in, at, w) && Get32(in, at, h) && Get32(in, at, len) && w && h && w <= 1024 && h <= 1024 && at + len <= in.size())
    {
        std::vector<uint8_t> px;
        if (Inflate(in.data() + at, len, px, (size_t)w * h * 4))
        {
            info.thumbW = (int)w;
            info.thumbH = (int)h;
            info.thumb.resize((size_t)w * h);
            memcpy(info.thumb.data(), px.data(), px.size());
        }
    }
    return info;
}

std::string Save(melonDS::NDS& nds, int slot, Extra extra)
{
    if (slot < 1 || slot > kSlots) return "There is no slot " + std::to_string(slot) + ".";
    melonDS::Savestate st;
    if (st.Error) return "There was not enough memory for the state.";
    nds.DoSavestate(&st);
    if (st.Error) return "The console's state could not be taken.";
    Job job;
    job.slot = slot;
    std::vector<uint8_t> native;
    game::SaveState(native);
    Put32(job.raw, (uint32_t)native.size());
    job.raw.insert(job.raw.end(), native.begin(), native.end());
    job.raw.insert(job.raw.end(), (const uint8_t*)st.Buffer(), (const uint8_t*)st.Buffer() + st.Length());
    job.extra = std::move(extra);
    job.savedAt = (int64_t)time(nullptr);
    {
        std::lock_guard<std::mutex> l(lock);
        jobs.push_back(std::move(job));
    }
    cv.notify_all();
    return {};
}

std::string Load(melonDS::NDS& nds, int slot, std::vector<uint8_t>& modules, std::string* savedWhen)
{
    if (slot < 1 || slot > kSlots) return "There is no slot " + std::to_string(slot) + ".";
    {
        // (a state of this slot still being written: that one)
        std::unique_lock<std::mutex> l(lock);
        cv.wait(l, [&] {
            if (busy) return false;
            for (const Job& j : jobs)
                if (j.slot == slot) return false;
            return true;
        });
    }
    std::vector<uint8_t> in;
    if (!ReadAll(SlotPath(slot), in)) return "Slot " + std::to_string(slot) + " is empty.";
    std::map<std::string, std::string> keys;
    size_t at = 0;
    if (!ReadHeader(in, keys, at)) return "Slot " + std::to_string(slot) + " is not a save state this program can read.";
    const std::string problem = Problem(keys);
    if (!problem.empty()) return problem;
    if (savedWhen) *savedWhen = When(atoll(keys["saved"].c_str()));
    uint32_t w, h, len, raw, packed, extraLen;
    if (!Get32(in, at, w) || !Get32(in, at, h) || !Get32(in, at, len) || at + len > in.size()) return "The state's file is cut short.";
    at += len;
    if (!Get32(in, at, raw) || !Get32(in, at, packed) || at + packed > in.size()) return "The state's file is cut short.";
    std::vector<uint8_t> state;
    if (!Inflate(in.data() + at, packed, state, raw)) return "The state's file is damaged.";
    at += packed;
    if (!Get32(in, at, extraLen) || at + extraLen > in.size()) return "The state's file is cut short.";
    modules.assign(in.begin() + (ptrdiff_t)at, in.begin() + (ptrdiff_t)(at + extraLen));

    size_t part = 0;
    uint32_t nativeLen = 0;
    if (!Get32(state, part, nativeLen) || part + nativeLen > state.size() || !game::CheckState(state.data() + part, nativeLen))
        return "The state's file is damaged.";
    const uint8_t* native = state.data() + part;
    part += nativeLen;

    // The console as it is, to go back to if the state does not take.
    melonDS::Savestate before;
    nds.DoSavestate(&before);
    // The save memory stays the one the console has now (and the file is not written by the load).
    const uint32_t saveLen = nds.GetNDSSaveLength();
    std::vector<uint8_t> save;
    if (nds.GetNDSSave() && saveLen) save.assign(nds.GetNDSSave(), nds.GetNDSSave() + saveLen);
    host::SaveWritesBlocked = true;
    melonDS::Savestate st(state.data() + part, (melonDS::u32)(state.size() - part), false);
    bool ok = !st.Error && nds.DoSavestate(&st) && !st.Error;
    if (!ok && !before.Error)
    {
        melonDS::Savestate back(before.Buffer(), before.Length(), false);
        nds.DoSavestate(&back);
    }
    if (!save.empty() && nds.GetNDSSaveLength() == saveLen) nds.SetNDSSave(save.data(), saveLen);
    host::SaveWritesBlocked = false;
    if (ok) game::LoadState(native, nativeLen);
    if (!ok) return "The state could not be loaded (the console is as it was).";
    return {};
}

void FinishWrites()
{
    if (!writer.joinable()) return;
    {
        std::lock_guard<std::mutex> l(lock);
        Job end;
        end.slot = -1;
        jobs.push_back(std::move(end));
    }
    cv.notify_all();
    writer.join();
}
}
