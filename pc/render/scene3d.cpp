// The 3D scene between two frames of the game (scene3d.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
// Culling, clipping and the viewport: from melonDS's GPU3D.cpp, Copyright 2016-2025 melonDS team, GPL-3.0-or-later.
#include "scene3d.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

#include "PC/Values.hpp"

using namespace melonDS;

namespace render
{
namespace
{
// Further than this in one frame (of 256 pixels across the layer) is a jump, not a movement.
const float kJump = 48.0f / 128.0f;
// A model that turns so far in a frame that it would shrink to this part of its size halfway is turned at once instead.
const float kShrinks = 0.88f;
// Texture coordinates that move no further (1/16 texels) scroll; others go to another picture.
const int kTexScroll = 8 * 16;

u32 Kind(u32 owner) { return owner & 0xF0000000u; }

// What stays the same of a polygon while its model moves and its texture scrolls or changes.
u64 Shape(const SentPolygon& p)
{
    u64 h = p.NumVertices | (u64)(p.TexParam & 0x1FF00000) << 8;
    for (int v = 1; v < p.NumVertices; v++)
        for (int d = 0; d < 2; d++)
        {
            h ^= (u16)(p.Vertices[v].TexCoords[d] - p.Vertices[0].TexCoords[d]);
            h *= 0x9E3779B97F4A7C15ull;
            h ^= h >> 31;
        }
    return h;
}

float Length(float ax, float ay, float bx, float by) { return std::hypot(ax - bx, ay - by); }

template <int comp, s32 plane> void ClipSegment(Vertex* out, const Vertex* in, const Vertex* to)
{
    const s64 num = in->Position[3] - (plane * (s64)in->Position[comp]);
    const s64 den = num - (to->Position[3] - (plane * (s64)to->Position[comp]));
    auto between = [&](s64 a, s64 b) { return (s32)(a + ((b - a) * num) / den); };
    for (int i = 0; i < 4; i++)
        if (i != comp) out->Position[i] = between(in->Position[i], to->Position[i]);
    out->Position[comp] = plane * out->Position[3];
    for (int i = 0; i < 3; i++) out->Color[i] = between(in->Color[i], to->Color[i]);
    for (int i = 0; i < 2; i++) out->TexCoords[i] = (s16)between(in->TexCoords[i], to->TexCoords[i]);
    out->Clipped = true;
}

template <int comp> int ClipAgainst(Vertex* v, int n, bool farToo)
{
    Vertex temp[10];
    int c = 0;
    for (int i = 0; i < n; i++)
    {
        const Vertex& vtx = v[i];
        if (vtx.Position[comp] > vtx.Position[3])
        {
            if (comp == 2 && !farToo) return 0;
            const Vertex& prev = v[i ? i - 1 : n - 1];
            const Vertex& next = v[i + 1 < n ? i + 1 : 0];
            if (prev.Position[comp] <= prev.Position[3]) ClipSegment<comp, 1>(&temp[c++], &vtx, &prev);
            if (next.Position[comp] <= next.Position[3]) ClipSegment<comp, 1>(&temp[c++], &vtx, &next);
        }
        else temp[c++] = vtx;
    }
    n = c;
    c = 0;
    for (int i = 0; i < n; i++)
    {
        const Vertex& vtx = temp[i];
        if (vtx.Position[comp] < -vtx.Position[3])
        {
            const Vertex& prev = temp[i ? i - 1 : n - 1];
            const Vertex& next = temp[i + 1 < n ? i + 1 : 0];
            if (prev.Position[comp] >= -prev.Position[3]) ClipSegment<comp, -1>(&v[c++], &vtx, &prev);
            if (next.Position[comp] >= -next.Position[3]) ClipSegment<comp, -1>(&v[c++], &vtx, &next);
        }
        else v[c++] = vtx;
    }
    for (int i = 0; i < c; i++)
        for (int k = 0; k < 3; k++) v[i].Color[k] = (v[i].Color[k] & ~0xFFF) + 0xFFF;
    return c;
}

bool SamePlace(const Vertex& a, const Vertex& b) { return !memcmp(a.Position, b.Position, sizeof a.Position); }
}

void Scene3D::FindRuns(const Frame3D& f, std::vector<Run>& runs)
{
    runs.clear();
    for (int i = 0; i < (int)f.Sent.size();)
    {
        const SentPolygon& s = f.Sent[i];
        Run r{s.Owner, Kind(s.Owner) == PC_OWNER_PARTICLE ? 0 : s.Part, i, 0, 0, 0, 0, 0, 0, 0, false, -1};
        r.left = r.bottom = 1e9f;
        r.right = r.top = -1e9f;
        double x = 0, y = 0;
        int n = 0;
        for (; i < (int)f.Sent.size() && f.Sent[i].Run == s.Run; i++, r.count++)
            for (int v = 0; v < f.Sent[i].NumVertices; v++)
            {
                const s32* p = f.Sent[i].Vertices[v].Position;
                if (p[3] <= 0) continue;
                const float vx = (float)p[0] / p[3], vy = (float)p[1] / p[3];
                r.left = std::min(r.left, vx), r.right = std::max(r.right, vx);
                r.bottom = std::min(r.bottom, vy), r.top = std::max(r.top, vy);
                x += vx;
                y += vy;
                n++;
            }
        if (n)
        {
            r.x = (float)(x / n);
            r.y = (float)(y / n);
            r.placed = true;
        }
        runs.push_back(r);
    }
}

// The polygons of a run and of what it was in the frame before.
void Scene3D::PairRuns(Run& now, const Run& before)
{
    const SentPolygon* a = &Now->Sent[now.first];
    const SentPolygon* b = &Before->Sent[before.first];
    const int n = now.count, m = before.count;
    std::vector<int> with(n, -1);
    static thread_local std::vector<u64> sa, sb;
    sa.resize(n);
    sb.resize(m);
    for (int i = 0; i < n; i++) sa[i] = Shape(a[i]);
    for (int i = 0; i < m; i++) sb[i] = Shape(b[i]);
    int same = 0;
    if (n == m)
    {
        for (int i = 0; i < n; i++)
            if (a[i].NumVertices == b[i].NumVertices)
            {
                with[i] = i;
                same += sa[i] == sb[i];
            }
    }
    else
    {
        // Something came or went in it: what is alike at its start and end, then the longest row that both have between.
        int head = 0, tail = 0;
        while (head < n && head < m && sa[head] == sb[head]) with[head] = head, head++;
        while (tail < n - head && tail < m - head && sa[n - 1 - tail] == sb[m - 1 - tail]) with[n - 1 - tail] = m - 1 - tail, tail++;
        const int h = n - head - tail, w = m - head - tail;
        if (h > 0 && w > 0 && (s64)h * w <= 1 << 20)
        {
            std::vector<u16> best((size_t)(h + 1) * (w + 1), 0);
            auto at = [&](int i, int j) -> u16& { return best[(size_t)i * (w + 1) + j]; };
            for (int i = h - 1; i >= 0; i--)
                for (int j = w - 1; j >= 0; j--)
                    at(i, j) = sa[head + i] == sb[head + j] ? at(i + 1, j + 1) + 1 : std::max(at(i + 1, j), at(i, j + 1));
            for (int i = 0, j = 0; i < h && j < w;)
                if (sa[head + i] == sb[head + j]) with[head + i] = head + j, i++, j++;
                else if (at(i + 1, j) >= at(i, j + 1)) i++;
                else j++;
        }
        for (int i = 0; i < n; i++) same += with[i] >= 0;
    }

    // Another model altogether (Mario grows), or one that turns too far for its corners to go straight from the one to the other:
    // it goes as a whole.
    bool whole = same * 2 < std::max(n, m);
    float moveX = 0, moveY = 0;
    int moved = 0;
    struct Piece { int i; float x, y, dx, dy; bool rigid; };        // a polygon's middle now, how far it came, as large as it was
    static thread_local std::vector<Piece> pieces;
    pieces.clear();
    if (!whole)
    {
        double l0 = 0, l1 = 0, half = 0;
        for (int i = 0; i < n; i++)
        {
            if (with[i] < 0) continue;
            const SentPolygon &p = a[i], &q = b[with[i]];
            float px[4], py[4], qx[4], qy[4];
            bool seen = true;
            for (int v = 0; v < p.NumVertices; v++)
            {
                const s32 *c = p.Vertices[v].Position, *d = q.Vertices[v].Position;
                if (c[3] <= 0 || d[3] <= 0) { seen = false; break; }
                px[v] = (float)c[0] / c[3]; py[v] = (float)c[1] / c[3];
                qx[v] = (float)d[0] / d[3]; qy[v] = (float)d[1] / d[3];
            }
            if (!seen) continue;
            Piece at{i, 0, 0, 0, 0, true};
            for (int v = 0; v < p.NumVertices; v++)
            {
                at.x += px[v] / p.NumVertices, at.y += py[v] / p.NumVertices;
                at.dx += (px[v] - qx[v]) / p.NumVertices, at.dy += (py[v] - qy[v]) / p.NumVertices;
            }
            for (int v = 0; v < p.NumVertices; v++)
                if (Length(px[v] - qx[v], py[v] - qy[v], at.dx, at.dy) > 2.0f / 128.0f) at.rigid = false;
            pieces.push_back(at);
            for (int v = 0; v < p.NumVertices; v++)
            {
                const int e = v + 1 < p.NumVertices ? v + 1 : 0;
                l1 += Length(px[v], py[v], px[e], py[e]);
                l0 += Length(qx[v], qy[v], qx[e], qy[e]);
                half += Length((px[v] + qx[v]) / 2, (py[v] + qy[v]) / 2, (px[e] + qx[e]) / 2, (py[e] + qy[e]) / 2);
                moveX += px[v] - qx[v];
                moveY += py[v] - qy[v];
                moved++;
            }
        }
        whole = half < kShrinks * std::min(l0, l1);
    }
    if (moved) moveX /= moved, moveY /= moved;
    else if (now.placed && before.placed)
    {
        // Another picture of it: its corners and with them their middle are elsewhere, but one of its edges mostly stays (the
        // feet, the end that holds it). The one that goes most nearly with the level.
        auto nearest = [](float level, float a, float b, float c) {
            if (std::fabs(b - level) < std::fabs(a - level)) a = b;
            return std::fabs(c - level) < std::fabs(a - level) ? c : a;
        };
        moveX = nearest(ScrollX, now.x - before.x, now.left - before.left, now.right - before.right);
        moveY = nearest(ScrollY, now.y - before.y, now.bottom - before.bottom, now.top - before.top);
    }
    else moveX = now.x - before.x, moveY = now.y - before.y;

    // Single pieces that went far while the others did not: snow that leaves on one side comes back on the other. Such a one is
    // what was nearest to where it comes from, or new.
    auto far = [](const Piece& p) { return p.rigid && (std::fabs(p.dx) > kJump || std::fabs(p.dy) > kJump * 256.0f / 192.0f); };
    const int gone = whole ? 0 : (int)std::count_if(pieces.begin(), pieces.end(), far);
    if (gone && gone * 4 < (int)pieces.size() * 3)
    {
        moveX = moveY = 0;
        for (const Piece& p : pieces)
            if (!far(p)) moveX += p.dx, moveY += p.dy;
        moveX /= (float)(pieces.size() - gone), moveY /= (float)(pieces.size() - gone);
        std::vector<char> taken(m, 0);
        for (const Piece& p : pieces)
            if (far(p)) with[p.i] = -1;
        for (int i = 0; i < n; i++)
            if (with[i] >= 0) taken[with[i]] = 1;
        for (const Piece& p : pieces)
        {
            if (!far(p)) continue;
            float best = 6.0f / 128.0f;
            int found = -1;
            for (int j = 0; j < m; j++)
            {
                if (taken[j] || sb[j] != sa[p.i]) continue;
                float x = 0, y = 0;
                bool seen = true;
                for (int v = 0; v < b[j].NumVertices && seen; v++)
                {
                    const s32* d = b[j].Vertices[v].Position;
                    if ((seen = d[3] > 0)) x += (float)d[0] / d[3] / b[j].NumVertices, y += (float)d[1] / d[3] / b[j].NumVertices;
                }
                const float d = Length(p.x - moveX, p.y - moveY, x, y);
                if (seen && d < best) best = d, found = j;
            }
            if (found >= 0) with[p.i] = found, taken[found] = 1;
        }
    }
    const bool jumps = !(std::fabs(moveX) <= kJump && std::fabs(moveY) <= kJump * 256.0f / 192.0f);
    for (int i = 0; i < n; i++)
    {
        Match& t = Matches[now.first + i];
        t.before = whole || jumps || with[i] < 0 ? -1 : before.first + with[i];
        t.dx = jumps ? 0.0f : moveX;
        t.dy = jumps ? 0.0f : moveY;
    }
    PairedCount += n;
}

void Scene3D::Pair(const Frame3D* before, const Frame3D& now, float scrollX, float scrollY, bool holdTiles)
{
    Now = &now;
    Before = before && before->valid && now.valid && !before->Sent.empty() ? before : nullptr;
    PairedCount = UnpairedCount = 0;
    Moving = false;
    HeldTiles.clear();
    FindRuns(now, Runs);
    if (!Before) return;
    Moving = true;
    ScrollX = scrollX / 128.0f;
    ScrollY = -scrollY / 96.0f;
    FindRuns(*before, RunsBefore);
    Matches.assign(now.Sent.size(), {-1, ScrollX, ScrollY});

    std::unordered_map<u64, std::vector<int>> groups;
    auto key = [](const Run& r) { return (u64)r.owner << 32 | r.part; };
    for (int i = 0; i < (int)RunsBefore.size(); i++) groups[key(RunsBefore[i])].push_back(i);
    std::unordered_map<u64, std::vector<int>> mine;
    for (int i = 0; i < (int)Runs.size(); i++)
        if (groups.count(key(Runs[i]))) mine[key(Runs[i])].push_back(i);
    for (auto& [k, list] : mine)
    {
        const std::vector<int>& old = groups[k];
        if (list.size() == 1 && old.size() == 1) Runs[list[0]].partner = old[0];
        else
        {
            // One model drawn in several places, some of which came or went: in the same order, the nearest.
            const int n = (int)list.size(), m = (int)old.size();
            std::vector<float> best((size_t)(n + 1) * (m + 1), 0.0f);
            std::vector<char> step((size_t)(n + 1) * (m + 1), 0);
            auto at = [&](int i, int j) { return (size_t)i * (m + 1) + j; };
            for (int i = n - 1; i >= 0; i--)
                for (int j = m - 1; j >= 0; j--)
                {
                    const Run &p = Runs[list[i]], &q = RunsBefore[old[j]];
                    float score = best[at(i + 1, j)];
                    char s = 2;
                    if (best[at(i, j + 1)] > score) score = best[at(i, j + 1)], s = 3;
                    const float d = Length(p.x, p.y, q.x, q.y);
                    // (when the first of them goes, the others stay where they were and move up in the list)
                    const float pair = best[at(i + 1, j + 1)] + std::max(0.05f, 1.0f - d / (24.0f / 128.0f));
                    if (p.count == q.count && d <= kJump && pair >= score) score = pair, s = 1;
                    best[at(i, j)] = score;
                    step[at(i, j)] = s;
                }
            for (int i = 0, j = 0; i < n && j < m;)
                if (step[at(i, j)] == 1) Runs[list[i++]].partner = old[j++];
                else if (step[at(i, j)] == 2) i++;
                else j++;
        }
    }
    for (Run& r : Runs)
    {
        if (r.partner < 0) { UnpairedCount += r.count; continue; }
        const Run& q = RunsBefore[r.partner];
        // (a particle's place in the pool is another's now when it is no older; but while the game stands still, none gets older)
        const u32 age = Now->Sent[r.first].Part, ageBefore = Before->Sent[q.first].Part;
        if (Kind(r.owner) == PC_OWNER_PARTICLE &&
            (age < ageBefore || (age == ageBefore && Length(r.x, r.y, q.x, q.y) > 0.25f / 128.0f)))
        {
            r.partner = -1;
            UnpairedCount += r.count;
            continue;
        }
        PairRuns(r, q);
    }

    if (!holdTiles) return;
    std::unordered_map<u32, bool> there;
    int tiles = 0;
    for (const Run& r : Runs)
        if (Kind(r.owner) == PC_OWNER_TILE) there[r.owner] = true, tiles++;
    for (const Run& r : RunsBefore)
    {
        if (Kind(r.owner) != PC_OWNER_TILE || !r.placed || there.count(r.owner)) continue;
        const float x = r.x + ScrollX, y = r.y + ScrollY;
        // (it left the view with its last pixels, too: they are still there on the way)
        if (std::fabs(x) >= 1.0f + 10.0f / 128.0f || std::fabs(y) >= 1.0f + 10.0f / 96.0f) continue;
        for (int i = 0; i < r.count; i++) HeldTiles.push_back(r.first + i);
    }
    if (HeldTiles.size() > 128) HeldTiles.clear();       // (another place, not a pipe that breaks)
}

// A piece of the curtain, a rectangle, is made wider by its whole width as often as it takes; its picture repeats, so the waves at
// its edge go on as they are.
void Scene3D::Widen(Vertex* v, int n)
{
    const auto [l, r] = std::minmax_element(v, v + n, [](const Vertex& a, const Vertex& b) { return a.Position[0] < b.Position[0]; });
    const s32 left = l->Position[0], right = r->Position[0], width = right - left;
    const int u = l->TexCoords[0], across = r->TexCoords[0] - u;
    for (int i = 0; i < n; i++)
        if (v[i].Position[3] <= 0 || (v[i].Position[0] != left && v[i].Position[0] != right)) return;
    if (width <= 0) return;
    int more = 0;
    while (more < 8 && (left - more * width > -l->Position[3] || right + more * width < r->Position[3])) more++;
    while (more && (std::abs(u - more * across) > INT16_MAX || std::abs(u + (more + 1) * across) > INT16_MAX)) more--;
    for (int i = 0; i < n; i++)
    {
        const int side = v[i].Position[0] == left ? -more : more;
        v[i].Position[0] += side * width;
        v[i].TexCoords[0] = (s16)(v[i].TexCoords[0] + side * across);
    }
}

// GPU3D::SubmitPolygon. Strips need nothing of their own: what melonDS reuses of the polygon before is what it would find again.
void Scene3D::Emit(const SentPolygon& p)
{
    int n = p.NumVertices;
    const s32 *v0 = p.Vertices[0].Position, *v1 = p.Vertices[1].Position, *v2 = p.Vertices[2].Position;
    s64 nx = (s64)(v0[1] - v1[1]) * (v2[3] - v1[3]) - (s64)(v0[3] - v1[3]) * (v2[1] - v1[1]);
    s64 ny = (s64)(v0[3] - v1[3]) * (v2[0] - v1[0]) - (s64)(v0[0] - v1[0]) * (v2[3] - v1[3]);
    s64 nz = (s64)(v0[0] - v1[0]) * (v2[1] - v1[1]) - (s64)(v0[1] - v1[1]) * (v2[0] - v1[0]);
    while (((nx >> 31) ^ (nx >> 63)) || ((ny >> 31) ^ (ny >> 63)) || ((nz >> 31) ^ (nz >> 63))) nx >>= 4, ny >>= 4, nz >>= 4;
    const s64 dot = v1[0] * nx + v1[1] * ny + v1[3] * nz;
    if (dot < 0 ? !(p.Attr & 1 << 7) : dot > 0 && !(p.Attr & 1 << 6)) return;

    Vertex v[10];
    for (int i = 0; i < n; i++)
    {
        memcpy(v[i].Position, p.Vertices[i].Position, sizeof v[i].Position);
        memcpy(v[i].Color, p.Vertices[i].Color, sizeof v[i].Color);
        memcpy(v[i].TexCoords, p.Vertices[i].TexCoords, sizeof v[i].TexCoords);
        v[i].Clipped = false;
    }
    if (p.Part >= CurtainFrom && p.Part < CurtainEnd) Widen(v, n);
    const bool line = n == 3 && (SamePlace(v[0], v[1]) || SamePlace(v[0], v[2]) || SamePlace(v[1], v[2]));
    const bool farToo = p.Attr & 1 << 12;
    if (!(n = ClipAgainst<2>(v, n, farToo)) || !(n = ClipAgainst<1>(v, n, farToo)) || !(n = ClipAgainst<0>(v, n, farToo))) return;

    for (int i = 0; i < n; i++)
    {
        Vertex& t = v[i];
        t.Position[3] &= 0x00FFFFFF;
        const u32 w = t.Position[3];
        u32 x = 0, y = 0;
        s64 hx = 0, hy = 0;
        if (w)
        {
            x = t.Position[0] + w;
            y = -t.Position[1] + w;
            u32 den = w;
            if (w > 0xFFFF) x >>= 1, y >>= 1, den >>= 1;
            den <<= 1;
            x = x * p.Viewport[4] / den + p.Viewport[0];
            y = y * p.Viewport[5] / den + p.Viewport[3];
            hx = (s64)(t.Position[0] + w) * p.Viewport[4] * Hires / ((s64)w * 2) + (s64)p.Viewport[0] * Hires;
            hy = (s64)(-t.Position[1] + w) * p.Viewport[5] * Hires / ((s64)w * 2) + (s64)p.Viewport[3] * Hires;
        }
        t.FinalPosition[0] = x & 0x1FF;
        t.FinalPosition[1] = y & 0xFF;
        t.HiresPosition[0] = (s32)hx & (0x200 * Hires - 1);
        t.HiresPosition[1] = (s32)hy & (0x100 * Hires - 1);
        for (int k = 0; k < 3; k++)
        {
            t.FinalColor[k] = t.Color[k] >> 12;
            if (t.FinalColor[k]) t.FinalColor[k] = (t.FinalColor[k] << 4) + 0xF;
        }
    }
    if (!(p.Attr & 1 << 13))
    {
        bool dot1 = true, behind = true;
        for (int i = 0; i < n && dot1 && behind; i++)
        {
            if (v[i].FinalPosition[0] != v[0].FinalPosition[0] || v[i].FinalPosition[1] != v[0].FinalPosition[1]) dot1 = false;
            else if ((u32)v[i].Position[3] <= p.ZeroDotWLimit) behind = false;
        }
        if (dot1 && behind) return;
    }

    Polygon& out = Polys.emplace_back();
    out = {};
    out.NumVertices = n;
    out.Attr = p.Attr;
    out.TexParam = p.TexParam;
    out.TexPalette = p.TexPalette;
    out.FacingView = dot <= 0;
    out.Ordinal = (u32)Polys.size();
    const u32 format = p.TexParam >> 26 & 7, alpha = p.Attr >> 16 & 0x1F;
    out.Translucent = format == 1 || format == 6 || (alpha > 0 && alpha < 31);
    out.IsShadowMask = (p.Attr & 0x3F000030) == 0x30;
    out.IsShadow = (p.Attr & 0x30) == 0x30 && !out.IsShadowMask;
    out.Type = line;
    out.WBuffer = p.WBuffer;
    s32 top = 192, bottom = 0, topX = 256, bottomX = 0;
    u32 wsize = 0;
    for (int i = 0; i < n; i++)
    {
        const s32 x = v[i].FinalPosition[0], y = v[i].FinalPosition[1];
        if (y < top) topX = x, top = y, out.VTop = i;
        if (y > bottom || (y == bottom && x > bottomX)) bottomX = x, bottom = y, out.VBottom = i;
        const u32 w = v[i].Position[3];
        if (!w) out.Degenerate = true;
        while (wsize < 32 && w >> wsize) wsize += 4;
    }
    out.YTop = top;
    out.YBottom = bottom;
    out.XTop = topX;
    out.XBottom = bottomX;
    if (bottom > 192) out.Degenerate = true;
    out.SortKey = (u32)bottom << 8 | (u32)top | (out.Translucent ? 0x10000 : 0);
    for (int i = 0; i < n; i++)
    {
        s32 w, shifted;
        if (wsize < 16) w = v[i].Position[3] << (16 - wsize), shifted = w >> (16 - wsize);
        else w = v[i].Position[3] >> (wsize - 16), shifted = w << (wsize - 16);
        s32 z = 0x7FFE00;
        if (p.WBuffer) z = shifted;
        else if (v[i].Position[3]) z = (s32)(((s64)v[i].Position[2] * 0x4000 / v[i].Position[3] + 0x3FFF) * 0x200);
        out.FinalZ[i] = std::clamp(z, 0, 0xFFFFFF);
        out.FinalW[i] = w;
    }
    const size_t at = Verts.size();
    Verts.resize(at + 10);
    std::copy(v, v + n, Verts.begin() + (ptrdiff_t)at);
}

const Frame3D& Scene3D::At(float alpha, float stretchFrom, float stretchTo)
{
    const Frame3D& c = *Now;
    Polys.clear();
    Verts.clear();
    const float back = 1.0f - alpha;
    SentPolygon mid;
    auto along = [&](s32 a, s32 b) { return (s32)std::lround(a + ((double)b - a) * alpha); };
    auto shift = [&](SentPolygon& p, float dx, float dy) {
        for (int v = 0; v < p.NumVertices; v++)
        {
            s32* q = p.Vertices[v].Position;
            q[0] += (s32)std::lround(dx * q[3]);
            q[1] += (s32)std::lround(dy * q[3]);
        }
    };
    if (!Moving || alpha >= 1.0f)
        for (size_t i = 0; i < c.Sent.size(); i++)
        {
            if (!Hidden || !(*Hidden)[i]) Emit(c.Sent[i]);
        }
    else
        for (size_t i = 0; i < c.Sent.size(); i++)
        {
            if (Hidden && (*Hidden)[i]) continue;
            const Match& t = Matches[i];
            if (t.before < 0 && t.dx == 0.0f && t.dy == 0.0f)
            {
                Emit(c.Sent[i]);
                continue;
            }
            mid = c.Sent[i];
            if (t.before < 0) shift(mid, -t.dx * back, -t.dy * back);
            else
            {
                const SentPolygon& q = Before->Sent[t.before];
                for (int v = 0; v < mid.NumVertices; v++)
                {
                    auto& a = mid.Vertices[v];
                    const auto& b = q.Vertices[v];
                    for (int k = 0; k < 4; k++) a.Position[k] = along(b.Position[k], a.Position[k]);
                    for (int k = 0; k < 3; k++) a.Color[k] = (along(b.Color[k], a.Color[k]) & ~0xFFF) + 0xFFF;
                }
                bool scrolls = true;
                for (int v = 0; v < mid.NumVertices && scrolls; v++)
                    for (int k = 0; k < 2; k++)
                        if (std::abs(mid.Vertices[v].TexCoords[k] - q.Vertices[v].TexCoords[k]) > kTexScroll) scrolls = false;
                if (scrolls && mid.TexParam == q.TexParam)
                    for (int v = 0; v < mid.NumVertices; v++)
                        for (int k = 0; k < 2; k++)
                            mid.Vertices[v].TexCoords[k] = (s16)along(q.Vertices[v].TexCoords[k], mid.Vertices[v].TexCoords[k]);
            }
            Emit(mid);
        }
    for (int i : HeldTiles)
    {
        mid = Before->Sent[i];
        shift(mid, ScrollX * alpha, ScrollY * alpha);
        Emit(mid);
    }

    // Opaque ones first, then by the lines they are on, as the DS sorts them.
    const u32 n = (u32)Polys.size();
    Sorted.clear();
    for (u32 i = 0; i < n; i++) if (!Polys[i].Translucent) Sorted.push_back({Polys[i].SortKey, i});
    const size_t opaque = Sorted.size();
    for (u32 i = 0; i < n; i++) if (Polys[i].Translucent) Sorted.push_back({Polys[i].SortKey, i});
    std::stable_sort(Sorted.begin(), c.ManualSort ? Sorted.begin() + (ptrdiff_t)opaque : Sorted.end(),
                     [](const Order& a, const Order& b) { return a.key < b.key; });

    Out.CopyState(c);
    Out.HiresScale = Hires;
    Out.Polys.resize(n);
    Out.Verts.resize((size_t)n * 10);
    for (u32 i = 0; i < n; i++)
    {
        Out.Polys[i] = Polys[Sorted[i].index];
        std::copy_n(Verts.begin() + (ptrdiff_t)Sorted[i].index * 10, 10, Out.Verts.begin() + (ptrdiff_t)i * 10);
    }
    Out.RenderNumPolygons = n;
    Out.Relink();

    if (stretchTo > stretchFrom)
    {
        const s32 x0 = (s32)std::lround((stretchFrom + 1.0f) * Hires), x1 = (s32)std::lround((stretchTo - 1.0f) * Hires);
        for (u32 i = 0; i < n; i++)
        {
            Vertex* v = &Out.Verts[(size_t)i * 10];
            s32 lo = INT32_MAX, hi = INT32_MIN;
            for (u32 k = 0; k < Out.Polys[i].NumVertices; k++) lo = std::min(lo, v[k].HiresPosition[0]), hi = std::max(hi, v[k].HiresPosition[0]);
            if (lo > x0 || hi < x1) continue;
            for (u32 k = 0; k < Out.Polys[i].NumVertices; k++)
                if (v[k].HiresPosition[0] <= x0) v[k].HiresPosition[0] = v[k].FinalPosition[0] = 0;
                else if (v[k].HiresPosition[0] >= x1) v[k].HiresPosition[0] = 256 * Hires, v[k].FinalPosition[0] = 256;
        }
    }
    return Out;
}

int Scene3D::DifferFromDS()
{
    if (!Ready()) return 0;
    std::vector<int> held;
    held.swap(HeldTiles);
    const std::vector<char>* hidden = std::exchange(Hidden, nullptr);      // (what other models stand in for is compared too)
    const u32 curtain = std::exchange(CurtainEnd, 0);
    Hires = 16;
    const Frame3D& a = At(1.0f);
    Hires = 256;
    Hidden = hidden;
    CurtainEnd = curtain;
    held.swap(HeldTiles);
    const Frame3D& b = *Now;
    int differ = std::abs((int)a.Polys.size() - (int)b.Polys.size());
    for (size_t i = 0; i < a.Polys.size() && i < b.Polys.size(); i++)
    {
        const Polygon &p = a.Polys[i], &q = b.Polys[i];
        bool same = p.NumVertices == q.NumVertices && p.Attr == q.Attr && p.TexParam == q.TexParam && p.TexPalette == q.TexPalette &&
                    p.Translucent == q.Translucent && p.IsShadow == q.IsShadow && p.IsShadowMask == q.IsShadowMask && p.Type == q.Type &&
                    p.FacingView == q.FacingView && p.Degenerate == q.Degenerate && p.WBuffer == q.WBuffer && p.SortKey == q.SortKey;
        for (u32 k = 0; same && k < p.NumVertices; k++)
        {
            const Vertex &v = a.Verts[i * 10 + k], &w = b.Verts[i * 10 + k];
            same = p.FinalZ[k] == q.FinalZ[k] && p.FinalW[k] == q.FinalW[k] &&
                   !memcmp(v.HiresPosition, w.HiresPosition, sizeof v.HiresPosition) &&
                   !memcmp(v.FinalPosition, w.FinalPosition, sizeof v.FinalPosition) &&
                   !memcmp(v.FinalColor, w.FinalColor, sizeof v.FinalColor) && !memcmp(v.TexCoords, w.TexCoords, sizeof v.TexCoords);
        }
        differ += !same;
    }
    return differ;
}

void Scene3D::Dump(const std::string& path) const
{
    FILE* f = fopen(path.c_str(), "w");
    if (!f) return;
    fprintf(f, "scroll %.2f %.2f, %d polygons paired, %d not, %zu tiles held\n", ScrollX * 128, -ScrollY * 96, PairedCount, UnpairedCount,
            HeldTiles.size());
    for (const Run& r : Runs)
    {
        const Match* t = Moving && r.count ? &Matches[r.first] : nullptr;
        int single = 0;
        for (int i = 0; t && i < r.count; i++) single += t[i].before >= 0;
        fprintf(f, "%08X %08X: %4d polygons at %7.2f %7.2f, %s, %d on their own, moves %.2f %.2f\n", r.owner, r.part, r.count,
                128 + r.x * 128, 96 - r.y * 96, r.partner >= 0 ? "paired" : "new", single, t ? t->dx * 128 : 0.0f, t ? -t->dy * 96 : 0.0f);
    }
    fclose(f);
}
}
