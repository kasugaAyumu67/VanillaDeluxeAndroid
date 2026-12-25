// A character's sounds and words (character.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "character.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "SPU.h"
#include "look.h"

namespace character
{
namespace
{
template <class T> bool Take(const std::vector<uint8_t>& d, size_t& at, T& to)
{
    if (at > d.size() || d.size() - at < sizeof(T)) return false;
    memcpy(&to, d.data() + at, sizeof(T));
    at += sizeof(T);
    return true;
}

// tools/characters/voice.py: pack.
std::shared_ptr<const melonDS::SoundSwaps> ReadSounds(const std::vector<uint8_t>& d, bool& jumps)
{
    auto out = std::make_shared<melonDS::SoundSwaps>();
    size_t at = 0;
    uint32_t sounds = 0, swaps = 0, jump = 0;
    if (!Take(d, at, sounds) || !Take(d, at, swaps) || !Take(d, at, jump) || sounds > 1000 || swaps > 1000) return nullptr;
    for (uint32_t i = 0; i < swaps; i++)
    {
        uint64_t key;
        int32_t sound;
        uint32_t hold;
        if (!Take(d, at, key) || !Take(d, at, sound) || !Take(d, at, hold) || sound >= (int32_t)sounds) return nullptr;
        out->Swaps[key] = {sound, hold};
    }
    for (uint32_t i = 0; i < sounds; i++)
    {
        uint32_t rate, n;
        if (!Take(d, at, rate) || !Take(d, at, n) || !rate || (d.size() - at) / 2 < n) return nullptr;
        melonDS::SoundSwaps::Sound& s = out->Sounds.emplace_back();
        s.Rate = rate;
        s.Samples.resize(n);
        if (n) memcpy(s.Samples.data(), d.data() + at, (size_t)n * 2);
        at += (size_t)n * 2;
    }
    jumps = jump != 0;
    return out;
}

// ---- the game's files

uint32_t Get32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

// Where a file is: from its first byte to the one after its last. By its name alone: no two of these are the same.
bool FindFile(const uint8_t* rom, size_t size, const std::string& name, uint32_t& first, uint32_t& end)
{
    if (size < 0x200) return false;
    const uint32_t names = Get32(rom + 0x40), namesSize = Get32(rom + 0x44), places = Get32(rom + 0x48), placesSize = Get32(rom + 0x4C);
    if ((uint64_t)names + namesSize > size || (uint64_t)places + placesSize > size || namesSize < 8) return false;
    const uint8_t* table = rom + names;
    const uint32_t folders = table[6] | table[7] << 8;
    if ((uint64_t)folders * 8 > namesSize) return false;
    for (uint32_t f = 0; f < folders; f++)
    {
        uint32_t at = Get32(table + f * 8), id = table[f * 8 + 4] | table[f * 8 + 5] << 8;
        while (at < namesSize && table[at])
        {
            const uint32_t n = table[at] & 127, folder = table[at] & 128;
            if (at + 1 + n > namesSize) return false;
            if (!folder && n == name.size() && !memcmp(table + at + 1, name.data(), n))
            {
                if ((uint64_t)id * 8 + 8 > placesSize) return false;
                first = Get32(rom + places + id * 8);
                end = Get32(rom + places + id * 8 + 4);
                return first <= end && end <= size;
            }
            if (!folder) id++;
            at += 1 + n + (folder ? 2 : 0);
        }
    }
    return false;
}

// Nintendo's LZ77 (type 0x10), as small as it can get: what is loaded straight into video memory may not copy from the byte before.
std::vector<uint8_t> Pack(const std::vector<uint8_t>& d)
{
    const int n = (int)d.size();
    std::vector<int> length(n), from(n), cost(n + 1, 0);
    for (int i = n - 1; i >= 0; i--)
    {
        int best = 0;
        for (int back = 2; back <= std::min(i, 4096); back++)
        {
            int l = 0;
            while (l < 18 && i + l < n && d[i + l] == d[i + l - back]) l++;
            if (l > best) best = l, from[i] = back;
            if (best == 18) break;
        }
        cost[i] = cost[i + 1] + 9;
        length[i] = 1;
        for (int l = 3; l <= best; l++)
            if (cost[i + l] + 17 < cost[i]) cost[i] = cost[i + l] + 17, length[i] = l;
    }
    std::vector<uint8_t> out = {0x10, (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)(n >> 16)};
    size_t flags = 0;
    int bit = 0;
    for (int i = 0; i < n; bit++)
    {
        if (bit % 8 == 0) flags = out.size(), out.push_back(0);
        if (length[i] == 1) out.push_back(d[i++]);
        else
        {
            const int l = length[i], back = from[i] - 1;
            out[flags] |= 0x80 >> bit % 8;
            out.push_back((uint8_t)((l - 3) << 4 | back >> 8));
            out.push_back((uint8_t)back);
            i += l;
        }
    }
    return out;
}

std::vector<uint8_t> Unpack(const uint8_t* d, size_t size)
{
    std::vector<uint8_t> out;
    if (size < 4 || d[0] != 0x10) return out;
    const size_t whole = Get32(d) >> 8;
    size_t at = 4;
    while (out.size() < whole)
    {
        if (at >= size) return {};
        const uint8_t flags = d[at++];
        for (int bit = 0; bit < 8 && out.size() < whole; bit++)
        {
            if (!(flags & 0x80 >> bit))
            {
                if (at >= size) return {};
                out.push_back(d[at++]);
                continue;
            }
            if (at + 2 > size) return {};
            const size_t back = ((d[at] & 15) << 8 | d[at + 1]) + 1u;
            const int l = (d[at] >> 4) + 3;
            at += 2;
            if (back > out.size()) return {};
            for (int i = 0; i < l && out.size() < whole; i++) out.push_back(out[out.size() - back]);
        }
    }
    return out;
}

// ---- the words

constexpr int kSprites[4] = {64, 64, 64, 32};
constexpr int kRowBlue = 14, kRowWhite = 15;                // of the palette: all in one blue, then white with an edge (StageFX.cpp)
constexpr int kW = Words::kWidth, kH = Words::kHeight, kS = Words::kFiner;

float Cubic(float t)
{
    t = std::fabs(t);
    return t < 1 ? (1.5f * t - 2.5f) * t * t + 1 : t < 2 ? ((-0.5f * t + 2.5f) * t - 4) * t + 2 : 0;
}

// a (w x h) at the places x0 + i / k, y0 + j / k, for i below ow and j below oh.
std::vector<float> Larger(const std::vector<float>& a, int w, int h, float x0, float y0, float k, int ow, int oh)
{
    const float wide = std::max(1.0f, 1.0f / k);            // (made smaller: of all that a pixel covers)
    const auto weights = [&](float at, int n, std::vector<std::pair<int, float>>& out) {
        out.clear();
        float sum = 0;
        for (int i = (int)std::ceil(at - 2 * wide); i <= (int)std::floor(at + 2 * wide); i++)
        {
            const float v = Cubic((at - (float)i) / wide);
            sum += v;
            if (i >= 0 && i < n) out.push_back({i, v});
        }
        for (auto& o : out) o.second /= sum;
    };
    std::vector<std::pair<int, float>> to;
    std::vector<float> across((size_t)ow * h, 0.0f), out((size_t)ow * oh, 0.0f);
    for (int i = 0; i < ow; i++)
    {
        weights(x0 + ((float)i + 0.5f) / k - 0.5f, w, to);
        for (int y = 0; y < h; y++)
            for (const auto& [x, v] : to) across[(size_t)y * ow + i] += a[(size_t)y * w + x] * v;
    }
    for (int j = 0; j < oh; j++)
    {
        weights(y0 + ((float)j + 0.5f) / k - 0.5f, h, to);
        for (const auto& [y, v] : to)
            for (int i = 0; i < ow; i++) out[(size_t)j * ow + i] += across[(size_t)y * ow + i] * v;
    }
    return out;
}

// What the letters' colors go to from the top to the bottom: as Mario's from yellow, but not where that would not go with it.
void Shades(const std::array<float, 3>& c, std::array<float, 3>& top, std::array<float, 3>& low, int& row)
{
    const float most = std::max({c[0], c[1], c[2], 0.01f}), least = std::min({c[0], c[1], c[2]}), wide = std::max(most - least, 0.001f);
    float hue = most == c[0] ? (c[1] - c[2]) / wide : most == c[1] ? 2 + (c[2] - c[0]) / wide : 4 + (c[0] - c[1]) / wide;
    hue = hue < 0 ? hue * 60 + 360 : hue * 60;
    row = hue < 22 || hue >= 320 ? 1 : hue < 75 ? 2 : hue < 170 ? 3 : 4;
    const float strong = std::min(wide / most, 0.95f);      // (its color as light as it gets)
    for (int i = 0; i < 3; i++) low[i] = 1 - strong * (most - c[i]) / wide;
    if (row == 2) low = {1.0f, 0.55f, 0.0f};
    if (row < 4) top = {1.0f, 1.0f, 0.1f};
    else
        for (int i = 0; i < 3; i++) top[i] = low[i] + (1 - low[i]) * 0.6f;
    if (row == 4 && c[1] >= c[0]) top[1] = std::max(top[1], 0.94f);     // (blue comes from a light sky blue)
}

bool Draw(const std::string& text, const std::array<float, 3>& color, const std::vector<uint8_t>& palette, int bands, Words& out)
{
    const look::Line l = look::Write(text);
    int x0 = l.w, x1 = -1, y0 = l.h, y1 = -1;
    for (int y = 0; y < l.h; y++)
        for (int x = 0; x < l.w; x++)
            if (l.show[(size_t)y * l.w + x] > 0.03f) x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
    if (x1 < 0) return false;

    // Large: with a shadow down to the right, as Deluxe's "Course Clear" has.
    const float sx = 0.032f * (float)l.h, sy = 0.04f * (float)l.h, w = (float)(x1 + 1 - x0) + sx, h = (float)(y1 + 1 - y0) + sy;
    const float k = std::min((float)kH * kS / h, (float)(kW - 16) * kS / w), sharp = std::max(k * 1.6f, 1.2f);
    constexpr int W = kW * kS, H = kH * kS;
    const float left = (float)x0 - ((float)W / k - w) / 2, up = (float)y0 - ((float)H / k - h) / 2;
    const auto part = [&](const std::vector<float>& a, float x, float y) {
        std::vector<float> v = Larger(a, l.w, l.h, x, y, k, W, H);
        for (float& f : v) f = std::clamp((f - 0.5f) * sharp + 0.5f, 0.0f, 1.0f);
        return v;
    };
    const std::vector<float> light = part(l.light, left, up), show = part(l.show, left, up), shadow = part(l.show, left - sx, up - sy);
    std::array<float, 3> top, low;
    Shades(color, top, low, out.row);
    for (size_t i = 0; i < out.looks.size(); i++)
    {
        Words::Look& to = out.looks[i];
        to.row = i == 0 ? out.row : i == 1 ? kRowBlue : kRowWhite;
        for (int c = 0; c < 16; c++)
        {
            const size_t at = (size_t)(to.row * 16 + c) * 2;
            out.palettes[i][c] = (uint16_t)((palette[at] | palette[at + 1] << 8) & 0x7FFF);
        }
        const auto of = [&](int c) {
            const uint16_t v = out.palettes[i][c];
            return std::array<float, 3>{(float)(v & 31) / 31, (float)(v >> 5 & 31) / 31, (float)(v >> 10 & 31) / 31};
        };
        const std::array<float, 3> edge = i ? of(1) : std::array<float, 3>{0, 0, 0}, flat = of(3);
        to.rgba.assign((size_t)W * H * 4, 0);
        for (int y = 0; y < H; y++)
        {
            const float v = std::clamp((up + ((float)y + 0.5f) / k) / (float)l.h, 0.0f, 1.0f);
            for (int x = 0; x < W; x++)
            {
                const size_t at = (size_t)y * W + x;
                const float s = show[at], under = shadow[at];
                uint8_t* o = &to.rgba[at * 4];
                for (int c = 0; c < 3; c++)
                {
                    const float fill = i ? flat[c] : top[c] * (1 - v) + low[c] * v;
                    const float mine = fill * light[at] + edge[c] * (1 - light[at]), all = s + under * (1 - s);
                    o[c] = (uint8_t)std::lround(255 * (all > 0 ? (mine * s + edge[c] * under * (1 - s)) / all : edge[c]));
                }
                o[3] = (uint8_t)std::lround(255 * (s + under * (1 - s)));
            }
        }
    }

    // As the DS has them: a line of one pixel around letters in up to six bands of color, the darkest at the top.
    std::vector<uint8_t> fill((size_t)kW * kH, 0);
    out.pixels.assign((size_t)kW * kH, 0);
    int first = kH, last = 0;
    for (int y = 0; y < kH; y++)
        for (int x = 0; x < kW; x++)
        {
            float in = 0;
            for (int j = 0; j < kS; j++)
                for (int i = 0; i < kS; i++)
                {
                    const size_t at = (size_t)(y * kS + j) * W + (size_t)(x * kS + i);
                    in += light[at] * show[at];
                }
            if (in / (kS * kS) > 0.5f) fill[(size_t)y * kW + x] = 1, first = std::min(first, y), last = std::max(last, y);
        }
    for (int y = 0; y < kH; y++)
        for (int x = 0; x < kW; x++)
        {
            const auto in = [&](int i, int j) { return i >= 0 && j >= 0 && i < kW && j < kH && fill[(size_t)j * kW + i]; };
            uint8_t& p = out.pixels[(size_t)y * kW + x];
            if (in(x, y)) p = (uint8_t)(8 - (y - first) * bands / std::max(last + 1 - first, 1) * (6 / bands));
            else if (in(x - 1, y) || in(x + 1, y) || in(x, y - 1) || in(x, y + 1)) p = 1;
        }
    return true;
}

// The sprites' tiles, one after the other, 4 bits a pixel.
std::vector<uint8_t> Tiles(const Words& w)
{
    std::vector<uint8_t> out;
    int left = 0;
    for (int wide : kSprites)
    {
        for (int ty = 0; ty < kH; ty += 8)
            for (int tx = left; tx < left + wide; tx += 8)
                for (int y = 0; y < 8; y++)
                    for (int x = 0; x < 8; x += 2)
                    {
                        const uint8_t* p = &w.pixels[(size_t)(ty + y) * kW + tx + x];
                        out.push_back((uint8_t)(p[0] | p[1] << 4));
                    }
        left += wide;
    }
    return out;
}
}

Parts Read(const std::string& path)
{
    Parts out;
#ifdef _WIN32
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary | std::ios::ate);
#else
    std::ifstream in(path, std::ios::binary | std::ios::ate);
#endif
    if (!in) return out;
    const std::streamoff whole = in.tellg();
    uint8_t foot[12];
    if (whole < 12 || !in.seekg(whole - 12) || !in.read((char*)foot, 12) || memcmp(foot + 4, "NSMBCHAR", 8)) return out;    // (one without these)
    const uint32_t count = Get32(foot);
    if (count > 100 || whole < 12 + (std::streamoff)count * 16) return out;
    std::vector<uint8_t> table(count * 16);
    in.seekg(whole - 12 - (std::streamoff)table.size());
    in.read((char*)table.data(), (std::streamsize)table.size());
    for (uint32_t i = 0; in && i < count; i++)
    {
        const uint8_t* t = &table[i * 16];
        const uint32_t size = Get32(t + 4);
        const uint64_t at = Get32(t + 8) | (uint64_t)Get32(t + 12) << 32;
        if (at > (uint64_t)whole || size > (uint64_t)whole - at) break;
        std::vector<uint8_t> d(size);
        in.seekg((std::streamoff)at);
        if (!in.read((char*)d.data(), (std::streamsize)size)) break;
        if (!memcmp(t, "COLR", 4) && size >= 12) memcpy(out.color.data(), d.data(), 12);
        if (!memcmp(t, "SNDS", 4)) out.sounds = ReadSounds(d, out.jumps);
    }
    for (float& c : out.color) c = c >= 0 && c <= 1 ? c : 1;
    return out;
}

bool ClearWords::Open(uint8_t* rom, size_t size, std::string& why)
{
    uint32_t first = 0, end = 0;
    if (!FindFile(rom, size, "UI_O_1P_game_in_o_ud_ncl.bin", first, end)) { why = "the game has no colors for them"; return false; }
    colors.assign(rom + first, rom + end);
    if (colors.size() < 512) colors = Unpack(colors.data(), colors.size());
    if (!FindFile(rom, size, "A_text_marioclear_ncg.bin", first, end)) { why = "the game has no such words"; return false; }
    own.assign(rom + first, rom + end);
    if (colors.size() < 512 || Unpack(own.data(), own.size()).size() != (size_t)kW * kH / 2) { why = "the game's are not as expected"; return false; }
    file = rom + first;
    return true;
}

bool ClearWords::Set(const std::string& name, const std::array<float, 3>& color, std::string& why)
{
    words = Words();
    if (!file) return false;
    if (name.empty())
    {
        memcpy(file, own.data(), own.size());
        return true;
    }
    for (int bands : {6, 3, 2, 1})
    {
        Words made;
        if (!Draw(name + " Clear", color, colors, bands, made)) { why = "there are no letters for them"; break; }
        const std::vector<uint8_t> packed = Pack(Tiles(made));
        if (packed.size() > own.size()) { why = "they are too large for their place"; continue; }
        words = std::move(made);
        std::vector<uint8_t> whole = packed;
        whole.resize(own.size(), 0);
        memcpy(file, whole.data(), whole.size());
        why.clear();
        return true;
    }
    memcpy(file, own.data(), own.size());
    return false;
}
}
