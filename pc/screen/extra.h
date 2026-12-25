// The game modules' own records in a save state (frontend/savestate.cpp): what they keep about
// the game's memory between frames (the HUD they moved, the cameras they widened, the title
// screen's gate), so that a state loaded later finds them as they were when it was saved.
#pragma once
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace nsmb
{
struct ExtraWriter
{
    std::vector<uint8_t>& out;
    template <class T>
    void Put(const T& v)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        const uint8_t* b = (const uint8_t*)&v;
        out.insert(out.end(), b, b + sizeof v);
    }
    template <class T>
    void PutVector(const std::vector<T>& v)
    {
        Put((uint32_t)v.size());
        for (const T& x : v) Put(x);
    }
};

struct ExtraReader
{
    const uint8_t* p;
    const uint8_t* end;
    bool ok = true;
    template <class T>
    void Get(T& v)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        if (!ok || (size_t)(end - p) < sizeof v) { ok = false; v = T(); return; }
        memcpy(&v, p, sizeof v);
        p += sizeof v;
    }
    template <class T>
    void GetVector(std::vector<T>& v)
    {
        uint32_t n = 0;
        Get(n);
        if (!ok || n > (size_t)(end - p) / sizeof(T)) { ok = false; v.clear(); return; }
        v.resize(n);
        for (T& x : v) Get(x);
    }
};

// Each module's part (widescreen.cpp, title.cpp), in this order. Load returns false when the
// record is not one this build wrote (the module then starts over, as at a new start).
void WidescreenSaveExtra(ExtraWriter& w);
bool WidescreenLoadExtra(ExtraReader& r);
void TitleSaveExtra(ExtraWriter& w);
bool TitleLoadExtra(ExtraReader& r);

inline std::vector<uint8_t> SaveExtra()
{
    std::vector<uint8_t> out;
    ExtraWriter w{out};
    w.Put((uint32_t)0x4E534D42);   // "NSMB"
    w.Put((uint32_t)1);            // this layout
    WidescreenSaveExtra(w);
    TitleSaveExtra(w);
    return out;
}

inline bool LoadExtra(const std::vector<uint8_t>& in)
{
    ExtraReader r{in.data(), in.data() + in.size()};
    uint32_t magic = 0, version = 0;
    r.Get(magic);
    r.Get(version);
    if (!r.ok || magic != 0x4E534D42 || version != 1) return false;
    return WidescreenLoadExtra(r) && TitleLoadExtra(r) && r.ok;
}
}
