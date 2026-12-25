// The program's lettering, icons and pictures (look.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "look.h"

#include <zlib.h>
#include <zstd.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <vector>

#include "frontend/glad/glad.h"

extern "C"
{
extern const unsigned char look_icon[], look_icon_end[];
extern const unsigned char look_inter_regular[], look_inter_regular_end[], look_inter_semibold[], look_inter_semibold_end[],
    look_inter_bold[], look_inter_bold_end[];
}

namespace look
{
namespace
{
// ---- the game's lettering: two sizes of it, each a picture with all its characters

struct Glyph { float x, y, w, left, advance; };
struct Letters
{
    int line = 0, w = 0, h = 0;                 // a line's height, the picture's size
    GLuint tex = 0;
    std::map<unsigned, Glyph> glyphs;
    std::vector<unsigned char> light, show;     // (the outlined ones': the picture's two parts)
    const Glyph* Find(unsigned c) const
    {
        auto it = glyphs.find(c);
        if (it == glyphs.end()) it = glyphs.find('?');
        return it == glyphs.end() ? nullptr : &it->second;
    }
};
std::vector<Letters> letters;                   // the small ones first
Letters outlined;                               // with their outline: black where that is
std::string lettersOf;

const Letters* For(float px)
{
    if (letters.empty()) return nullptr;
    return letters.size() > 1 && px > letters[0].line * 1.15f ? &letters[1] : &letters[0];
}

unsigned NextCharacter(const char*& p)
{
    const unsigned char c = (unsigned char)*p++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    unsigned v = more ? c & (0x3F >> more) : c;
    for (; more && ((unsigned char)*p & 0xC0) == 0x80; more--) v = v << 6 | ((unsigned char)*p++ & 0x3F);
    return v;
}

GLuint MakeTexture(int w, int h, const void* pixels, bool coverage)
{
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (coverage)
    {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, w, h, 0, GL_RED, GL_UNSIGNED_BYTE, pixels);
        const GLint white[4] = {GL_ONE, GL_ONE, GL_ONE, GL_RED};
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, white);
    }
    else glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.5f);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    return t;
}

void DropLettering()
{
    for (Letters& l : letters) glDeleteTextures(1, &l.tex);
    letters.clear();
    if (outlined.tex) glDeleteTextures(1, &outlined.tex);
    outlined = Letters();
}

// The end of an elements pack (tools/elements/menu.py says what is in it).
bool ReadLettering(const std::string& path)
{
    FILE* f = nullptr;
#ifdef _WIN32
    f = _wfopen(std::filesystem::u8path(path).c_str(), L"rb");
#else
    f = fopen(path.c_str(), "rb");
#endif
    if (!f) return false;
    std::vector<unsigned char> packed, d;
    unsigned char foot[24];
    uint64_t at = 0, size = 0;
    if (fseek(f, -24, SEEK_END) == 0 && fread(foot, 1, 24, f) == 24 && !memcmp(foot + 16, "NSMBFNT1", 8))
    {
        memcpy(&at, foot, 8);
        memcpy(&size, foot + 8, 8);
        if (size > 16 && size < (16u << 20) && fseek(f, -24 - (long)size, SEEK_END) == 0)
        {
            packed.resize(size);
            if (fread(packed.data(), 1, size, f) != size) packed.clear();
        }
    }
    fclose(f);
    if (packed.empty()) return false;
    const unsigned long long whole = ZSTD_getFrameContentSize(packed.data(), packed.size());
    if (whole < 4 || whole > (64u << 20)) return false;
    d.resize((size_t)whole);
    if (ZSTD_decompress(d.data(), d.size(), packed.data(), packed.size()) != d.size()) return false;

    size_t p = 4;
    const auto u16 = [&] { const int v = p + 2 <= d.size() ? d[p] | d[p + 1] << 8 : 0; p += 2; return v; };
    std::vector<Letters> read;
    std::vector<unsigned char> seen;            // (of the outlined letters, until how light they are comes)
    Letters edged;
    const auto drop = [&] {
        for (Letters& r : read) glDeleteTextures(1, &r.tex);
        if (edged.tex) glDeleteTextures(1, &edged.tex);
        return false;
    };
    for (int n = 0; n < d[0] && n < 4; n++)
    {
        Letters l;
        l.line = u16();
        const int w = u16(), h = u16(), count = u16();
        for (int i = 0; i < count; i++)
        {
            const unsigned c = (unsigned)u16();
            Glyph g;
            g.x = (float)u16();
            g.y = (float)u16();
            g.w = (float)u16();
            g.left = (float)(int16_t)u16();
            g.advance = (float)u16();
            l.glyphs[c] = g;
        }
        if (l.line < 8 || w < 8 || h < 8 || w > 8192 || h > 8192 || p + (size_t)w * h > d.size())
            return drop();
        // (an empty pixel around all of it, for the letters' edges)
        l.w = w + 2;
        l.h = h + 2;
        std::vector<unsigned char> px((size_t)l.w * l.h, 0);
        for (int y = 0; y < h; y++) memcpy(&px[(size_t)(y + 1) * l.w + 1], &d[p + (size_t)y * w], (size_t)w);
        p += (size_t)w * h;
        if (n == 2) seen = std::move(px);
        else if (n == 3)
        {
            if (seen.size() != px.size()) return drop();
            std::vector<unsigned char> both(px.size() * 4);
            for (size_t i = 0; i < px.size(); i++)
            {
                both[i * 4] = both[i * 4 + 1] = both[i * 4 + 2] = px[i];
                both[i * 4 + 3] = seen[i];
            }
            l.tex = MakeTexture(l.w, l.h, both.data(), false);
            l.light = std::move(px);
            l.show = std::move(seen);
            edged = std::move(l);
        }
        else
        {
            l.tex = MakeTexture(l.w, l.h, px.data(), true);
            read.push_back(std::move(l));
        }
    }
    if (read.empty()) return drop();
    DropLettering();
    letters = std::move(read);
    outlined = std::move(edged);
    return true;
}

// ---- Inter

struct Face { Weight weight; float px; ImFont* font; };
std::vector<Face> faces;

ImFont* For(Weight weight, float px)
{
    ImFont* best = nullptr;
    float least = 1e9f;
    for (const Face& f : faces)
    {
        const float off = std::fabs(f.font->FontSize - px) + (f.weight == weight ? 0.0f : 1000.0f);
        if (off < least) { least = off; best = f.font; }
    }
    return best ? best : ImGui::GetFont();
}
const float kInMenu = 0.92f;                    // (for the game's lettering: Inter's size in a line of it)

// ---- the pictures

GLuint iconTex = 0, glowTex = 0;

// A PNG of 8 bits a channel with opacity, as pc/icon/icon.png is.
bool ReadPng(const unsigned char* d, size_t n, int& w, int& h, std::vector<unsigned char>& out)
{
    const auto be = [&](size_t at) { return (unsigned)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3]; };
    std::vector<unsigned char> z;
    w = h = 0;
    for (size_t p = 8; p + 12 <= n;)
    {
        const size_t len = be(p);
        if (p + 12 + len > n) return false;
        if (!memcmp(d + p + 4, "IHDR", 4))
        {
            w = (int)be(p + 8);
            h = (int)be(p + 12);
            if (d[p + 16] != 8 || d[p + 17] != 6 || d[p + 20]) return false;
        }
        else if (!memcmp(d + p + 4, "IDAT", 4)) z.insert(z.end(), d + p + 8, d + p + 8 + len);
        p += 12 + len;
    }
    if (w < 1 || h < 1 || w > 4096 || h > 4096) return false;
    const size_t row = (size_t)w * 4;
    std::vector<unsigned char> raw((row + 1) * h);
    uLongf got = (uLongf)raw.size();
    if (uncompress(raw.data(), &got, z.data(), (uLong)z.size()) != Z_OK || got != raw.size()) return false;
    out.assign(row * h, 0);
    for (int y = 0; y < h; y++)
    {
        const unsigned char* in = &raw[(row + 1) * y];
        unsigned char* to = &out[row * y];
        for (size_t x = 0; x < row; x++)
        {
            const int a = x >= 4 ? to[x - 4] : 0, b = y ? to[x - row] : 0, c = x >= 4 && y ? to[x - row - 4] : 0;
            int add = 0;
            switch (in[0])
            {
            case 1: add = a; break;
            case 2: add = b; break;
            case 3: add = (a + b) / 2; break;
            case 4:
            {
                const int q = a + b - c, pa = std::abs(q - a), pb = std::abs(q - b), pc = std::abs(q - c);
                add = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
                break;
            }
            }
            to[x] = (unsigned char)(in[1 + x] + add);
        }
    }
    return true;
}
}

ImU32 Faded(ImU32 color, float a)
{
    const float v = std::clamp(a, 0.0f, 1.0f) * (float)(color >> IM_COL32_A_SHIFT & 255);
    return (color & ~IM_COL32_A_MASK) | (ImU32)(v + 0.5f) << IM_COL32_A_SHIFT;
}

void Init()
{
    int w = 0, h = 0;
    std::vector<unsigned char> px;
    if (ReadPng(look_icon, (size_t)(look_icon_end - look_icon), w, h, px)) iconTex = MakeTexture(w, h, px.data(), false);
    else fprintf(stderr, "menu: error: the program's icon could not be read\n");
    // (as faint as it is there, with a grain of noise: no rings)
    const int n = 256;
    px.assign((size_t)n * n * 4, 0);
    unsigned seed = 1;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++)
        {
            const float dx = (x + 0.5f) / n * 2 - 1, dy = (y + 0.5f) / n * 2 - 1, r = std::sqrt(dx * dx + dy * dy);
            seed = seed * 1664525u + 1013904223u;
            const float grain = (float)(seed >> 16 & 1023) / 1023.0f - 0.5f;
            const float a = r < 1 ? std::pow(1 - r, 2.4f) * 0.11f * 255.0f + grain : 0.0f;
            unsigned char* p = &px[((size_t)y * n + x) * 4];
            p[0] = start::kGold >> 16 & 255;
            p[1] = start::kGold >> 8 & 255;
            p[2] = start::kGold & 255;
            p[3] = (unsigned char)std::clamp(a + 0.5f, 0.0f, 255.0f);
        }
    glowTex = MakeTexture(n, n, px.data(), false);
}

void Shutdown()
{
    DropLettering();
    lettersOf.clear();
    if (iconTex) glDeleteTextures(1, &iconTex);
    if (glowTex) glDeleteTextures(1, &glowTex);
    iconTex = glowTex = 0;
    faces.clear();
}

void UseLettering(const std::string& pack)
{
    if (pack == lettersOf) return;
    lettersOf = pack;
    if (pack.empty()) return;                   // (what is there stays)
    const bool ok = ReadLettering(pack);
    fprintf(stderr, "menu: its lettering %s\n", ok ? "from the elements pack" : letters.empty() ? "Inter's: the elements pack has none" : "as before: this elements pack has none");
}

void BuildFonts(float scale)
{
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    faces.clear();
    const struct { const unsigned char *data, *end; } files[] = {
        {look_inter_regular, look_inter_regular_end}, {look_inter_semibold, look_inter_semibold_end}, {look_inter_bold, look_inter_bold_end}};
    static const ImWchar kRanges[] = {0x20, 0x17F, 0x2013, 0x2026, 0};
    const auto add = [&](Weight weight, float px) {
        ImFontConfig cfg;
        cfg.FontDataOwnedByAtlas = false;
        cfg.OversampleH = 2;
        cfg.OversampleV = 1;
        const auto& f = files[weight];
        ImFont* font = io.Fonts->AddFontFromMemoryTTF((void*)f.data, (int)(f.end - f.data), std::max(6.0f, px * scale), &cfg, kRanges);
        if (font) faces.push_back({weight, px, font});
    };
    for (float px : {12.5f, 13.0f, 15.0f}) add(Regular, px);
    for (float px : {12.5f, 13.5f, 15.0f, 17.0f}) add(SemiBold, px);
    for (float px : {17.0f, 23.0f, 30.0f}) add(Bold, px);
}

ImVec2 Measure(float px, const char* text)
{
    const Letters* l = For(px);
    if (!l) return ImVec2(Measure(Bold, px * kInMenu, text).x, px);
    float w = 0;
    for (const char* p = text; *p;)
        if (const Glyph* g = l->Find(NextCharacter(p))) w += g->advance;
    return ImVec2(w * px / l->line, px);
}

void Text(ImDrawList* dl, float px, ImVec2 at, ImU32 color, const char* text)
{
    const Letters* l = For(px);
    if (!l)
    {
        Text(dl, Bold, px * kInMenu, ImVec2(at.x, at.y + px * (1 - kInMenu) / 2), color, text);
        return;
    }
    const float k = px / l->line;
    float x = std::floor(at.x);
    const float y = std::floor(at.y);
    dl->PushTextureID((ImTextureID)(intptr_t)l->tex);
    for (const char* p = text; *p;)
    {
        const Glyph* g = l->Find(NextCharacter(p));
        if (!g) continue;
        if (g->w > 0)
        {
            // (a pixel of its picture more on every side: its edges stay soft)
            const ImVec2 a(x + (g->left - 1) * k, y - k), b(x + (g->left + g->w + 1) * k, y + (l->line + 1) * k);
            const ImVec2 ua(g->x / l->w, g->y / l->h), ub((g->x + g->w + 2) / l->w, (g->y + l->line + 2) / l->h);
            dl->PrimReserve(6, 4);
            dl->PrimRectUV(a, b, ua, ub, color);
        }
        x += g->advance * k;
    }
    dl->PopTextureID();
}

bool Outlined(ImDrawList* dl, float px, float spacing, ImVec2 middle, ImU32 color, const char* text)
{
    const Letters& l = outlined;
    if (!l.tex) return false;
    const float k = px / l.line;
    float w = -spacing;
    for (const char* p = text; *p;)
        if (const Glyph* g = l.Find(NextCharacter(p))) w += g->advance * k + spacing;
    float x = middle.x - w / 2;
    const float y = middle.y - px / 2;
    dl->PushTextureID((ImTextureID)(intptr_t)l.tex);
    for (const char* p = text; *p;)
    {
        const Glyph* g = l.Find(NextCharacter(p));
        if (!g) continue;
        if (g->w > 0)
        {
            const ImVec2 a(x + (g->left - 1) * k, y - k), b(x + (g->left + g->w + 1) * k, y + (l.line + 1) * k);
            const ImVec2 ua(g->x / l.w, g->y / l.h), ub((g->x + g->w + 2) / l.w, (g->y + l.line + 2) / l.h);
            dl->PrimReserve(6, 4);
            dl->PrimRectUV(a, b, ua, ub, color);
        }
        x += g->advance * k + spacing;
    }
    dl->PopTextureID();
    return true;
}

std::string Fit(float px, const std::string& text, float w)
{
    if (Measure(px, text.c_str()).x <= w) return text;
    std::string s = text;
    while (!s.empty() && Measure(px, (s + "...").c_str()).x > w)
    {
        while (s.size() > 1 && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back();
        s.pop_back();
    }
    return s + "...";
}

Line Write(const std::string& text)
{
    Line out;
    if (!outlined.light.empty())
    {
        float widest = 0, w = 0;
        for (const auto& [c, g] : outlined.glyphs) widest = std::max(widest, g.w);
        const float closer = widest * 4 / 110, room = widest / 2;       // (as Deluxe sets such lines)
        std::vector<std::pair<const Glyph*, float>> at;
        for (const char* p = text.c_str(); *p;)
            if (const Glyph* g = outlined.Find(NextCharacter(p))) at.push_back({g, room + w + g->left}), w += g->advance - closer;
        out.w = (int)std::ceil(w + room * 3);
        out.h = outlined.line;
        out.light.assign((size_t)out.w * out.h, 0.0f);
        out.show = out.light;
        for (const auto& [g, x] : at)
            for (int j = 0; j < out.h; j++)
                for (int i = 0; i < (int)g->w; i++)
                {
                    const int to = (int)std::lround(x) + i;
                    const size_t from = (size_t)((int)g->y + 1 + j) * outlined.w + (size_t)((int)g->x + 1 + i);
                    if (to < 0 || to >= out.w || from >= outlined.light.size()) continue;
                    float &l = out.light[(size_t)j * out.w + to], &s = out.show[(size_t)j * out.w + to];
                    l = std::max(l, (float)outlined.light[from] / 255.0f);
                    s = std::max(s, (float)outlined.show[from] / 255.0f);
                }
        return out;
    }
    static const ImWchar kRanges[] = {0x20, 0x17F, 0};
    ImFontAtlas atlas;
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    const float size = 96;
    const int line = 7;
    ImFont* font = atlas.AddFontFromMemoryTTF((void*)look_inter_bold, (int)(look_inter_bold_end - look_inter_bold), size, &cfg, kRanges);
    unsigned char* px = nullptr;
    int w = 0, h = 0;
    atlas.GetTexDataAsAlpha8(&px, &w, &h);
    if (!font || !px) return out;
    float wide = 0;
    for (const char* p = text.c_str(); *p;) wide += font->FindGlyph((ImWchar)NextCharacter(p))->AdvanceX;
    out.w = (int)std::ceil(wide) + 4 * line;
    out.h = (int)size + 4 * line;
    out.light.assign((size_t)out.w * out.h, 0.0f);
    float x = 2 * line;
    for (const char* p = text.c_str(); *p;)
    {
        const ImFontGlyph* g = font->FindGlyph((ImWchar)NextCharacter(p));
        const int u = (int)std::lround(g->U0 * w), v = (int)std::lround(g->V0 * h), gw = (int)std::lround((g->U1 - g->U0) * w), gh = (int)std::lround((g->V1 - g->V0) * h);
        for (int j = 0; j < gh; j++)
            for (int i = 0; i < gw; i++)
            {
                const int tx = (int)std::lround(x + g->X0) + i, ty = (int)std::lround(g->Y0) + 2 * line + j;
                if (tx < 0 || ty < 0 || tx >= out.w || ty >= out.h) continue;
                float& l = out.light[(size_t)ty * out.w + tx];
                l = std::max(l, (float)px[(size_t)(v + j) * w + u + i] / 255.0f);
            }
        x += g->AdvanceX;
    }
    out.show = out.light;
    for (int y = 0; y < out.h; y++)
        for (int cx = 0; cx < out.w; cx++)
            for (int j = -line; j <= line; j++)
                for (int i = -line; i <= line; i++)
                {
                    const int fx = cx + i, fy = y + j;
                    if (i * i + j * j > line * line || fx < 0 || fy < 0 || fx >= out.w || fy >= out.h) continue;
                    float& s = out.show[(size_t)y * out.w + cx];
                    s = std::max(s, out.light[(size_t)fy * out.w + fx]);
                }
    return out;
}

float Cap(ImDrawList* dl, ImVec2 at, float h, const char* name, bool draw)
{
    const float px = h * 0.78f;
    const ImVec2 z = Measure(px, name);
    const float w = std::max(h, z.x + h * 0.5f);
    if (!draw) return w;
    dl->AddRectFilled(at, ImVec2(at.x + w, at.y + h), Color(menu::kSand), h * 0.22f);
    Text(dl, px, ImVec2(at.x + (w - z.x) * 0.5f, at.y + (h - z.y) * 0.5f), Color(menu::kInk), name);
    return w;
}

ImVec2 Measure(Weight weight, float px, const char* text) { return For(weight, px)->CalcTextSizeA(px, FLT_MAX, 0, text); }

void Text(ImDrawList* dl, Weight weight, float px, ImVec2 at, ImU32 color, const char* text)
{
    dl->AddText(For(weight, px), px, ImVec2(std::floor(at.x), std::floor(at.y)), color, text);
}

void TextCentered(ImDrawList* dl, Weight weight, float px, float x, float y, ImU32 color, const char* text)
{
    Text(dl, weight, px, ImVec2(x - Measure(weight, px, text).x / 2, y), color, text);
}

std::string Fit(Weight weight, float px, const std::string& text, float w)
{
    if (Measure(weight, px, text.c_str()).x <= w) return text;
    const auto whole = [&](size_t at) { while (at < text.size() && ((unsigned char)text[at] & 0xC0) == 0x80) at++; return at; };
    std::string s;
    for (size_t keep = text.size(); keep > 8;)
    {
        keep -= 2;
        s = text.substr(0, whole(keep / 3)) + "\xE2\x80\xA6" + text.substr(whole(text.size() - (keep - keep / 3)));
        if (Measure(weight, px, s.c_str()).x <= w) break;
    }
    return s;
}

void DrawIcon(ImDrawList* dl, Icon icon, ImVec2 c, float z, ImU32 col)
{
    const float t = std::max(1.2f, z * 0.11f);
    switch (icon)
    {
    case Play:
    {
        const float h = z * 0.42f;
        dl->AddTriangleFilled(ImVec2(c.x - h * 0.75f, c.y - h), ImVec2(c.x - h * 0.75f, c.y + h), ImVec2(c.x + h, c.y), col);
        break;
    }
    case Gear:
    {
        const int teeth = 8;
        dl->PathClear();
        for (int i = 0; i < teeth * 4; i++)     // (a tooth: two points out, two in)
        {
            const float a = i / (float)(teeth * 4) * 6.2831853f - 3.14159265f / teeth * 0.5f;
            const float r = z * (i % 4 == 1 || i % 4 == 2 ? 0.46f : 0.34f);
            dl->PathLineTo(ImVec2(c.x + std::cos(a) * r, c.y + std::sin(a) * r));
        }
        dl->PathStroke(col, ImDrawFlags_Closed, t);
        dl->AddCircle(c, z * 0.15f, col, 16, t);
        break;
    }
    case Close:
    {
        const float h = z * 0.3f;
        dl->AddLine(ImVec2(c.x - h, c.y - h), ImVec2(c.x + h, c.y + h), col, t * 1.1f);
        dl->AddLine(ImVec2(c.x + h, c.y - h), ImVec2(c.x - h, c.y + h), col, t * 1.1f);
        break;
    }
    case Folder:
    {
        const float w = z * 0.86f, h = z * 0.62f, x = c.x - w * 0.5f, y = c.y - h * 0.4f;
        const ImVec2 points[] = {{x, y + h}, {x, y - h * 0.18f}, {x + w * 0.36f, y - h * 0.18f}, {x + w * 0.46f, y}, {x + w, y}, {x + w, y + h}};
        dl->AddPolyline(points, 6, col, ImDrawFlags_Closed, t);
        break;
    }
    case Box:
    {
        const float w = z * 0.78f, h = z * 0.7f;
        const ImVec2 a(c.x - w * 0.5f, c.y - h * 0.5f), b(c.x + w * 0.5f, c.y + h * 0.5f);
        dl->AddRect(a, b, col, z * 0.08f, 0, t);
        dl->AddLine(ImVec2(a.x, a.y + h * 0.3f), ImVec2(b.x, a.y + h * 0.3f), col, t);
        for (float side : {-0.12f, 0.12f})
            dl->AddLine(ImVec2(c.x + w * side, a.y + h * 0.3f), ImVec2(c.x + w * side, a.y + h * 0.52f), col, t);
        break;
    }
    case Check:
    {
        const float h = z * 0.34f;
        dl->AddLine(ImVec2(c.x - h, c.y), ImVec2(c.x - h * 0.3f, c.y + h * 0.7f), col, t * 1.2f);
        dl->AddLine(ImVec2(c.x - h * 0.3f, c.y + h * 0.7f), ImVec2(c.x + h, c.y - h * 0.6f), col, t * 1.2f);
        break;
    }
    case Star:
    {
        dl->PathClear();
        for (int i = 0; i < 10; i++)
        {
            const float a = 0.62831853f * (float)i - 1.57079633f, r = z * (i % 2 ? 0.21f : 0.46f);
            dl->PathLineTo(ImVec2(c.x + std::cos(a) * r, c.y + z * 0.03f + std::sin(a) * r));
        }
        dl->PathStroke(col, ImDrawFlags_Closed, t);
        break;
    }
    case Heart:
    {
        const float r = z * 0.2f;
        dl->AddCircleFilled(ImVec2(c.x - r * 0.95f, c.y - r * 0.45f), r, col, 16);
        dl->AddCircleFilled(ImVec2(c.x + r * 0.95f, c.y - r * 0.45f), r, col, 16);
        dl->AddTriangleFilled(ImVec2(c.x - r * 1.92f, c.y - r * 0.25f), ImVec2(c.x + r * 1.92f, c.y - r * 0.25f), ImVec2(c.x, c.y + r * 1.75f), col);
        break;
    }
    case Download:
    {
        const float h = z * 0.36f;
        dl->AddLine(ImVec2(c.x, c.y - h), ImVec2(c.x, c.y + h * 0.4f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + h * 0.4f), ImVec2(c.x - h * 0.6f, c.y - h * 0.2f), col, t);
        dl->AddLine(ImVec2(c.x, c.y + h * 0.4f), ImVec2(c.x + h * 0.6f, c.y - h * 0.2f), col, t);
        dl->AddLine(ImVec2(c.x - h, c.y + h), ImVec2(c.x + h, c.y + h), col, t);
        break;
    }
    case Discord:
    {
        // (its right half, from the middle of the top round to the middle of the mouth)
        const float half[][2] = {{0.0f, -0.29f}, {0.13f, -0.30f}, {0.16f, -0.36f}, {0.33f, -0.30f}, {0.41f, -0.15f}, {0.46f, 0.06f}, {0.47f, 0.23f},
                                 {0.38f, 0.30f}, {0.27f, 0.35f}, {0.21f, 0.25f}, {0.11f, 0.275f}, {0.0f, 0.285f}};
        const int n = (int)(sizeof half / sizeof half[0]);
        dl->PathClear();
        for (int i = 0; i < n; i++) dl->PathLineTo(ImVec2(c.x + half[i][0] * z, c.y + half[i][1] * z));
        for (int i = n - 2; i > 0; i--) dl->PathLineTo(ImVec2(c.x - half[i][0] * z, c.y + half[i][1] * z));
        dl->PathStroke(col, ImDrawFlags_Closed, t);
        for (float side : {-0.165f, 0.165f}) dl->AddEllipseFilled(ImVec2(c.x + side * z, c.y + z * 0.02f), ImVec2(z * 0.08f, z * 0.095f), col, 0.0f, 16);
        break;
    }
    case Back:
    {
        const float h = z * 0.32f;
        dl->AddLine(ImVec2(c.x + h, c.y), ImVec2(c.x - h, c.y), col, t);
        dl->AddLine(ImVec2(c.x - h, c.y), ImVec2(c.x - h * 0.2f, c.y - h * 0.8f), col, t);
        dl->AddLine(ImVec2(c.x - h, c.y), ImVec2(c.x - h * 0.2f, c.y + h * 0.8f), col, t);
        break;
    }
    case None: break;
    }
}

ImTextureID ProgramIcon() { return (ImTextureID)(intptr_t)iconTex; }
ImTextureID Glow() { return (ImTextureID)(intptr_t)glowTex; }
}
