// A texture pack for the renderer (hdtex.h).
//
// The pack's file (tools/textures/pack.py writes it): "NSMBHD01", then u64 offset and u64 size of
// the index at its end (zstd). The index: u32 items; each item: u64 key, u8 kind (1 character,
// 2 sprite, 3 texture, 4 the HUD's sheet), u8 class (textures: Textures()'s number), u16 width, u16 height (DS pixels),
// u16 colors used, u16 variants, u16[] the numbers of the colors used; each variant: u16[] those
// colors (15 bits), u64 offset, u32 size of its picture (zstd of RGBA8 with each byte less the one
// a pixel to the left; characters and sprites: 64x64 tiles one after the other).
//
// A pack of elements (tools/elements writes it) is "NSMBHD02": before the items its index has u32 pictures, each u64 offset,
// u32 size; an item has u8 loop, u8 frames after its variants' number, and a variant u32, its first picture, in place of the
// offset and the size: a loop's pictures follow each other, and which is drawn is up to the game's clocks (Clock), not to
// which of the DS's four frames it shows. A picture with nothing to see has size 0.
//
// "NSMBHD03" also has looks for the 16x16 blocks of a level's terrain (tools/elements/ground.py): after the pictures u32 looks, each
// u8 top, u8 width, u8 height, u8 below, then width * height u32 pictures of a block (of four tiles; 0xFFFFFFFF: nothing to see),
// as many of what is there where a thing has no room, below ? width : 0 for blocks under one that is a top, and u8 things: the
// number of the thing each belongs to, 0: none. A block's item has kind 5, a look for each variant, and the numbers of its colors
// are its characters' plus 256 for each character before.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "hdtex.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#include <zstd.h>

#include "PC/Values.hpp"
#include "capture.h"
#include "frontend/glad/glad.h"

namespace render
{
namespace
{
constexpr int kTile = 64, kLayerTiles = 32 * 32, kTileLayers = 10, kTileLevels = 4;
constexpr int kTileCount = kLayerTiles * kTileLayers;
constexpr int kClassSize[HdTextures::kClasses] = {256, 512, 1024, 2048};
constexpr int kClassLayers[HdTextures::kClasses] = {192, 128, 48, 8};
constexpr int kMapSize = 4 * 16384;
constexpr int kLiquid = 5;                // no loop: the 3D scene's shader moves this one
constexpr int kMaxTransforms = 60000;
constexpr int kPalRows = 32 + 80 + 2, kPalSize = 512 + 16384 + 4096;   // (as gl_renderer.cpp puts the palettes together)
constexpr uint32_t kSteady = 8;           // (the dump) frames a palette has to stay as it is before its colors are taken

const int kSpriteW[16] = {8, 16, 8, 8, 16, 32, 8, 8, 32, 32, 16, 8, 64, 64, 32, 8};
const int kSpriteH[16] = {8, 8, 16, 8, 16, 8, 32, 8, 32, 16, 32, 8, 64, 32, 64, 8};

// (tools/textures/keys.py has the same)
uint64_t Mix(uint64_t h, uint64_t w)
{
    h = (h ^ w) * 0x9E3779B97F4A7C15ull;
    return h ^ (h >> 29);
}
uint64_t Hash(const uint8_t* p, size_t n, uint64_t seed)
{
    uint64_t h = Mix(0x6E736D6268640001ull, seed), w;
    for (; n >= 8; n -= 8, p += 8)
    {
        memcpy(&w, p, 8);
        h = Mix(h, w);
    }
    if (n)
    {
        w = 0;
        memcpy(&w, p, n);
        h = Mix(h, w);
    }
    return Mix(h, h >> 32);
}
uint64_t CharKey(const uint8_t* px) { return Hash(px, 64, 1); }
const uint64_t kHudKey = 1;               // (the elements' sheet for the HUD)
uint64_t BlockKey(uint32_t number, const uint64_t* chars)      // (a character's key ^ how it is turned)
{
    uint64_t h = Mix(0x6E736D6268640001ull, 5 | (uint64_t)number << 8);
    for (int i = 0; i < 4; i++) h = Mix(h, chars[i]);
    return Mix(h, h >> 32);
}
uint64_t SpriteKey(const uint8_t* px, int w, int h) { return Hash(px, (size_t)w * h, 2 | (uint64_t)w << 8 | (uint64_t)h << 20); }
}

struct HdTextures::Impl
{
    struct Picture
    {
        uint64_t offset = 0;
        uint32_t size = 0;
        uint8_t pack = 0, kind = 0, cls = 0;
        uint16_t tiles = 0;
        std::vector<uint32_t> slots;     // of its tiles; a texture's layer
        uint64_t used = 0;
    };
    struct Variant
    {
        uint32_t colors;                 // (in Colors)
        uint32_t picture;                // (in Pictures) its first
    };
    struct Item
    {
        uint8_t kind = 0, cls = 0, loop = 0, frames = 1;
        uint16_t w = 0, h = 0, colors = 0;
        uint32_t numbers = 0;            // (in Colors)
        std::vector<Variant> variants;
    };
    struct BlockLook                     // of blocks of a level: which of its pictures one has is up to its place
    {
        bool top = false;
        int w = 0, h = 0;
        std::vector<int32_t> main, other, under;     // (in Pictures; -1: nothing to see)
        std::vector<uint8_t> things;
        std::vector<std::vector<std::pair<uint8_t, uint8_t>>> parts;     // each thing's places
    };
    struct Found
    {
        int32_t item = -1, variant = 0;
        uint32_t transform = 0;
        uint64_t frame = 0;              // it was last wanted in
    };

    // The packs: the textures, and the elements that go before them
    struct Pack
    {
        std::vector<uint8_t> whole;
        uint64_t length = 0;
#ifdef _WIN32
        HANDLE file = INVALID_HANDLE_VALUE;
#else
        int file = -1;
#endif
    } Packs[3];                          // (the last: AddSprite's, in memory)
    std::vector<Picture> Pictures;
    std::vector<Item> Items;
    std::vector<BlockLook> Looks;
    std::vector<uint16_t> Colors;
    std::unordered_map<uint64_t, int32_t> ByKey;
    bool Open_ = false;

    // On the GPU
    GLuint HudTex = 0, TileTex = 0, ClassTex[kClasses] = {}, MapBuf[2] = {}, MapTex[2] = {}, SprBuf[2] = {}, SprTex[2] = {}, XfBuf = 0, XfTex = 0, UploadBuf = 0;
    std::vector<uint32_t> FreeTiles, FreeLayers[kClasses];
    std::vector<uint32_t> InTiles, InTextures[kClasses];   // (pictures that have their tiles or layer)
    std::vector<float> Transforms;        // 12 a transform
    size_t TransformsSent = 0;

    // Each engine's memory as it was looked at last
    struct Engine
    {
        std::vector<uint8_t> vram;
        std::vector<uint64_t> key8, key4;            // of the characters at each 64 (32) bytes; 0 not known, 1 empty or one color
        std::vector<uint16_t> pal;
        std::vector<uint64_t> palHash;               // by 16 colors of the std palette, 80 extended ones, then the std two whole
        std::vector<uint32_t> palAge;                // how many frames each of those has been as it is
        std::vector<uint32_t> map, spr;
        std::vector<uint32_t> stamp;
        uint32_t epoch = 0;
        int base[4] = {-1, -1, -1, -1};
        bool mapSent = false, fresh = false;         // (fresh: the dump has not had all of its pictures)
    } E[2];
    std::unordered_map<uint64_t, Found> Cache;       // by picture and colors
    std::unordered_map<uint64_t, uint32_t> TexNow;   // this frame's 3D textures
    uint64_t Frame = 0;
    // The level's blocks around the camera: for each the numbers of its four tiles as in Engine::map (0: the game's own; ~0: nothing)
    static constexpr int kGroundW = 96, kGroundH = 48, kGroundSize = kGroundW * kGroundH * 4;
    static constexpr int kMapBytes = (kMapSize + kGroundSize) * 4;       // (they go after engine A's characters)
    struct Kind { uint32_t epoch = 0; int32_t look = -1; uint32_t transform = 0; };
    std::vector<Kind> Kinds;                         // by the block's number
    std::vector<uint32_t> Ground, GroundSent;
    uint32_t GroundEpoch = 0;
    int GroundAt[4] = {0, 0, 0, 0};                  // x, y, width, height in blocks (0: none)
    int Clock[kLiquid + 1] = {};                     // this frame's picture of each loop, of 256

    // Reading the pictures
    struct Job
    {
        uint32_t picture;
        std::vector<uint8_t> px[kTileLevels + 9];
        const uint8_t* at[kTileLevels + 9] = {};  // where the GPU gets them (in UploadBuf: how far in)
        int levels = 0;
        bool ok = false;
    };
    std::vector<Job> Jobs;
    std::vector<std::thread> Workers;
    std::mutex Lock;
    std::condition_variable Wake, Finished;
    std::atomic<size_t> Next{0};
    size_t Done = 0, Total = 0;
    uint64_t Batch = 0;
    bool Stop = false;

    // The dump, and what was not found
    std::string DumpDir;
    std::unordered_set<uint64_t> Dumped;
    struct Miss { long first, last, frames; size_t palSize; };
    std::unordered_map<uint64_t, Miss> Missing;
    int DumpCount = 0;
    long Loaded = 0, LoadedTex = 0, NoRoom = 0;
    double LoadMs = 0, WorstMs = 0;

    ~Impl() { CloseAll(); }

    void CloseAll()
    {
        {
            std::lock_guard<std::mutex> l(Lock);
            Stop = true;
        }
        Wake.notify_all();
        for (std::thread& t : Workers) t.join();
        Workers.clear();
        Stop = false;
        for (Pack& p : Packs)
        {
#ifdef _WIN32
            if (p.file != INVALID_HANDLE_VALUE) CloseHandle(p.file);
#else
            if (p.file >= 0) close(p.file);
#endif
            p = Pack();
        }
        Pictures.clear();
        Items.clear();
        Looks.clear();
        GroundSent.clear();
        GroundAt[2] = GroundAt[3] = 0;
        ByKey.clear();
        Colors.clear();
        Cache.clear();
        TexNow.clear();
        if (TileTex)
        {
            glDeleteTextures(1, &TileTex);
            glDeleteTextures(kClasses, ClassTex);
            glDeleteTextures(2, MapTex);
            glDeleteTextures(2, SprTex);
            glDeleteTextures(1, &XfTex);
            glDeleteTextures(1, &HudTex);
            glDeleteBuffers(2, MapBuf);
            glDeleteBuffers(1, &UploadBuf);
            UploadBuf = 0;
            glDeleteBuffers(2, SprBuf);
            glDeleteBuffers(1, &XfBuf);
        }
        HudTex = TileTex = XfTex = XfBuf = 0;
        memset(ClassTex, 0, sizeof ClassTex);
        Open_ = false;
    }

    static bool Read(const Pack& p, uint64_t offset, void* to, size_t n)
    {
        if (!p.whole.empty())
        {
            if (offset + n > p.whole.size()) return false;
            memcpy(to, p.whole.data() + offset, n);
            return true;
        }
#ifdef _WIN32
        OVERLAPPED at = {};
        at.Offset = (DWORD)offset;
        at.OffsetHigh = (DWORD)(offset >> 32);
        DWORD got = 0;
        return ReadFile(p.file, to, (DWORD)n, &got, &at) && got == n;
#else
        return pread(p.file, to, n, (off_t)offset) == (ssize_t)n;
#endif
    }

    // Its items are added to the ones there are, in place of those with the same key.
    bool ReadPack(int number, const std::string& path, bool inMemory, std::string& why)
    {
        Pack& p = Packs[number];
#ifdef _WIN32
        wchar_t wide[4096];
        MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, wide, 4096);
        p.file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
        if (p.file == INVALID_HANDLE_VALUE) { why = "it could not be opened"; return false; }
        LARGE_INTEGER size;
        GetFileSizeEx(p.file, &size);
        p.length = (uint64_t)size.QuadPart;
#else
        p.file = open(path.c_str(), O_RDONLY);
        if (p.file < 0) { why = "it could not be opened"; return false; }
        p.length = (uint64_t)lseek(p.file, 0, SEEK_END);
#endif
        char magic[8] = {};
        uint64_t at[2];
        const bool read = Read(p, 0, magic, 8) && Read(p, 8, at, 16), looks = !memcmp(magic, "NSMBHD03", 8), loops = looks || !memcmp(magic, "NSMBHD02", 8);
        if (!read || (!loops && memcmp(magic, "NSMBHD01", 8)) || at[0] > p.length || at[1] > p.length - at[0])
        {
            why = "it is not a texture pack of this version";
            return false;
        }
        std::vector<uint8_t> packed(at[1]);
        if (!Read(p, at[0], packed.data(), packed.size())) { why = "it could not be read"; return false; }
        const unsigned long long n = ZSTD_getFrameContentSize(packed.data(), packed.size());
        if (n == ZSTD_CONTENTSIZE_ERROR || n == ZSTD_CONTENTSIZE_UNKNOWN || n > (1ull << 31)) { why = "its index is damaged"; return false; }
        std::vector<uint8_t> index(n);
        if (ZSTD_decompress(index.data(), n, packed.data(), packed.size()) != n) { why = "its index is damaged"; return false; }
        size_t o = 0;
        auto get = [&](void* to, size_t c) { if (o + c > index.size()) return false; memcpy(to, index.data() + o, c); o += c; return true; };
        const uint32_t firstPicture = (uint32_t)Pictures.size(), firstLook = (uint32_t)Looks.size();
        bool good = true;
        auto picture = [&] {
            Picture pic;
            pic.pack = (uint8_t)number;
            good = get(&pic.offset, 8) && get(&pic.size, 4) && pic.offset + pic.size <= p.length;
            Pictures.push_back(std::move(pic));
        };
        uint32_t pictures = 0, items = 0;
        if (loops)
        {
            good = get(&pictures, 4);
            for (uint32_t i = 0; good && i < pictures; i++) picture();
        }
        if (looks)
        {
            uint32_t count = 0;
            good = good && get(&count, 4);
            for (uint32_t i = 0; good && i < count; i++)
            {
                uint8_t head[4];
                BlockLook l;
                good = get(head, 4) && head[1] && head[2];
                if (!good) break;
                l.top = head[0];
                l.w = head[1];
                l.h = head[2];
                auto cells = [&](std::vector<int32_t>& to, size_t n) {
                    for (size_t k = 0; good && k < n; k++)
                    {
                        uint32_t c;
                        good = get(&c, 4) && (c == 0xFFFFFFFFu || c < pictures);
                        if (!good) break;
                        to.push_back(c == 0xFFFFFFFFu ? -1 : (int32_t)(firstPicture + c));
                        if (to.back() < 0) continue;
                        Pictures[to.back()].kind = 5;
                        Pictures[to.back()].tiles = 4;
                    }
                };
                const size_t n = (size_t)l.w * l.h;
                cells(l.main, n);
                cells(l.other, n);
                cells(l.under, head[3] ? l.w : 0);
                l.things.resize(n);
                good = good && get(l.things.data(), n);
                for (size_t k = 0; good && k < n; k++)
                {
                    if (l.parts.size() <= l.things[k]) l.parts.resize(l.things[k] + 1u);
                    l.parts[l.things[k]].push_back({(uint8_t)(k % l.w), (uint8_t)(k / l.w)});
                }
                Looks.push_back(std::move(l));
            }
        }
        good = good && get(&items, 4);
        if (good) Items.reserve(Items.size() + std::min<size_t>(items, index.size() / 16));
        for (uint32_t i = 0; good && i < items; i++)
        {
            Item it;
            uint64_t key;
            uint16_t variants = 0;
            good = get(&key, 8) && get(&it.kind, 1) && get(&it.cls, 1) && get(&it.w, 2) && get(&it.h, 2) && get(&it.colors, 2) && get(&variants, 2) &&
                   (!loops || (get(&it.loop, 1) && get(&it.frames, 1)));
            if (!good || it.cls >= kClasses || it.loop > kLiquid || !it.frames) { good = false; break; }
            it.numbers = (uint32_t)Colors.size();
            Colors.resize(Colors.size() + it.colors);
            good = get(Colors.data() + it.numbers, it.colors * 2u);
            for (int v = 0; good && v < variants; v++)
            {
                Variant va;
                va.colors = (uint32_t)Colors.size();
                Colors.resize(Colors.size() + it.colors);
                good = get(Colors.data() + va.colors, it.colors * 2u);
                if (good && it.kind == 5)
                {
                    good = get(&va.picture, 4) && firstLook + va.picture < Looks.size();
                    va.picture += firstLook;
                    it.variants.push_back(va);
                    continue;
                }
                if (good && loops)
                {
                    good = get(&va.picture, 4) && va.picture + it.frames <= pictures;
                    va.picture += firstPicture;
                }
                else if (good)
                {
                    va.picture = (uint32_t)Pictures.size();
                    picture();
                }
                for (int f = 0; good && f < it.frames; f++)
                {
                    Picture& pic = Pictures[va.picture + f];
                    pic.kind = it.kind;
                    pic.cls = it.cls;
                    pic.tiles = it.kind >= 3 ? 1 : (uint16_t)((it.w / 8) * (it.h / 8));
                }
                it.variants.push_back(va);
            }
            if (it.variants.empty()) continue;
            ByKey[key] = (int32_t)Items.size();
            Items.push_back(std::move(it));
        }
        if (!good) { why = "its index is damaged"; return false; }
        if (inMemory)
        {
            std::vector<uint8_t> all(p.length);
            for (uint64_t a = 0; a < p.length; a += 64 << 20)
                if (!Read(p, a, all.data() + a, (size_t)std::min<uint64_t>(64 << 20, p.length - a))) { why = "it could not be read"; return false; }
            p.whole = std::move(all);
        }
        return true;
    }

    bool OpenPacks(const std::string& path, const std::string& elements, bool inMemory, std::string& why)
    {
        if (!path.empty() && !ReadPack(0, path, inMemory, why)) return false;
        if (!elements.empty() && !ReadPack(1, elements, true, why)) return false;       // (small)
        MakeTextures();
        const int workers = std::clamp((int)std::thread::hardware_concurrency() / 2, 2, 8);
        for (int i = 0; i < workers; i++) Workers.emplace_back([this] { Work(); });
        MakeHudSheet();
        Open_ = true;
        return true;
    }

    void AddSprite(const uint8_t* px, int w, int h, const Coloring* colorings, int count, size_t stride)
    {
        Item it;
        it.kind = 2;
        it.w = (uint16_t)w;
        it.h = (uint16_t)h;
        bool in[256] = {};
        for (int i = 0; i < w * h; i++) in[px[i]] = true;
        it.numbers = (uint32_t)Colors.size();
        for (int n = 1; n < 16; n++)
            if (in[n]) Colors.push_back((uint16_t)n), it.colors++;
        if (!it.colors) return;
        for (int v = 0; v < count; v++)
        {
            it.variants.push_back({(uint32_t)Colors.size(), (uint32_t)Pictures.size()});
            for (int n = 1; n < 16; n++)
                if (in[n]) Colors.push_back(colorings[v].colors[n] & 0x7FFF);
            std::vector<uint8_t> tiles((size_t)w * h * 64 * 4), packed(ZSTD_compressBound(tiles.size()));
            uint8_t* to = tiles.data();
            for (int ty = 0; ty < h / 8; ty++)
                for (int tx = 0; tx < w / 8; tx++)
                    for (int y = 0; y < kTile; y++)
                    {
                        const uint8_t* from = colorings[v].rgba + ((size_t)(ty * kTile + y) * stride + tx * kTile) * 4;
                        for (int x = 0; x < kTile * 4; x++) *to++ = (uint8_t)(from[x] - (x >= 4 ? from[x - 4] : 0));
                    }
            const size_t n = ZSTD_compress(packed.data(), packed.size(), tiles.data(), tiles.size(), 3);
            if (ZSTD_isError(n)) return;
            Picture pic;
            Pack& p = Packs[2];
            pic.pack = 2;
            pic.kind = 2;
            pic.tiles = (uint16_t)(w * h / 64);
            pic.offset = p.whole.size();
            pic.size = (uint32_t)n;
            p.whole.insert(p.whole.end(), packed.begin(), packed.begin() + (std::ptrdiff_t)n);
            Pictures.push_back(std::move(pic));
        }
        ByKey[SpriteKey(px, w, h)] = (int32_t)Items.size();
        Items.push_back(std::move(it));
        Cache.clear();                       // (it may have been looked for before)
    }

    void MakeHudSheet()
    {
        const auto it = ByKey.find(kHudKey);
        if (it == ByKey.end() || Items[it->second].kind != 4) return;
        const Item& sheet = Items[it->second];
        const Picture& p = Pictures[sheet.variants[0].picture];
        std::vector<uint8_t> packed(p.size), px((size_t)sheet.w * sheet.h * 4);
        if (!Read(Packs[p.pack], p.offset, packed.data(), packed.size()) ||
            ZSTD_decompress(px.data(), px.size(), packed.data(), packed.size()) != px.size()) return;
        for (size_t y = 0; y < sheet.h; y++)
            for (size_t x = 4; x < sheet.w * 4u; x++) px[y * sheet.w * 4 + x] += px[y * sheet.w * 4 + x - 4];
        glGenTextures(1, &HudTex);
        glBindTexture(GL_TEXTURE_2D, HudTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, sheet.w, sheet.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }

    void MakeTextures()
    {
        auto array = [](GLuint tex, int size, int layers, int levels) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, tex);
            for (int l = 0; l < levels; l++)
                glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, size >> l, size >> l, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, levels - 1);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        };
        glGenTextures(1, &TileTex);
        array(TileTex, 2048, kTileLayers, kTileLevels);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenTextures(kClasses, ClassTex);
        for (int c = 0; c < kClasses; c++)
        {
            FreeLayers[c].clear();
            InTextures[c].clear();
            UseClass(c);
        }
        auto buffer = [](GLuint& buf, GLuint& tex, GLenum format, size_t bytes) {
            std::vector<uint8_t> zero(bytes, 0);
            glGenBuffers(1, &buf);
            glBindBuffer(GL_TEXTURE_BUFFER, buf);
            glBufferData(GL_TEXTURE_BUFFER, (GLsizeiptr)bytes, zero.data(), GL_DYNAMIC_DRAW);
            glGenTextures(1, &tex);
            glBindTexture(GL_TEXTURE_BUFFER, tex);
            glTexBuffer(GL_TEXTURE_BUFFER, format, buf);
        };
        for (int n = 0; n < 2; n++)
        {
            buffer(MapBuf[n], MapTex[n], GL_R32UI, kMapBytes);
            buffer(SprBuf[n], SprTex[n], GL_R32UI, 128 * 64 * 4);
            E[n] = Engine();
        }
        buffer(XfBuf, XfTex, GL_RGBA32F, (kMaxTransforms + 1) * 48);
        // Drivers get the memory when something is first put there, which took a third of a second in the middle of the game: now.
        GLuint fbo = 0;
        GLint before = 0;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &before);
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        const GLfloat clear[4] = {0, 0, 0, 0};
        auto touch = [&](GLuint tex, int layers) {
            for (int i = 0; i < layers; i++)
            {
                glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, tex, 0, i);
                glClearBufferfv(GL_COLOR, 0, clear);
            }
        };
        touch(TileTex, kTileLayers);
        for (int c = 0; c < kClasses; c++) touch(ClassTex[c], kClassLayers[c]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)before);
        glDeleteFramebuffers(1, &fbo);
        glFinish();
        FreeTiles.clear();
        for (int i = kTileCount - 1; i >= 0; i--) FreeTiles.push_back((uint32_t)i);
        InTiles.clear();
        ResetTransforms();
    }

    void UseClass(int c)
    {
        const int levels = 9 + c;
        glBindTexture(GL_TEXTURE_2D_ARRAY, ClassTex[c]);
        for (int l = 0; l < levels; l++)
            glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, kClassSize[c] >> l, kClassSize[c] >> l, kClassLayers[c], 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, levels - 1);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE /* TEXTURE_MAX_ANISOTROPY */, 8.0f);
        for (int i = kClassLayers[c] - 1; i >= 0; i--) FreeLayers[c].push_back((uint32_t)i);
    }

    void ResetTransforms()
    {
        Transforms.assign(12, 0.0f);
        Transforms[0] = Transforms[5] = Transforms[10] = 1.0f;   // (0: no change)
        TransformsSent = 0;
        Cache.clear();
        for (Engine& e : E) e.epoch++;
    }

    // ---- The workers: each takes pictures off the list until it is empty ----
    void Work()
    {
        uint64_t seen = 0;
        ZSTD_DCtx* z = ZSTD_createDCtx();
        for (;;)
        {
            {
                std::unique_lock<std::mutex> l(Lock);
                Wake.wait(l, [&] { return Stop || Batch != seen; });
                if (Stop) break;
                seen = Batch;
            }
            size_t done = 0;
            for (size_t i; (i = Next.fetch_add(1)) < Total;)
            {
                Decode(Jobs[i], z);
                done++;
            }
            std::lock_guard<std::mutex> l(Lock);
            Done += done;
            if (Done >= Total) Finished.notify_all();
        }
        ZSTD_freeDCtx(z);
    }

    static void Half(const std::vector<uint8_t>& from, std::vector<uint8_t>& to, int w, int h)
    {
        // (colors by how much each pixel shows, so that a cut-out edge keeps its own)
        to.resize((size_t)(w / 2) * (h / 2) * 4);
        for (int y = 0; y < h / 2; y++)
            for (int x = 0; x < w / 2; x++)
            {
                const uint8_t* a = &from[((size_t)y * 2 * w + x * 2) * 4];
                const uint8_t* q[4] = {a, a + 4, a + (size_t)w * 4, a + (size_t)w * 4 + 4};
                const int alpha = q[0][3] + q[1][3] + q[2][3] + q[3][3];
                uint8_t* o = &to[((size_t)y * (w / 2) + x) * 4];
                for (int c = 0; c < 3; c++)
                    o[c] = alpha ? (uint8_t)((q[0][c] * q[0][3] + q[1][c] * q[1][3] + q[2][c] * q[2][3] + q[3][c] * q[3][3] + alpha / 2) / alpha)
                                 : (uint8_t)((q[0][c] + q[1][c] + q[2][c] + q[3][c] + 2) / 4);
                o[3] = (uint8_t)((alpha + 2) / 4);
            }
    }

    void Decode(Job& j, ZSTD_DCtx* z)
    {
        const Picture& p = Pictures[j.picture];
        std::vector<uint8_t> packed(p.size);
        const bool tex = p.kind == 3;
        const int w = tex ? kClassSize[p.cls] : kTile, h = tex ? w : kTile * p.tiles;
        std::vector<uint8_t>& px = j.px[0];
        px.resize((size_t)w * h * 4);
        if (p.size && (!Read(Packs[p.pack], p.offset, packed.data(), packed.size()) ||
                       ZSTD_decompressDCtx(z, px.data(), px.size(), packed.data(), packed.size()) != px.size())) return;
        for (int y = 0; y < h; y++)
        {
            uint8_t* row = &px[(size_t)y * w * 4];
            for (int x = 4; x < w * 4; x++) row[x] = (uint8_t)(row[x] + row[x - 4]);
        }
        j.levels = tex ? 9 + p.cls : kTileLevels;
        // (tiles are a column of 64x64 ones: halved, none mixes with the next)
        for (int l = 1; l < j.levels; l++) Half(j.px[l - 1], j.px[l], w >> (l - 1), h >> (l - 1));
        j.ok = true;
    }

    // ---- Finding pictures ----
    static void Unpack(uint16_t c, float* o)
    {
        o[0] = (c & 31) / 31.0f;
        o[1] = (c >> 5 & 31) / 31.0f;
        o[2] = (c >> 10 & 31) / 31.0f;
    }

    // The change of colors that makes a (n of them) into b: a matrix and an addition, by least squares, held near one
    // gain for all (few colors do not say more).
    uint32_t Fit(const uint16_t* a, const uint16_t* b, int n)
    {
        if (n == 0 || !memcmp(a, b, n * 2u)) return 0;
        if ((int)(Transforms.size() / 12) >= kMaxTransforms) return 0;
        double ma[3] = {}, mb[3] = {}, aa[3][3] = {}, ab[3][3] = {}, self = 0, cross = 0;
        std::vector<std::array<float, 6>> v((size_t)n);
        for (int i = 0; i < n; i++)
        {
            Unpack(a[i], &v[i][0]);
            Unpack(b[i], &v[i][3]);
            for (int c = 0; c < 3; c++) ma[c] += v[i][c] / n, mb[c] += v[i][3 + c] / n;
        }
        for (const auto& p : v)
            for (int c = 0; c < 3; c++)
            {
                for (int d = 0; d < 3; d++) aa[c][d] += (p[c] - ma[c]) * (p[d] - ma[d]), ab[c][d] += (p[c] - ma[c]) * (p[3 + d] - mb[d]);
                self += (p[c] - ma[c]) * (p[c] - ma[c]);
                cross += (p[c] - ma[c]) * (p[3 + c] - mb[c]);
            }
        const double gain = self > 1e-4 ? std::clamp(cross / self, 0.0, 3.0) : 1.0, hold = 0.02 + 0.01 * n;
        // (aa + hold) M = ab + hold * gain, a column of M for each color of b
        double m[3][6];
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
            {
                m[r][c] = aa[r][c] + (r == c ? hold : 0.0);
                m[r][3 + c] = ab[r][c] + (r == c ? hold * gain : 0.0);
            }
        for (int i = 0; i < 3; i++)
        {
            int best = i;
            for (int r = i + 1; r < 3; r++)
                if (std::fabs(m[r][i]) > std::fabs(m[best][i])) best = r;
            std::swap(m[i], m[best]);
            const double d = m[i][i];
            for (int c = 0; c < 6; c++) m[i][c] /= d;
            for (int r = 0; r < 3; r++)
                if (r != i)
                {
                    const double k = m[r][i];
                    for (int c = 0; c < 6; c++) m[r][c] -= k * m[i][c];
                }
        }
        const uint32_t t = (uint32_t)(Transforms.size() / 12);
        for (int c = 0; c < 3; c++)
        {
            double add = mb[c];
            for (int r = 0; r < 3; r++)
            {
                Transforms.push_back((float)m[r][3 + c]);
                add -= m[r][3 + c] * ma[r];
            }
            Transforms.push_back((float)add);
        }
        return t;
    }

    // A picture by its key, in these colors (pal, by the numbers its item has).
    Found Find(uint64_t key, const uint16_t* pal, size_t palSize)
    {
        Found f;
        const auto it = ByKey.find(key);
        if (it == ByKey.end()) return f;
        const Item& item = Items[it->second];
        f.item = it->second;
        uint16_t now[1024];
        if (item.colors > 1024) return Found();
        for (int i = 0; i < item.colors; i++)
        {
            const size_t n = Colors[item.numbers + i];
            now[i] = n < palSize ? pal[n] & 0x7FFF : 0;
        }
        long best = -1;
        for (int v = 0; v < (int)item.variants.size(); v++)
        {
            const uint16_t* c = &Colors[item.variants[v].colors];
            long d = 0;
            for (int i = 0; i < item.colors; i++)
                for (int s = 0; s < 15; s += 5)
                {
                    const int x = (c[i] >> s & 31) - (now[i] >> s & 31);
                    d += x * x;
                }
            if (best < 0 || d < best) best = d, f.variant = v;
        }
        if (best > 0) f.transform = Fit(&Colors[item.variants[f.variant].colors], now, item.colors);
        return f;
    }

    // The one of its pictures that is on now.
    const Picture& Now(const Found& f) const
    {
        const Item& it = Items[f.item];
        return Pictures[it.variants[f.variant].picture + (it.loop ? Clock[it.loop] * it.frames >> 8 : 0)];
    }

    // Its tiles (or layer) on the GPU, asked for if they are not there: a loop's all at once. False: no room.
    bool Want(const Found& f)
    {
        const Item& it = Items[f.item];
        const uint32_t first = it.variants[f.variant].picture;
        for (uint32_t i = first; i < first + it.frames; i++) Pictures[i].used = Frame;
        for (uint32_t i = first; i < first + it.frames; i++)
            if (!WantPicture(i)) return false;
        return true;
    }

    bool WantPicture(uint32_t number)
    {
        Picture& p = Pictures[number];
        if (!p.slots.empty()) return true;
        const bool tex = p.kind == 3;
        const size_t need = p.tiles;
        std::vector<uint32_t>& pool = tex ? FreeLayers[p.cls] : FreeTiles;
        std::vector<uint32_t>& held = tex ? InTextures[p.cls] : InTiles;
        for (uint64_t age : {600, 60, 2})
        {
            if (pool.size() >= need) break;
            size_t keep = 0;
            for (const uint32_t h : held)
            {
                Picture& o = Pictures[h];
                if (o.used + age <= Frame)
                {
                    pool.insert(pool.end(), o.slots.begin(), o.slots.end());
                    o.slots.clear();
                }
                else held[keep++] = h;
            }
            held.resize(keep);
        }
        if (pool.size() < need) { NoRoom++; return false; }
        p.slots.assign(pool.end() - need, pool.end());
        pool.resize(pool.size() - need);
        held.push_back(number);
        Job j;
        j.picture = number;
        Jobs.push_back(std::move(j));
        return true;
    }

    // The same from the cache: by the picture and all of its palette.
    const Found& Get(uint64_t key, uint64_t palHash, const uint16_t* pal, size_t palSize)
    {
        Found& f = Cache.try_emplace(Mix(key, palHash)).first->second;
        if (f.frame == 0) f = Find(key, pal, palSize);
        if (f.frame != Frame)
        {
            f.frame = Frame;
            if (f.item < 0)
                if (Missing.size() < 100000)
                {
                    Miss& m = Missing.try_emplace(key, Miss{(long)Frame, 0, 0, palSize}).first->second;
                    m.last = (long)Frame;
                    m.frames++;
                }
        }
        return f;
    }

    void Load()
    {
        if (Jobs.empty()) return;
        const auto t0 = std::chrono::steady_clock::now();
        {
            std::lock_guard<std::mutex> l(Lock);
            Next = 0;
            Done = 0;
            Total = Jobs.size();
            Batch++;
        }
        Wake.notify_all();
        {
            std::unique_lock<std::mutex> l(Lock);
            Finished.wait(l, [&] { return Done >= Total; });
            Total = 0;
        }
        // All of them in one buffer, from which the GPU takes them itself: thousands of small ones one by one keep the driver waiting.
        size_t bytes = 0;
        for (const Job& j : Jobs)
            if (j.ok)
                for (int l = 0; l < j.levels; l++) bytes += j.px[l].size();
        if (!UploadBuf) glGenBuffers(1, &UploadBuf);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, UploadBuf);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, (GLsizeiptr)std::max<size_t>(bytes, 4), nullptr, GL_STREAM_DRAW);
        uint8_t* to = bytes ? (uint8_t*)glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, 0, (GLsizeiptr)bytes, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT) : nullptr;
        if (to)
        {
            size_t at = 0;
            for (Job& j : Jobs)
                if (j.ok)
                    for (int l = 0; l < j.levels; l++)
                    {
                        memcpy(to + at, j.px[l].data(), j.px[l].size());
                        j.at[l] = (const uint8_t*)at;
                        at += j.px[l].size();
                    }
            glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
        }
        else
        {
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            for (Job& j : Jobs)
                for (int l = 0; l < j.levels; l++) j.at[l] = j.px[l].data();
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        for (const Job& j : Jobs)
        {
            const Picture& p = Pictures[j.picture];
            if (!j.ok) continue;
            if (p.kind == 3)
            {
                glBindTexture(GL_TEXTURE_2D_ARRAY, ClassTex[p.cls]);
                for (int l = 0; l < j.levels; l++)
                    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, (GLint)p.slots[0], kClassSize[p.cls] >> l, kClassSize[p.cls] >> l, 1,
                                    GL_RGBA, GL_UNSIGNED_BYTE, j.at[l]);
                LoadedTex++;
                continue;
            }
            glBindTexture(GL_TEXTURE_2D_ARRAY, TileTex);
            for (size_t i = 0; i < p.slots.size(); i++)
                for (int l = 0; l < kTileLevels; l++)
                {
                    const int s = kTile >> l;
                    const uint32_t t = p.slots[i];
                    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, (GLint)(t % 32) * s, (GLint)(t / 32 % 32) * s, (GLint)(t / kLayerTiles), s, s, 1,
                                    GL_RGBA, GL_UNSIGNED_BYTE, j.at[l] + i * s * s * 4);
                }
            Loaded += (long)p.slots.size();
        }
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        Jobs.clear();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        LoadMs += ms;
        WorstMs = std::max(WorstMs, ms);
    }

    // ---- The 2D engines ----
    void Look(Engine& e, const EngineState& s, const std::vector<uint16_t>& pal)
    {
        if (e.vram.size() != s.bgVram.size())
        {
            e.vram.assign(s.bgVram.size(), 0);
            e.key8.assign(s.bgVram.size() / 64, 0);
            e.key4.assign(s.bgVram.size() / 32, 0);
            e.map.assign(kMapSize, 0);
            e.stamp.assign(kMapSize, 0);
            e.spr.assign(128 * 64, 0);
            e.epoch = 0;
        }
        for (size_t i = 0; i < e.key8.size(); i += 32)
        {
            if (!memcmp(&e.vram[i * 64], &s.bgVram[i * 64], 2048)) continue;
            for (size_t k = i; k < i + 32; k++)
                if (memcmp(&e.vram[k * 64], &s.bgVram[k * 64], 64)) e.key8[k] = e.key4[k * 2] = e.key4[k * 2 + 1] = 0;
            memcpy(&e.vram[i * 64], &s.bgVram[i * 64], 2048);
        }
        if (e.pal != pal)
        {
            const bool first = e.pal.empty();
            e.palHash.resize(kPalRows);
            e.palAge.resize(kPalRows);
            for (int i = 0; i < kPalRows; i++)
            {
                // (16 a row of the std palettes; 256 a row of the extended ones: 64 BG, 16 OBJ; the std ones whole)
                const size_t at = i < 32 ? i * 16 : i < 112 ? 512 + (i - 32) * 256 : (i - 112) * 256, n = i < 32 ? 16 : 256;
                if (!first && !memcmp(&e.pal[at], &pal[at], n * 2)) continue;
                e.palHash[i] = Hash((const uint8_t*)&pal[at], n * 2, 7);
                e.palAge[i] = 0;
            }
            e.pal = pal;
        }
        for (uint32_t& a : e.palAge) a++;
    }

    static bool Flat(const uint8_t* px, int n)
    {
        for (int i = 1; i < n; i++)
            if (px[i] != px[0]) return false;
        return true;
    }

    uint64_t KeyOf(Engine& e, uint32_t addr, bool c256)
    {
        std::vector<uint64_t>& keys = c256 ? e.key8 : e.key4;
        const size_t at = addr / (c256 ? 64 : 32);
        if (at >= keys.size()) return 1;
        uint64_t& k = keys[at];
        if (k) return k;
        uint8_t px[64];
        if (c256) memcpy(px, &e.vram[addr], 64);
        else
            for (int i = 0; i < 32; i++) px[i * 2] = e.vram[addr + i] & 15, px[i * 2 + 1] = e.vram[addr + i] >> 4;
        return k = Flat(px, 64) ? 1 : CharKey(px);
    }

    void Backgrounds(int n, const EngineState& s, const LevelLayer* level)
    {
        Engine& e = E[n];
        const uint32_t vmask = n ? 0x1FFFF : 0x7FFFF;
        if (++e.epoch == 0) e.epoch = 1;
        // What each BG draws from, by what most lines say (a line that says otherwise shows the game's own pictures).
        for (int b = 0; b < 4; b++)
        {
            struct Cfg { uint32_t disp, cnt; int lines; };
            std::vector<Cfg> cfgs;
            for (const LineState& l : s.lines)
            {
                if (!(l.dispCnt & (0x100u << b)) || (l.dispCnt & 0x80) || ((l.dispCnt >> 16) & 3) != 1) continue;
                if (b == 0 && n == 0 && (l.dispCnt & 8)) continue;                        // (the 3D layer)
                const uint32_t disp = l.dispCnt & 0x7F000007u, cnt = l.bgCnt[b] & 0xFFBCu;
                auto at = std::find_if(cfgs.begin(), cfgs.end(), [&](const Cfg& c) { return c.disp == disp && c.cnt == cnt; });
                if (at == cfgs.end()) cfgs.push_back({disp, cnt, 1});
                else at->lines++;
            }
            std::stable_sort(cfgs.begin(), cfgs.end(), [](const Cfg& x, const Cfg& y) { return x.lines > y.lines; });
            e.base[b] = -1;
            for (const Cfg& c : cfgs)
            {
                const uint32_t mode = c.disp & 7;
                const uint32_t tiles = ((c.cnt & 0x3C) << 12) + (n ? 0 : (c.disp & 0x07000000u) >> 8);
                const uint32_t maps = ((c.cnt & 0x1F00) << 3) + (n ? 0 : (c.disp & 0x38000000u) >> 11);
                if (e.base[b] >= 0 && e.base[b] != (int)tiles) continue;
                const bool extended = (b == 3 && mode >= 3 && mode <= 5) || (b == 2 && mode == 5);
                const bool affine = !extended && ((b == 3 && (mode == 1 || mode == 2)) || (b == 2 && (mode == 2 || mode == 4)));
                if (mode >= 6 || (extended && (c.cnt & 0x80))) continue;                  // (bitmaps)
                const bool c256 = extended || affine || (c.cnt & 0x80);
                const bool extPal = c256 && !affine && (c.disp & 0x40000000u);
                const int slot = !extended && b < 2 && (c.cnt & 0x2000) ? 2 + b : b;
                e.base[b] = (int)tiles;
                auto need = [&](uint32_t entry) {
                    const uint32_t ch = entry & 0x3FF, row = c256 && !extPal ? 0 : entry >> 12;
                    const uint32_t at = (uint32_t)b * 16384 + row * 1024 + ch;
                    if (e.stamp[at] == e.epoch) return;
                    e.stamp[at] = e.epoch;
                    const uint64_t key = KeyOf(e, (tiles + ch * (c256 ? 64 : 32)) & vmask, c256);
                    uint32_t v = 0;
                    if (key != 1)
                    {
                        const int ph = extPal ? 32 + slot * 16 + (int)row : c256 ? 112 : (int)row;
                        const uint16_t* p = &e.pal[extPal ? 512 + slot * 4096 + row * 256 : c256 ? 0 : row * 16];
                        const Found& f = Get(key, e.palHash[ph], p, c256 ? 256 : 16);
                        if (f.item < 0) Fresh(e, key, ph);
                        if (f.item >= 0 && Want(f)) v = (Now(f).slots[0] + 1) | f.transform << 16;
                    }
                    if (e.map[at] != v)
                    {
                        e.map[at] = v;
                        e.mapSent = false;
                    }
                };
                auto entry16 = [&](uint32_t a) { return (uint32_t)(e.vram[a & vmask] | e.vram[(a + 1) & vmask] << 8); };
                if (n == 0 && level && level->bg == b)
                    for (uint16_t t : level->entries) need(t);
                else if (affine)
                {
                    const uint32_t side = 16u << ((c.cnt >> 14) & 3);
                    for (uint32_t i = 0; i < side * side; i++) need(e.vram[(maps + i) & vmask]);
                }
                else
                {
                    uint32_t count = 1024;
                    if (extended) count = 256u << (2 * ((c.cnt >> 14) & 3));
                    else count <<= ((c.cnt >> 14) & 1) + ((c.cnt >> 15) & 1);
                    for (uint32_t i = 0; i < count; i++) need(entry16(maps + i * 2));
                }
            }
        }
    }

    // ---- A level's terrain, by whole blocks ----
    // What the blocks around the camera are drawn as. A look can be several blocks wide and high, and which part of it a block shows
    // is up to its place in the level; a thing that is larger than a block needs room for all of it (tools/elements/ground.py: Look).
    void Blocks(const EngineState& s, const LevelLayer* level)
    {
        GroundAt[2] = GroundAt[3] = 0;
        Engine& e = E[0];
        if (!level || Looks.empty() || e.base[level->bg] < 0) return;
        const uint32_t tiles = (uint32_t)e.base[level->bg], disp = s.lines[96].dispCnt;
        const bool extPal = disp & 0x40000000u;
        const LevelLayer& l = *level;
        const size_t types = l.entries.size() / 4, chunks = l.chunks.size() / 256;
        if (Kinds.size() < types) Kinds.resize(types);
        if (++GroundEpoch == 0) GroundEpoch = 1;
        const int x0 = (l.cameraX >> 4) + 8 - kGroundW / 2, y0 = (l.cameraY >> 4) + 6 - kGroundH / 2;

        auto kind = [&](uint32_t t) -> const Kind& {
            Kind& k = Kinds[t];
            if (k.epoch == GroundEpoch) return k;
            k.epoch = GroundEpoch;
            k.look = -1;
            const uint16_t* entry = &l.entries[t * 4];
            uint64_t key[4], colors = 5;
            for (int i = 0; i < 4; i++)
            {
                const uint32_t at = (tiles + (entry[i] & 0x3FFu) * 64) & 0x7FFFF;
                key[i] = KeyOf(e, at, true);
                if (key[i] == 1) key[i] = 2u + (at < e.vram.size() ? e.vram[at] : 0);
                key[i] ^= entry[i] >> 10 & 3;
                colors = Mix(colors, e.palHash[extPal ? 32 + l.bg * 16 + (entry[i] >> 12) : 112]);
            }
            const uint64_t block = BlockKey(t, key);
            Found& f = Cache.try_emplace(Mix(block, colors)).first->second;
            if (f.frame == 0 && ByKey.count(block))
            {
                uint16_t pal[4 * 256];
                for (int i = 0; i < 4; i++) memcpy(pal + i * 256, &e.pal[extPal ? 512 + l.bg * 4096 + (entry[i] >> 12) * 256 : 0], 512);
                f = Find(block, pal, 4 * 256);
            }
            f.frame = Frame;
            if (f.item < 0) return k;
            k.look = (int32_t)Items[f.item].variants[f.variant].picture;
            k.transform = f.transform;
            return k;
        };
        auto at = [&](int x, int y) -> const Kind* {
            if (l.loopMask != 0xFFFF) x = (x * 16 & l.loopMask) >> 4;
            if (x < 0 || y < 0 || x >= 512 || y >= 256) return nullptr;
            const size_t c = l.chunkTable[(y >> 4) * 32 + (x >> 4)];
            if (c >= chunks) return nullptr;
            const uint32_t t = l.chunks[c * 256 + (y & 15) * 16 + (x & 15)];
            if (t < 0x100 || t >= types) return nullptr;       // (the ones all levels have are not among them)
            const Kind& k = kind(t);
            return k.look >= 0 ? &k : nullptr;
        };
        auto room = [&](int x, int y, const BlockLook& look, int32_t number) {
            const int u = x % look.w, v = y % look.h, thing = look.things[v * look.w + u];
            if (!thing) return true;
            for (const auto& [pu, pv] : look.parts[thing])
            {
                const Kind* k = at(x - u + pu, y - v + pv);
                if (!k || k->look != number) return false;
                if (look.under.empty()) continue;
                k = at(x - u + pu, y - v + pv - 1);
                if (k && Looks[k->look].top) return false;
            }
            return true;
        };

        Ground.assign(kGroundSize, 0);
        bool any = false;
        for (int j = 0; j < kGroundH; j++)
            for (int i = 0; i < kGroundW; i++)
            {
                const int x = x0 + i, y = y0 + j;
                if (x < 0 || y < 0) continue;
                const Kind* k = at(x, y);
                if (!k) continue;
                const BlockLook& look = Looks[k->look];
                const int u = x % look.w, v = y % look.h;
                int32_t picture;
                const Kind* above = look.under.empty() ? nullptr : at(x, y - 1);
                if (above && Looks[above->look].top && room(x, y - 1, Looks[above->look], above->look)) picture = look.under[u];
                else picture = (room(x, y, look, k->look) ? look.main : look.other)[v * look.w + u];
                uint32_t* out = &Ground[((size_t)j * kGroundW + i) * 4];
                any = true;
                if (picture < 0)
                {
                    for (int q = 0; q < 4; q++) out[q] = 0xFFFFFFFFu;
                    continue;
                }
                Pictures[picture].used = Frame;
                if (!WantPicture((uint32_t)picture)) continue;
                for (int q = 0; q < 4; q++) out[q] = (Pictures[picture].slots[q] + 1) | k->transform << 16;
            }
        if (!any) return;
        GroundAt[0] = x0;
        GroundAt[1] = y0;
        GroundAt[2] = kGroundW;
        GroundAt[3] = kGroundH;
    }

    void Sprites(int n, const EngineState& s, bool send)
    {
        Engine& e = E[n];
        const uint16_t* oam = (const uint16_t*)s.oam;
        const uint32_t vmask = (uint32_t)s.objVram.size() - 1, disp = s.lines[0].dispCnt;
        for (int i = 0; i < 128; i++)
        {
            const uint32_t a0 = oam[i * 4], a1 = oam[i * 4 + 1], a2 = oam[i * 4 + 2];
            uint32_t* out = &e.spr[i * 64];
            if ((!(a0 & 0x100) && (a0 & 0x200)) || ((a0 >> 10) & 3) >= 2) { out[0] = 0; continue; }
            const int size = (a0 >> 14) | ((a1 & 0xC000) >> 12), w = kSpriteW[size], h = kSpriteH[size];
            uint8_t px[4096];
            const bool c256 = a0 & 0x2000;
            SpritePixels(s, disp, vmask, a2 & 0x3FF, w, h, c256, px);
            bool empty = true;
            for (int k = 0; k < w * h && empty; k++) empty = !px[k];
            if (empty) { memset(out, 0, (w * h / 64) * 4); continue; }
            const bool extPal = c256 && (disp & 0x80000000u);
            const int row = a2 >> 12;
            const uint16_t* p = &e.pal[extPal ? 16896 + row * 256 : c256 ? 256 : 256 + row * 16];
            const int ph = extPal ? 96 + row : c256 ? 113 : 16 + row;
            const uint64_t key = SpriteKey(px, w, h);
            const Found& f = Get(key, e.palHash[ph], p, c256 ? 256 : 16);
            if (f.item < 0) Fresh(e, key, ph);
            const bool have = f.item >= 0 && Want(f);
            const Picture* now = have ? &Now(f) : nullptr;
            for (int k = 0; k < w * h / 64; k++) out[k] = have ? (now->slots[k] + 1) | f.transform << 16 : 0;
        }
        if (!send) return;
        glBindBuffer(GL_TEXTURE_BUFFER, SprBuf[n]);
        glBufferData(GL_TEXTURE_BUFFER, 128 * 64 * 4, e.spr.data(), GL_DYNAMIC_DRAW);
    }

    static void SpritePixels(const EngineState& s, uint32_t disp, uint32_t vmask, uint32_t number, int w, int h, bool c256, uint8_t* px)
    {
        for (int ty = 0; ty < h / 8; ty++)
            for (int tx = 0; tx < w / 8; tx++)
            {
                const uint32_t tile = disp & 0x10 ? (number << ((disp >> 20) & 3)) + ((uint32_t)(ty * (w / 8)) << (c256 ? 1 : 0)) : number + ty * 32u;
                const uint32_t at = tile * 32 + tx * (c256 ? 64 : 32);
                for (int y = 0; y < 8; y++)
                {
                    uint8_t* o = px + (ty * 8 + y) * w + tx * 8;
                    for (int x = 0; x < 8; x++)
                        o[x] = c256 ? s.objVram[(at + y * 8 + x) & vmask] : s.objVram[(at + y * 4 + x / 2) & vmask] >> (x & 1 ? 4 : 0) & 15;
                }
            }
    }

    // ---- The 3D textures ----
    static uint32_t Shape(uint32_t param) { return param & 0x3FF0FFFFu; }

    // A texture's data in the texture memory: its bytes, for a compressed one its second part too.
    static bool Data(const Frame3D& f, uint32_t param, const uint8_t*& a, size_t& an, const uint8_t*& b, size_t& bn)
    {
        const int format = param >> 26 & 7;
        const size_t texels = (size_t)(8 << (param >> 20 & 7)) * (8 << (param >> 23 & 7)), at = (size_t)(param & 0xFFFF) << 3;
        static const int kBits[8] = {0, 8, 2, 4, 8, 2, 8, 16};
        if (!format) return false;
        an = texels * kBits[format] / 8;
        b = nullptr;
        bn = 0;
        if (at + an > f.Texture.size()) return false;
        a = &f.Texture[at];
        if (format == 5)
        {
            size_t at2 = 0x20000 + ((at & 0x1FFFC) >> 1);
            if (at >= 0x40000) at2 += 0x10000;
            bn = an / 2;
            if (at2 + bn > f.Texture.size()) return false;
            b = &f.Texture[at2];
        }
        return true;
    }

    static uint64_t TextureKey(uint32_t param, const uint8_t* a, size_t an, const uint8_t* b, size_t bn)
    {
        uint64_t h = Hash(a, an, 3 | (uint64_t)(param >> 20 & 0x1FF) << 8 | (uint64_t)(param >> 29 & 1) << 20);
        return bn ? Hash(b, bn, h) : h;
    }

    static size_t PaletteAt(uint32_t param, uint32_t pal) { return (size_t)pal << ((param >> 26 & 7) == 2 ? 2 : 3); }

    void Scene(const Frame3D& f)
    {
        TexNow.clear();
        if (!f.valid || f.Texture.empty()) return;
        std::unordered_map<uint32_t, uint64_t> keys;
        const uint16_t* colors = (const uint16_t*)f.TexPal.data();
        const size_t colorCount = f.TexPal.size() / 2;
        for (const melonDS::Polygon* p : f.RenderPolygonRAM)
        {
            if (!p || !(p->TexParam >> 26 & 7)) continue;
            const uint32_t shape = Shape(p->TexParam);
            const uint64_t id = (uint64_t)p->TexPalette << 32 | shape;
            if (TexNow.count(id)) continue;
            TexNow[id] = 0;
            const uint8_t *a, *b;
            size_t an, bn;
            if (!Data(f, shape, a, an, b, bn)) continue;
            auto [k, fresh] = keys.try_emplace(shape, 0);
            if (fresh) k->second = TextureKey(shape, a, an, b, bn);
            const size_t at = PaletteAt(shape, p->TexPalette);
            if (at >= colorCount) continue;
            const uint16_t* pal = colors + at;
            const size_t left = colorCount - at;
            const auto it = ByKey.find(k->second);
            uint64_t palHash = 0;
            if (it != ByKey.end())
            {
                const Item& item = Items[it->second];
                for (int i = 0; i < item.colors; i++)
                {
                    const size_t n = Colors[item.numbers + i];
                    palHash = Mix(palHash, n < left ? pal[n] & 0x7FFF : 0);
                }
            }
            const Found& found = Get(k->second, palHash, pal, left);
            if (found.item < 0) DumpTexture(k->second, shape, a, an, b, bn, pal, left);
            if (found.item < 0 || !Want(found)) continue;
            const Item& item = Items[found.item];
            TexNow[id] = 0x80000000u | (item.loop == kLiquid ? 0x40000000u : 0) | (uint32_t)item.cls << 28 | Now(found).slots[0] << 16 | found.transform;
        }
    }

    // ---- The dump ----
    void Write(const std::string& name, const std::vector<uint8_t>& raw)
    {
        std::vector<uint8_t> z(ZSTD_compressBound(raw.size()));
        z.resize(ZSTD_compress(z.data(), z.size(), raw.data(), raw.size(), 3));
        const std::string path = DumpDir + "/" + name;
        if (FILE* o = fopen(path.c_str(), "wb"))
        {
            fwrite(z.data(), 1, z.size(), o);
            fclose(o);
        }
        else fprintf(stderr, "textures: error: could not write %s\n", path.c_str());
    }

    // A picture of an engine that the pack does not have, in colors that have stopped changing (a fade's are not its own).
    void Fresh(Engine& e, uint64_t key, int palRow)
    {
        if (!DumpDir.empty() && e.palAge[palRow] >= kSteady && Dumped.insert(Mix(key, e.palHash[palRow])).second) e.fresh = true;
    }

    // All an engine draws from (tools/textures/dump.py reads it).
    void DumpState(int n, const render::Frame& f)
    {
        const Engine& e = E[n];
        const EngineState& s = f.engine[n];
        std::vector<uint8_t> o;
        auto put = [&](const void* p, size_t c) { o.insert(o.end(), (const uint8_t*)p, (const uint8_t*)p + c); };
        auto num = [&](uint32_t v) { put(&v, 4); };
        put("NSMBDS01", 8);
        num((uint32_t)n);
        num((uint32_t)f.number);
        for (const LineState& l : s.lines)
        {
            num(l.dispCnt);
            put(l.bgCnt, 8);
            put(l.bgXPos, 8);
            put(l.bgYPos, 8);
        }
        put(e.palAge.data(), kPalRows * 4);
        put(e.pal.data(), kPalSize * 2);
        put(s.oam, 1024);
        for (const game::SpriteOwner& w : s.owners)
        {
            num(w.owner);
            put(&w.x, 2);
            put(&w.y, 2);
            num(w.picture);
        }
        num((uint32_t)s.bgVram.size());
        put(s.bgVram.data(), s.bgVram.size());
        num((uint32_t)s.objVram.size());
        put(s.objVram.data(), s.objVram.size());
        const LevelLayer& l = f.level;
        const bool level = n == 0 && l.bg >= 0;
        num(level ? (uint32_t)l.bg : 0xFFFFFFFFu);
        if (level)
        {
            put(l.chunkTable, 512);
            num((uint32_t)l.chunks.size());
            put(l.chunks.data(), l.chunks.size() * 2);
            num((uint32_t)l.entries.size());
            put(l.entries.data(), l.entries.size() * 2);
        }
        char name[32];
        snprintf(name, sizeof name, "%06d-%d.st", DumpCount++, n);
        Write(name, o);
    }

    void DumpTexture(uint64_t key, uint32_t param, const uint8_t* a, size_t an, const uint8_t* b, size_t bn, const uint16_t* pal, size_t left)
    {
        if (DumpDir.empty()) return;
        static const int kColors[8] = {0, 32, 4, 16, 256, 0, 8, 0};
        const int format = param >> 26 & 7;
        const size_t own = std::min<size_t>(left, format == 5 ? 4096 : kColors[format]);
        if (!Dumped.insert(Mix(key, format == 5 ? 0 : Hash((const uint8_t*)pal, own * 2, 7))).second) return;
        std::vector<uint8_t> o;
        auto put = [&](const void* p, size_t c) { o.insert(o.end(), (const uint8_t*)p, (const uint8_t*)p + c); };
        const uint32_t head[4] = {param, (uint32_t)an, (uint32_t)bn, (uint32_t)own};
        put("NSMBDT01", 8);
        put(head, 16);
        put(a, an);
        if (bn) put(b, bn);
        put(pal, own * 2);
        char name[32];
        snprintf(name, sizeof name, "%06d.tx", DumpCount++);
        Write(name, o);
    }

    void Prepare(const render::Frame& f)
    {
        if (!Open_ && DumpDir.empty()) return;
        Frame++;
        for (int i = 1; i < 5; i++) Clock[i] = f.loops[i - 1];
        if (Cache.size() > 200000 || Transforms.size() / 12 > kMaxTransforms - 8000) ResetTransforms();
        std::vector<uint16_t> pal(kPalSize);
        for (int n = 0; n < 2; n++)
        {
            const EngineState& s = f.engine[n];
            if (s.bgVram.empty()) continue;
            memcpy(pal.data(), s.palette, 1024);
            memcpy(pal.data() + 512, s.bgExtPal.data(), 32 * 1024);
            memcpy(pal.data() + 512 + 16384, s.objExtPal.data(), 8 * 1024);
            Look(E[n], s, pal);
            Backgrounds(n, s, n == 0 && f.level.bg >= 0 ? &f.level : nullptr);
            if (n == 0) Blocks(s, f.level.bg >= 0 ? &f.level : nullptr);
            Sprites(n, s, Open_);
            if (E[n].fresh) DumpState(n, f);
            E[n].fresh = false;
        }
        Scene(f.three);
        if (!Open_) return;
        Load();
        for (int n = 0; n < 2; n++)
        {
            if (E[n].mapSent || E[n].map.empty()) continue;
            glBindBuffer(GL_TEXTURE_BUFFER, MapBuf[n]);
            glBufferData(GL_TEXTURE_BUFFER, kMapBytes, nullptr, GL_DYNAMIC_DRAW);
            glBufferSubData(GL_TEXTURE_BUFFER, 0, kMapSize * 4, E[n].map.data());
            E[n].mapSent = true;
            if (n == 0) GroundSent.clear();
        }
        if (GroundAt[2] && Ground != GroundSent)
        {
            glBindBuffer(GL_TEXTURE_BUFFER, MapBuf[0]);
            glBufferSubData(GL_TEXTURE_BUFFER, kMapSize * 4, kGroundSize * 4, Ground.data());
            GroundSent = Ground;
        }
        if (TransformsSent < Transforms.size())
        {
            glBindBuffer(GL_TEXTURE_BUFFER, XfBuf);
            glBufferSubData(GL_TEXTURE_BUFFER, TransformsSent * 4, (Transforms.size() - TransformsSent) * 4, Transforms.data() + TransformsSent);
            TransformsSent = Transforms.size();
        }
    }
};

HdTextures::HdTextures() : I(new Impl) {}
HdTextures::~HdTextures() = default;
bool HdTextures::Open(const std::string& path, const std::string& elements, bool inMemory, std::string& why)
{
    I->CloseAll();
    if (I->OpenPacks(path, elements, inMemory, why)) return true;
    I->CloseAll();
    return false;
}
void HdTextures::Close() { I->CloseAll(); }
void HdTextures::AddSprite(const uint8_t* px, int w, int h, const Coloring* colorings, int count, size_t stride)
{
    if (I->Open_) I->AddSprite(px, w, h, colorings, count, stride);
}
bool HdTextures::IsOpen() const { return I->Open_; }
bool HdTextures::HasElements() const { return I->Open_ && I->Packs[1].length; }
unsigned HdTextures::HudSheet() const { return I->Open_ ? I->HudTex : 0; }
void HdTextures::SetDump(const std::string& dir) { I->DumpDir = dir; }
void HdTextures::Prepare(const Frame& f) { I->Prepare(f); }
unsigned HdTextures::MapTexture(int engine) const { return I->MapTex[engine]; }
unsigned HdTextures::SpriteTexture(int engine) const { return I->SprTex[engine]; }
const int* HdTextures::TileBase(int engine) const { return I->E[engine].base; }
unsigned HdTextures::Tiles() const { return I->TileTex; }
const int* HdTextures::GroundPlace() const { return I->GroundAt; }
unsigned HdTextures::Transforms() const { return I->XfTex; }
unsigned HdTextures::Textures(int c) const { return I->ClassTex[c]; }
uint32_t HdTextures::Texture(uint32_t texParam, uint32_t texPalette) const
{
    const auto it = I->TexNow.find((uint64_t)texPalette << 32 | Impl::Shape(texParam));
    return it == I->TexNow.end() ? 0 : it->second;
}

std::string HdTextures::Report()
{
    Impl& i = *I;
    if (!i.Open_) return "";
    size_t textures = 0;
    for (const auto& c : i.InTextures) textures += c.size();
    char b[256];
    snprintf(b, sizeof b, "%ld tiles and %ld 3D textures read (%.0f ms, at most %.1f at once), %zu and %zu in use, %zu pictures not in the pack%s",
             i.Loaded, i.LoadedTex, i.LoadMs, i.WorstMs, (size_t)kTileCount - i.FreeTiles.size(), textures, i.Missing.size(),
             i.NoRoom ? ", no room for some" : "");
    if (!i.DumpDir.empty())
        if (FILE* f = fopen((i.DumpDir + "/missing.txt").c_str(), "w"))
        {
            // (its key, the first picture with it, the last, how many colorings and pictures, the colors of its palette)
            for (const auto& [key, m] : i.Missing)
                fprintf(f, "%016llx %ld %ld %ld %zu\n", (unsigned long long)key, m.first, m.last, m.frames, m.palSize);
            fclose(f);
        }
    i.Loaded = i.LoadedTex = i.NoRoom = 0;
    i.LoadMs = i.WorstMs = 0;
    return b;
}
}
