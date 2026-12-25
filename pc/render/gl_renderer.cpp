// The program's own renderer for the DS picture (gl_renderer.h).
//
// The shader follows melonDS's software 2D renderer (GPU2D_Soft.cpp, GPU2D.cpp; GPL-3.0-or-later)
// rule for rule: the layer order (priority 3 to 0, BG3 to BG0, then sprites), the two topmost
// pixels and their color effects, windows, master brightness and the conversion to 8-bit color,
// each pixel's value computed the same way. It samples each layer at a position instead of
// walking a scanline, so it can draw at any scale: at scale 1 the positions are the DS's own.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "gl_renderer.h"
#include "PC/Link.hpp"
#include "PC/Values.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "frontend/glad/glad.h"

namespace render
{
namespace
{
// Per-line registers in the shader's buffer (uLines), 32 words a line.
enum
{
    L_DispCnt = 0, L_BGCnt01 = 1, L_BGCnt23 = 2, L_BGPos0 = 3, L_XRef0 = 7, L_YRef0 = 8, L_XRef1 = 9, L_YRef1 = 10,
    L_AB0 = 11, L_CD0 = 12, L_AB1 = 13, L_CD1 = 14, L_Win0 = 15, L_Win1 = 16, L_WinCnt = 17, L_WinAct = 18,
    L_Blend = 19, L_EVY = 20, L_VCount = 21, L_Enabled = 22, L_Words = 32
};
// The palette buffer (uPal): standard BG 0-255, standard OBJ 256-511, BG extended 512-16895, OBJ extended 16896-20991.
const int kPalStdObj = 256, kPalExtBG = 512, kPalExtObj = 512 + 16384, kPalSize = 512 + 16384 + 4096;
const int kListStride = 129;   // per line: the count, then up to 128 sprite numbers

const char* kVertex = R"(#version 330 core
void main()
{
    // One triangle over the whole target.
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";

const char* kFragment = R"(#version 330 core
uniform usamplerBuffer uBG, uOBJ, uPal, uOAM, uLines, uList;
uniform samplerBuffer uScroll, uSprPos;
uniform usampler2D u3D;
uniform sampler2D u3DHi;        // the 3D layer drawn by the GPU (GL3D): b, g, r (/63), alpha (/31)
uniform bool uHi3D;
uniform float uWide;             // this screen's width in DS pixels (256, or a wide view's)
uniform float u3DWide;           // the width the game's 3D covers (squeezed into 256 pixels by the game)
uniform uint uNarrow;            // what of that picture ends where it does, or goes on beside it (Frame::narrowLayers)
uniform float uShift;            // the 2D picture moved right by this (a 256-pixel picture in the middle of a wide screen)
// A level's terrain BG drawn from the whole level's map (render/level_layer.h): uLevel holds the
// chunk table (512), the chunks (256 tile numbers each) and, from uLevelEntries, 4 BG entries a tile.
uniform usamplerBuffer uLevel;
uniform int uLevelBG;            // the BG drawn so (-1: none)
uniform ivec2 uLevelOrigin;      // the level's place of the BG's own (0, 0)
uniform int uLevelLoop;          // a level that loops: x masked so (0xFFFF: no)
uniform int uLevelEntries;
uniform uint uLevelChunkCount, uLevelTileCount;
uniform float u3DShift;          // the 3D layer moved right by this
uniform vec2 u3DScale;          // its size over 256x192
uniform int uEngine;
uniform vec2 uScale;
uniform uint uBGMask, uOBJMask;
// A piece of the HUD (GLRenderer::HudPiece): the layers of it (0: the whole screen is drawn), its place on its own screen in
// DS pixels, on the target in the target's; the top screen's lines, for its windows and fade.
uniform uint uPieceLayers;
uniform vec4 uPieceFrom, uPieceTo;
uniform uint uPiece;             // (its number: the HUD's list has it beside each sprite's)
uniform vec2 uOpacity;            // of its sprites, its BGs
uniform vec2 uTopScale;
uniform float uTopWide;
uniform usamplerBuffer uTopLines;
out vec4 oColor;

uint L(int line, int i) { return texelFetch(uLines, line * 32 + i).r; }
uint bg8(uint a) { return texelFetch(uBG, int(a & uBGMask)).r; }
uint bg16(uint a) { return bg8(a) | (bg8(a + 1u) << 8); }
uint obj8(uint a) { return texelFetch(uOBJ, int(a & uOBJMask)).r; }
uint pal(int i) { return texelFetch(uPal, i).r; }
// A 15-bit color as the 2D renderer keeps it: 6 bits a channel.
uint rgb6(uint c) { return ((c & 0x1Fu) << 1) | (((c & 0x3E0u) >> 4) << 8) | (((c & 0x7C00u) >> 9) << 16); }

uint tilesetBase(uint dispCnt, uint bgcnt)
{
    uint t = (bgcnt & 0x3Cu) << 12;
    if (uEngine == 0) t += (dispCnt & 0x07000000u) >> 8;
    return t;
}
uint tilemapBase(uint dispCnt, uint bgcnt)
{
    uint m = (bgcnt & 0x1F00u) << 3;
    if (uEngine == 0) m += (dispCnt & 0x38000000u) >> 11;
    return m;
}

// DrawBG_Text: the pixel (6-bit color, flag in bits 24-31), 0 when transparent.
uint bgText(int n, int line, float u, float v, uint dispCnt, uint bgcnt)
{
    uint xpos = uint(int(floor(texelFetch(uScroll, line * 12 + n * 2).r + u))) & 0xFFFFu;
    uint yoff = uint(int(floor(texelFetch(uScroll, line * 12 + n * 2 + 1).r + v))) & 0xFFFFu;
    uint tileset = tilesetBase(dispCnt, bgcnt);
    uint tilemap = tilemapBase(dispCnt, bgcnt);
    uint widexmask = (bgcnt & 0x4000u) != 0u ? 0x100u : 0u;
    if ((bgcnt & 0x8000u) != 0u)
    {
        tilemap += (yoff & 0x1F8u) << 3;
        if ((bgcnt & 0x4000u) != 0u) tilemap += (yoff & 0x100u) << 3;
    }
    else tilemap += (yoff & 0xF8u) << 3;
    uint tile = bg16(tilemap + ((xpos & 0xF8u) >> 2) + ((xpos & widexmask) << 3));
    uint ty = (tile & 0x800u) != 0u ? 7u - (yoff & 7u) : (yoff & 7u);
    uint tx = (tile & 0x400u) != 0u ? 7u - (xpos & 7u) : (xpos & 7u);
    uint color;
    if ((bgcnt & 0x80u) != 0u)
    {
        uint c = bg8(tileset + ((tile & 0x3FFu) << 6) + (ty << 3) + tx);
        if (c == 0u) return 0u;
        if ((dispCnt & 0x40000000u) != 0u)
        {
            int slot = (n < 2 && (bgcnt & 0x2000u) != 0u) ? 2 + n : n;
            color = pal(512 + slot * 4096 + int(tile >> 12) * 256 + int(c));
        }
        else color = pal(int(c));
    }
    else
    {
        uint b = bg8(tileset + ((tile & 0x3FFu) << 5) + (ty << 2) + (tx >> 1));
        uint c = (tx & 1u) != 0u ? (b >> 4) : (b & 0xFu);
        if (c == 0u) return 0u;
        color = pal(int((tile & 0xF000u) >> 8) + int(c));
    }
    return rgb6(color) | (0x01000000u << n);
}

// The affine BGs' position in the map (1/256 pixel) at (u, v): the line's reference point plus
// the line's matrix; at the DS's own pixel positions exactly what DrawBG_Affine steps through.
void affinePos(int n, int line, float u, float v, out uint fX, out uint fY)
{
    int k = n - 2;
    int refX = int(L(line, 7 + k * 2)), refY = int(L(line, 8 + k * 2));
    uint ab = L(line, 11 + k * 2), cd = L(line, 12 + k * 2);
    int A = int(ab << 16) >> 16, B = int(ab) >> 16, C = int(cd << 16) >> 16, D = int(cd) >> 16;
    float dy = v - float(line);
    // (uScroll holds, for an affine BG, how far its reference point is moved between two frames)
    float ox = texelFetch(uScroll, line * 12 + n * 2).r, oy = texelFetch(uScroll, line * 12 + n * 2 + 1).r;
    // (and from 8 on, its matrix's change along the line: a camera that zooms)
    float oa = texelFetch(uScroll, line * 12 + 8 + k * 2).r, oc = texelFetch(uScroll, line * 12 + 9 + k * 2).r;
    fX = uint(refX + int(round(u * (float(A) + oa) + dy * float(B) + ox)));
    fY = uint(refY + int(round(u * (float(C) + oc) + dy * float(D) + oy)));
}

uint bgAffine(int n, int line, float u, float v, uint dispCnt, uint bgcnt)
{
    uint fX, fY;
    affinePos(n, line, u, v, fX, fY);
    uint size = (bgcnt >> 14) & 3u;
    uint coordmask = ((0x8000u << size) - 1u) & ~0x7FFu;   // 0x07800, 0x0F800, 0x1F800, 0x3F800
    uint yshift = 7u + size - 3u;
    uint overflow = (bgcnt & 0x2000u) != 0u ? 0u : ~(coordmask | 0x7FFu);
    if (((fX | fY) & overflow) != 0u) return 0u;
    uint tileset = tilesetBase(dispCnt, bgcnt), tilemap = tilemapBase(dispCnt, bgcnt);
    uint tile = bg8(tilemap + ((((fY & coordmask) >> 11) << yshift) + ((fX & coordmask) >> 11)));
    uint c = bg8(tileset + (tile << 6) + (((fY >> 8) & 7u) << 3) + ((fX >> 8) & 7u));
    if (c == 0u) return 0u;
    return rgb6(pal(int(c))) | (0x01000000u << n);
}

// The BG map entry at a place of the level (pixels), from the whole level's map: its chunk, the tile
// number there, the tile's entry for that 8x8 quarter. Outside the level: 0 (nothing drawn).
uint levelEntry(int x, int y)
{
    if (uLevelLoop != 0xFFFF) x &= uLevelLoop;
    if (x < 0 || y < 0 || x >= 8192 || y >= 4096) return 0u;
    uint chunk = texelFetch(uLevel, ((y >> 8) << 5) + (x >> 8)).r;
    if (chunk >= uLevelChunkCount) return 0u;
    uint t = texelFetch(uLevel, 512 + int(chunk) * 256 + ((y >> 4) & 15) * 16 + ((x >> 4) & 15)).r;
    if (t >= uLevelTileCount) return 0u;
    return texelFetch(uLevel, uLevelEntries + int(t) * 4 + ((y >> 3) & 1) * 2 + ((x >> 3) & 1)).r;
}

uint bgExtended(int n, int line, float u, float v, uint dispCnt, uint bgcnt)
{
    uint fX, fY;
    affinePos(n, line, u, v, fX, fY);
    uint size = (bgcnt >> 14) & 3u;
    if ((bgcnt & 0x80u) != 0u)
    {
        // bitmaps
        uint xmask = size == 0u ? 0x07FFFu : size == 1u ? 0x0FFFFu : 0x1FFFFu;
        uint ymask = size == 0u ? 0x07FFFu : size == 3u ? 0x1FFFFu : 0x0FFFFu;
        uint yshift = size == 0u ? 7u : size == 1u ? 8u : 9u;
        if ((bgcnt & 0x2000u) == 0u && ((fX & ~xmask) != 0u || (fY & ~ymask) != 0u)) return 0u;
        uint base = (bgcnt & 0x1F00u) << 6;
        uint off = (((fY & ymask) >> 8) << yshift) + ((fX & xmask) >> 8);
        if ((bgcnt & 0x4u) != 0u)
        {
            uint color = bg16(base + (off << 1));
            if ((color & 0x8000u) == 0u) return 0u;
            return rgb6(color) | (0x01000000u << n);
        }
        uint c = bg8(base + off);
        if (c == 0u) return 0u;
        return rgb6(pal(int(c))) | (0x01000000u << n);
    }
    // 16-bit tiles, as the text BGs have them
    uint coordmask = ((0x8000u << size) - 1u) & ~0x7FFu;   // 0x07800, 0x0F800, 0x1F800, 0x3F800
    uint yshift = 7u + size - 3u;
    uint overflow = (bgcnt & 0x2000u) != 0u ? 0u : ~(coordmask | 0x7FFu);
    uint tileset = tilesetBase(dispCnt, bgcnt), tilemap = tilemapBase(dispCnt, bgcnt);
    uint tile, tx = (fX >> 8) & 7u, ty = (fY >> 8) & 7u;
    if (uEngine == 0 && n == uLevelBG)
    {
        // The level's terrain: the tile at this place in the whole level (as the game would write it)
        tile = levelEntry((int(fX) >> 8) + uLevelOrigin.x, (int(fY) >> 8) + uLevelOrigin.y);
    }
    else
    {
        if (((fX | fY) & overflow) != 0u) return 0u;
        tile = bg16(tilemap + (((((fY & coordmask) >> 11) << yshift) + ((fX & coordmask) >> 11)) << 1));
    }
    if ((tile & 0x400u) != 0u) tx = 7u - tx;
    if ((tile & 0x800u) != 0u) ty = 7u - ty;
    uint c = bg8(tileset + ((tile & 0x3FFu) << 6) + (ty << 3) + tx);
    if (c == 0u) return 0u;
    uint color = (dispCnt & 0x40000000u) != 0u ? pal(512 + n * 4096 + int(tile >> 12) * 256 + int(c)) : pal(int(c));
    return rgb6(color) | (0x01000000u << n);
}

// The BG n's pixel in this mode (DrawScanlineBGMode, ...7): 0 when transparent or not drawn.
uint drawBG(int n, uint mode, int line, int x, float u, float v, uint dispCnt, uint bgcnt)
{
    if (n == 0 && uEngine == 0 && (dispCnt & 0x8u) != 0u)
    {
        // the 3D layer (DrawBG_3D), with its X scroll (GPU3D::GetLine)
        uint xs = L(line, 21) >> 16;
        int xoff = (xs & 0x100u) != 0u ? int(xs) - 512 : int(xs);
        if (uHi3D)
        {
            // (a wide view's 3D is squeezed into 256 pixels by the game: stretched back here)
            float sx = (gl_FragCoord.x / uScale.x - u3DShift) * (256.0 / u3DWide) + float(xoff);
            if (sx < 0.0 || sx >= 256.0) return 0u;
            // (GL3D keeps the DS's orientation: its row 0 is the top line, as melonDS's compositor reads it)
            float sy = 192.0 - gl_FragCoord.y / uScale.y;
            ivec2 t = ivec2(int(floor(sx * u3DScale.x)), int(floor(sy * u3DScale.y)));
            vec4 c = texelFetch(u3DHi, t, 0);
            uint a = uint(round(c.a * 31.0));
            if (a == 0u) return 0u;
            return uint(round(c.b * 63.0)) | (uint(round(c.g * 63.0)) << 8) | (uint(round(c.r * 63.0)) << 16) |
                   (a << 24) | 0x40000000u;
        }
        int src = int(floor((float(x) - u3DShift) * (256.0 / u3DWide))) + xoff;
        if (src < 0 || src > 255) return 0u;
        uint c = texelFetch(u3D, ivec2(src, line), 0).r;
        if ((c >> 24) == 0u) return 0u;
        return c | 0x40000000u;
    }
    if (mode == 6u) return 0u;
    if (n == 3)
    {
        if (mode == 7u) return 0u;
        if (mode >= 3u) return bgExtended(3, line, u, v, dispCnt, bgcnt);
        if (mode >= 1u) return bgAffine(3, line, u, v, dispCnt, bgcnt);
        return bgText(3, line, u, v, dispCnt, bgcnt);
    }
    if (n == 2)
    {
        if (mode == 7u) return 0u;
        if (mode == 5u) return bgExtended(2, line, u, v, dispCnt, bgcnt);
        if (mode == 4u || mode == 2u) return bgAffine(2, line, u, v, dispCnt, bgcnt);
        return bgText(2, line, u, v, dispCnt, bgcnt);
    }
    return bgText(n, line, u, v, dispCnt, bgcnt);
}

const int kSpriteW[16] = int[16](8, 16, 8, 8, 16, 32, 8, 8, 32, 32, 16, 8, 64, 64, 32, 8);
const int kSpriteH[16] = int[16](8, 8, 16, 8, 16, 8, 32, 8, 32, 16, 32, 8, 64, 32, 64, 8);

// The sprite pixel here (DrawSprites, DrawSprite_Normal, InterleaveSprites): the first opaque one
// in the DS's order (priority, then OAM number); false when none.
bool objPixel(int line, float u, float v, uint dispCnt, out uint pix, out uint prio)
{
    int base = line * 129;
    int count = int(texelFetch(uList, base).r);
    for (int j = 0; j < count; j++)
    {
        uint entry = texelFetch(uList, base + 1 + j).r;
        if (uPieceLayers != 0u && entry >> 8 != uPiece) continue;
        int num = int(entry & 0xFFu);
        uint a0 = texelFetch(uOAM, num * 4).r, a1 = texelFetch(uOAM, num * 4 + 1).r, a2 = texelFetch(uOAM, num * 4 + 2).r;
        int size = int((a0 >> 14) | ((a1 & 0xC000u) >> 12));
        int w = kSpriteW[size], h = kSpriteH[size];
        bool affine = (a0 & 0x100u) != 0u;
        // (an affine sprite with the double-size bit is drawn in a box twice its size)
        int bw = affine && (a0 & 0x200u) != 0u ? w * 2 : w, bh = affine && (a0 & 0x200u) != 0u ? h * 2 : h;
        float lxf = u - texelFetch(uSprPos, num * 2).r;
        if (lxf < 0.0 || lxf >= float(bw)) continue;
        float lyf = mod(v - texelFetch(uSprPos, num * 2 + 1).r, 256.0);
        if (lyf >= float(bh)) continue;
        int lx, ly;
        if (affine)
        {
            // DrawSprite_Rotscale: the texel through the sprite's matrix (OAM group (attr1 >> 9) & 31,
            // parameters at halfwords 3, 7, 11, 15 of the group), from the box's center; at a scale
            // above 1 the sub-pixel position turns it smoothly.
            int grp = int((a1 >> 9) & 0x1Fu) * 16;
            float pa = float(int(texelFetch(uOAM, grp + 3).r << 16) >> 16), pb = float(int(texelFetch(uOAM, grp + 7).r << 16) >> 16);
            float pc = float(int(texelFetch(uOAM, grp + 11).r << 16) >> 16), pd = float(int(texelFetch(uOAM, grp + 15).r << 16) >> 16);
            float cx = lxf - float(bw >> 1), cy = lyf - float(bh >> 1);
            int rx = int(floor(cx * pa + cy * pb)) + (w << 7), ry = int(floor(cx * pc + cy * pd)) + (h << 7);
            if (rx < 0 || ry < 0 || rx >= (w << 8) || ry >= (h << 8)) continue;
            lx = rx >> 8;
            ly = ry >> 8;
        }
        else
        {
            lx = int(floor(lxf));
            ly = int(floor(lyf));
            if ((a1 & 0x1000u) != 0u) lx = w - 1 - lx;
            if ((a1 & 0x2000u) != 0u) ly = h - 1 - ly;
        }
        bool c256 = (a0 & 0x2000u) != 0u;
        uint tilenum = a2 & 0x3FFu, tile;
        if ((dispCnt & 0x10u) != 0u)
            tile = (tilenum << ((dispCnt >> 20) & 3u)) + ((uint(ly >> 3) * uint(w >> 3)) << (c256 ? 1u : 0u));
        else
            tile = tilenum + uint(ly >> 3) * 0x20u;
        uint c;
        if (c256) c = obj8((tile << 5) + (uint(ly & 7) << 3) + (uint(lx >> 3) << 6) + uint(lx & 7));
        else
        {
            uint b = obj8((tile << 5) + (uint(ly & 7) << 2) + (uint(lx >> 3) << 5) + uint((lx & 7) >> 1));
            c = (lx & 1) != 0 ? (b >> 4) : (b & 0xFu);
        }
        if (c == 0u) continue;
        uint color;
        if (c256) color = (dispCnt & 0x80000000u) != 0u ? pal(16896 + int((a2 >> 12) * 256u + c)) : pal(256 + int(c));
        else color = pal(256 + int(((a2 >> 12) << 4) + c));
        prio = (a2 >> 10) & 3u;
        pix = rgb6(color) | ((((a0 >> 10) & 3u) == 1u ? 0x80u : 0x10u) << 24);
        return true;
    }
    return false;
}

// Unit::CalculateWindowMask: a window's horizontal state at x, from its state where the line
// starts and the events at x1 (on) and x2 (off, first when both are at the same place).
bool winActive(uint start, uint x1, uint x2, uint x)
{
    if ((start & 1u) == 0u) return false;
    bool h = (start & 2u) != 0u;
    bool e1 = x1 <= x, e2 = x2 <= x;
    if (e1 || e2) h = !(e2 && (!e1 || x2 >= x1));
    return h;
}

uint windowMask(uint dispCnt, uint winCnt, uint act, uint w0, uint w1, int x)
{
    uint wm = (winCnt >> 16) & 0xFFu;
    if ((dispCnt & 0x4000u) != 0u)
    {
        if (winActive((act >> 8) & 0xFFu, w1 & 0xFFu, (w1 >> 8) & 0xFFu, uint(x))) wm = (winCnt >> 8) & 0xFFu;
    }
    if ((dispCnt & 0x2000u) != 0u)
    {
        if (winActive(act & 0xFFu, w0 & 0xFFu, (w0 >> 8) & 0xFFu, uint(x))) wm = winCnt & 0xFFu;
    }
    return wm;
}

uint blend4(uint a, uint b, uint eva, uint evb)
{
    uint r = min(((a & 0x3Fu) * eva + (b & 0x3Fu) * evb + 8u) >> 4, 63u);
    uint g = min((((a >> 8) & 0x3Fu) * eva + ((b >> 8) & 0x3Fu) * evb + 8u) >> 4, 63u);
    uint bl = min((((a >> 16) & 0x3Fu) * eva + ((b >> 16) & 0x3Fu) * evb + 8u) >> 4, 63u);
    return r | (g << 8) | (bl << 16) | 0xFF000000u;
}
uint blend5(uint a, uint b)
{
    uint eva = ((a >> 24) & 0x1Fu) + 1u, evb = 32u - eva;
    if (eva == 32u) return a;
    uint r = min(((a & 0x3Fu) * eva + (b & 0x3Fu) * evb + 16u) >> 5, 63u);
    uint g = min((((a >> 8) & 0x3Fu) * eva + ((b >> 8) & 0x3Fu) * evb + 16u) >> 5, 63u);
    uint bl = min((((a >> 16) & 0x3Fu) * eva + ((b >> 16) & 0x3Fu) * evb + 16u) >> 5, 63u);
    return r | (g << 8) | (bl << 16) | 0xFF000000u;
}
uint channelUp(uint c, uint f, uint bias) { return c + ((((63u - c) * f) + bias) >> 4); }
uint channelDown(uint c, uint f, uint bias) { return c - (((c * f) + bias) >> 4); }
uint brightUp(uint v, uint f, uint bias)
{
    return channelUp(v & 0x3Fu, f, bias) | (channelUp((v >> 8) & 0x3Fu, f, bias) << 8) |
           (channelUp((v >> 16) & 0x3Fu, f, bias) << 16) | 0xFF000000u;
}
uint brightDown(uint v, uint f, uint bias)
{
    return channelDown(v & 0x3Fu, f, bias) | (channelDown((v >> 8) & 0x3Fu, f, bias) << 8) |
           (channelDown((v >> 16) & 0x3Fu, f, bias) << 16) | 0xFF000000u;
}

// SoftRenderer::ColorComposite
uint composite(uint val1, uint val2, uint wm, uint blendCnt, uint eva, uint evb, uint evy)
{
    uint flag1 = val1 >> 24, flag2 = val2 >> 24;
    uint target2 = (flag2 & 0x80u) != 0u ? 0x1000u : (flag2 & 0x40u) != 0u ? 0x0100u : (flag2 << 8);
    uint effect = 0u;
    if ((flag1 & 0x80u) != 0u && (blendCnt & target2) != 0u)
    {
        effect = 1u;
        if ((flag1 & 0x40u) != 0u) { eva = flag1 & 0x1Fu; evb = 16u - eva; }
    }
    else if ((flag1 & 0x40u) != 0u && (blendCnt & target2) != 0u) effect = 4u;
    else
    {
        if ((flag1 & 0x80u) != 0u) flag1 = 0x10u;
        else if ((flag1 & 0x40u) != 0u) flag1 = 0x01u;
        if ((blendCnt & flag1) != 0u && (wm & 0x20u) != 0u)
        {
            effect = (blendCnt >> 6) & 3u;
            if (effect == 1u && (blendCnt & target2) == 0u) effect = 0u;
        }
    }
    if (effect == 1u) return blend4(val1, val2, eva, evb);
    if (effect == 2u) return brightUp(val1, evy, 0x8u);
    if (effect == 3u) return brightDown(val1, evy, 0x7u);
    if (effect == 4u) return blend5(val1, val2);
    return val1;
}

)";

// (kFragment's other part, without a texture pack)
const char* kFragmentPlain = R"(
// A piece's pixel at a place of its own screen: 6-bit color, or 0 for none. What is over what goes as on the screen.
uint piecePixel(vec2 at)
{
    if (at.x < 0.0 || at.y < 0.0 || at.y >= 192.0) return 0u;
    int line = int(floor(at.y));
    uint dispCnt = L(line, 0), mode = dispCnt & 7u;
    if ((L(line, 21) & 0xFFFFu) > 192u || (uEngine == 1 && L(line, 22) == 0u) || ((dispCnt >> 16) & 3u) != 1u ||
        (dispCnt & 0x80u) != 0u) return 0u;
    uint cnt01 = L(line, 1), cnt23 = L(line, 2);
    uint bgcnt[4] = uint[4](cnt01 & 0xFFFFu, cnt01 >> 16, cnt23 & 0xFFFFu, cnt23 >> 16);
    uint opix = 0u, oprio = 0u;
    bool hasObj = (uPieceLayers & 16u) != 0u && (dispCnt & 0x1000u) != 0u && objPixel(line, at.x, at.y, dispCnt, opix, oprio);
    for (uint p = 0u; p < 4u; p++)
    {
        if (hasObj && oprio == p) return opix;
        for (int n = 0; n < 4; n++)
        {
            if ((uPieceLayers & dispCnt >> 8 & (1u << n)) == 0u || (bgcnt[n] & 3u) != p) continue;
            uint px = drawBG(n, mode, line, int(at.x), at.x, at.y, dispCnt, bgcnt[n]);
            if (px != 0u) return px;
        }
    }
    return 0u;
}

vec4 piece()
{
    // The top screen here: its windows (a level's opening and closing) hide the piece as they do the game's own sprites.
    vec2 at = vec2(gl_FragCoord.x, 192.0 * uTopScale.y - gl_FragCoord.y);
    int line = clamp(int(at.y / uTopScale.y), 0, 191), x = clamp(int(at.x / uTopScale.x), 0, uTopWide > 256.0 ? 254 : 255);
    #define T(i) texelFetch(uTopLines, line * 32 + (i)).r
    uint dispCnt = T(0);
    if ((dispCnt & 0xE000u) != 0u && (windowMask(dispCnt, T(17), T(18), T(15), T(16), x) & 0x10u) == 0u) return vec4(0.0);
    // (four places in the pixel: a piece is not drawn at a whole scale)
    vec4 sum = vec4(0.0);
    for (int i = 0; i < 4; i++)
    {
        vec2 q = at + vec2((i & 1) != 0 ? 0.25 : -0.25, (i & 2) != 0 ? 0.25 : -0.25);
        uint c = piecePixel(uPieceFrom.xy + (q - uPieceTo.xy) / uPieceTo.zw * uPieceFrom.zw);
        if (c != 0u) sum += vec4(float(c & 0x3Fu) / 63.0, float((c >> 8) & 0x3Fu) / 63.0, float((c >> 16) & 0x3Fu) / 63.0, 1.0) *
                            (c >= 0x10000000u ? uOpacity.x : uOpacity.y);
    }
    sum /= 4.0;
    uint mb = T(20) >> 16;
    float f = float(min(mb & 0x1Fu, 16u)) / 16.0;
    if ((mb >> 14) == 1u) sum.rgb = mix(sum.rgb, vec3(sum.a), f);
    else if ((mb >> 14) == 2u) sum.rgb *= 1.0 - f;
    return sum;
}

void main()
{
    if (uPieceLayers != 0u) { oColor = piece(); return; }
    float dsx = gl_FragCoord.x / uScale.x;
    float dsy = 192.0 - gl_FragCoord.y / uScale.y;
    // Where each layer is sampled: the top-left of this sub-pixel, so that at scale 1 it is the DS's
    // own pixel position (the 2D layers' moved by uShift; x is the screen's, for the 3D layer).
    float u = dsx - uShift - 0.5 / uScale.x, v = dsy - 0.5 / uScale.y;
    int line = clamp(int(floor(dsy)), 0, 191);
    int x = clamp(int(floor(dsx)), 0, int(uWide) - 1);
    // (the windows' edges are 8-bit: before the first column, its state goes on; past the last, the
    // one before it, as a window from 0 to 255, the game's whole screen, leaves out column 255; on a
    // wide screen, column 255 too, where that would be a line across the picture)
    int wx = int(floor(dsx - uShift));
    wx = wx < 0 ? 0 : wx > (uWide > 256.0 ? 254 : 255) ? 254 : wx;
    uint dispCnt = L(line, 0);
    uint vcount = L(line, 21) & 0xFFFFu;
    uint dispmode = (dispCnt >> 16) & (uEngine == 1 ? 1u : 3u);
    if (vcount > 192u || (uEngine == 1 && L(line, 22) == 0u)) { oColor = vec4(1.0); return; }
    uint outc;
    if (dispmode == 0u) outc = 0x003F3F3Fu;
    else if ((dispCnt & 0x80u) != 0u) outc = 0xFF3F3F3Fu;
    else
    {
        uint top = rgb6(pal(0)) | 0x20000000u, second = top;
        uint wm = (dispCnt & 0xE000u) != 0u ? windowMask(dispCnt, L(line, 17), L(line, 18), L(line, 15), L(line, 16), wx) : 0xFFu;
        bool beside = u < 0.0 || u >= 256.0;
        if (beside) wm &= ~uNarrow;
        wm &= ~(uNarrow >> 16);
        uint mode = dispCnt & 7u;
        uint cnt01 = L(line, 1), cnt23 = L(line, 2);
        uint bgcnt[4] = uint[4](cnt01 & 0xFFFFu, cnt01 >> 16, cnt23 & 0xFFFFu, cnt23 >> 16);
        uint opix = 0u, oprio = 0u;
        bool hasObj = (dispCnt & 0x1000u) != 0u && objPixel(line, u, v, dispCnt, opix, oprio);
        for (int p = 3; p >= 0; p--)
        {
            for (int n = 3; n >= 0; n--)
            {
                if ((bgcnt[n] & 3u) != uint(p) || (dispCnt & (0x100u << n)) == 0u) continue;
                if ((wm & (1u << n)) == 0u) continue;
                uint px = drawBG(n, mode, line, x, beside && (uNarrow & (0x100u << n)) != 0u ? ((uNarrow >> 24) != 0u ? float(uNarrow >> 24) + 0.5 : u < 0.0 ? 0.5 : 255.5) : u, v, dispCnt, bgcnt[n]);
                if (px != 0u) { second = top; top = px; }
            }
            if (hasObj && oprio == uint(p) && (wm & 0x10u) != 0u) { second = top; top = opix; }
        }
        uint bl = L(line, 19);
        outc = composite(top, second, wm, bl & 0xFFFFu, (bl >> 16) & 0xFFu, bl >> 24, L(line, 20) & 0xFFu);
    }
    if (dispmode != 0u)
    {
        uint mb = L(line, 20) >> 16;
        uint f = min(mb & 0x1Fu, 16u);
        if ((mb >> 14) == 1u) outc = brightUp(outc, f, 0u);
        else if ((mb >> 14) == 2u) outc = brightDown(outc, f, 0xFu);
    }
    uint r = outc & 0x3Fu, g = (outc >> 8) & 0x3Fu, b = (outc >> 16) & 0x3Fu;
    oColor = vec4(float((r << 2) | (r >> 4)), float((g << 2) | (g >> 4)), float((b << 2) | (b >> 4)), 255.0) / 255.0;
}
)";

// With a texture pack (hdtex.h): the same picture put together in 8 bits a color, with smooth edges: a layer that covers a
// part of a pixel is mixed in by that much, over what the DS would show without it.
const char* kFragmentHd = R"(
uniform usamplerBuffer uHdMap, uHdSpr;   // HdTextures::MapTexture, SpriteTexture
uniform samplerBuffer uHdXf;             // Transforms
uniform sampler2DArray uHdTiles;         // Tiles
uniform ivec4 uHdBase;                   // TileBase
uniform ivec4 uHdGroundAt;               // GroundPlace
uniform float uHdLod;                    // how much smaller than the pack's pictures they are drawn
uniform sampler2D uBehind;               // Scenery's picture, in place of BG1 and BG3
uniform bool uHasBehind;

struct Px { vec3 c; float a; uint f; float ev; };   // color, how much it covers, the DS's flag of its layer, the 3D layer's alpha

vec3 color5(uint c) { return vec3(float(c & 31u), float((c >> 5) & 31u), float((c >> 10) & 31u)) / 31.0; }

// A tile of the pack at p (0-8 across it).
vec4 hdTile(uint e, vec2 p)
{
    uint t = (e & 0xFFFFu) - 1u;
    float edge = 0.5 * exp2(ceil(uHdLod));
    vec2 q = clamp(p * 8.0, edge, 64.0 - edge) + vec2(float(t & 31u), float((t >> 5) & 31u)) * 64.0;
    vec4 c = textureLod(uHdTiles, vec3(q / 2048.0, float(t >> 10)), uHdLod);
    int xf = int(e >> 16) * 3;
    if (xf != 0)
    {
        vec4 v = vec4(c.rgb, 1.0);
        c.rgb = clamp(vec3(dot(v, texelFetch(uHdXf, xf)), dot(v, texelFetch(uHdXf, xf + 1)), dot(v, texelFetch(uHdXf, xf + 2))), 0.0, 1.0);
    }
    return c;
}

// A character of a BG at p: the pack's, or the game's own pixels.
vec4 hdChar(int n, uint tileset, uint tile, vec2 p, bool c256, bool ext, int slot)
{
    if ((tile & 0x400u) != 0u) p.x = 8.0 - p.x;
    if ((tile & 0x800u) != 0u) p.y = 8.0 - p.y;
    uint ch = tile & 0x3FFu, row = c256 && !ext ? 0u : tile >> 12;
    if (int(tileset) == uHdBase[n])
    {
        uint e = texelFetch(uHdMap, n * 16384 + int(row * 1024u + ch)).r;
        if ((e & 0xFFFFu) != 0u) return hdTile(e, p);
    }
    uvec2 t = uvec2(clamp(ivec2(floor(p)), ivec2(0), ivec2(7)));
    uint c;
    if (c256) c = bg8(tileset + (ch << 6) + (t.y << 3) + t.x);
    else
    {
        uint b = bg8(tileset + (ch << 5) + (t.y << 2) + (t.x >> 1));
        c = (t.x & 1u) != 0u ? (b >> 4) : (b & 0xFu);
    }
    if (c == 0u) return vec4(0.0);
    return vec4(color5(pal(ext ? 512 + slot * 4096 + int(row) * 256 + int(c) : int(row * 16u + c))), 1.0);
}

vec4 hdText(int n, int line, float u, float v, uint dispCnt, uint bgcnt)
{
    float fx = texelFetch(uScroll, line * 12 + n * 2).r + u, fy = texelFetch(uScroll, line * 12 + n * 2 + 1).r + v;
    uint xpos = uint(int(floor(fx))) & 0xFFFFu, yoff = uint(int(floor(fy))) & 0xFFFFu;
    uint tilemap = tilemapBase(dispCnt, bgcnt);
    uint widexmask = (bgcnt & 0x4000u) != 0u ? 0x100u : 0u;
    if ((bgcnt & 0x8000u) != 0u)
    {
        tilemap += (yoff & 0x1F8u) << 3;
        if ((bgcnt & 0x4000u) != 0u) tilemap += (yoff & 0x100u) << 3;
    }
    else tilemap += (yoff & 0xF8u) << 3;
    uint tile = bg16(tilemap + ((xpos & 0xF8u) >> 2) + ((xpos & widexmask) << 3));
    bool c256 = (bgcnt & 0x80u) != 0u;
    return hdChar(n, tilesetBase(dispCnt, bgcnt), tile, vec2(float(xpos & 7u) + fract(fx), float(yoff & 7u) + fract(fy)), c256,
                  c256 && (dispCnt & 0x40000000u) != 0u, (n < 2 && (bgcnt & 0x2000u) != 0u) ? 2 + n : n);
}

// The affine BGs, with 8-bit tile numbers or 16-bit ones.
vec4 hdAffine(int n, int line, float u, float v, uint dispCnt, uint bgcnt, bool extended)
{
    uint fX, fY;
    affinePos(n, line, u, v, fX, fY);
    uint size = (bgcnt >> 14) & 3u;
    uint coordmask = ((0x8000u << size) - 1u) & ~0x7FFu;
    uint yshift = 7u + size - 3u;
    uint overflow = (bgcnt & 0x2000u) != 0u ? 0u : ~(coordmask | 0x7FFu);
    uint tilemap = tilemapBase(dispCnt, bgcnt), tile;
    if (extended && uEngine == 0 && n == uLevelBG)
    {
        ivec2 at = ivec2(int(fX) >> 8, int(fY) >> 8) + uLevelOrigin, block = (at >> 4) - uHdGroundAt.xy;
        if (block.x >= 0 && block.y >= 0 && block.x < uHdGroundAt.z && block.y < uHdGroundAt.w)
        {
            uint e = texelFetch(uHdMap, 65536 + (block.y * uHdGroundAt.z + block.x) * 4 + ((at.y >> 3) & 1) * 2 + ((at.x >> 3) & 1)).r;
            if (e == 0xFFFFFFFFu) return vec4(0.0);
            if ((e & 0xFFFFu) != 0u) return hdTile(e, vec2(float(fX & 0x7FFu), float(fY & 0x7FFu)) / 256.0);
        }
        tile = levelEntry(at.x, at.y);
    }
    else
    {
        if (((fX | fY) & overflow) != 0u) return vec4(0.0);
        uint at = (((fY & coordmask) >> 11) << yshift) + ((fX & coordmask) >> 11);
        tile = extended ? bg16(tilemap + (at << 1)) : bg8(tilemap + at);
    }
    return hdChar(n, tilesetBase(dispCnt, bgcnt), tile, vec2(float(fX & 0x7FFu), float(fY & 0x7FFu)) / 256.0, true,
                  extended && (dispCnt & 0x40000000u) != 0u, n);
}

Px hdBG(int n, uint mode, int line, int x, float u, float v, uint dispCnt, uint bgcnt)
{
    Px p = Px(vec3(0.0), 0.0, 1u << n, 0.0);
    if (uHasBehind && uEngine == 0 && uPieceLayers == 0u && (n == 1 || n == 3))
        return n == 3 ? p : Px(texelFetch(uBehind, ivec2(gl_FragCoord.xy), 0).rgb, 1.0, 1u << n, 0.0);
    if (n == 0 && uEngine == 0 && (dispCnt & 0x8u) != 0u)
    {
        if (uHi3D)
        {
            uint xs = L(line, 21) >> 16;
            int xoff = (xs & 0x100u) != 0u ? int(xs) - 512 : int(xs);
            float sx = (gl_FragCoord.x / uScale.x - u3DShift) * (256.0 / u3DWide) + float(xoff);
            if (sx < 0.0 || sx >= 256.0) return p;
            float sy = 192.0 - gl_FragCoord.y / uScale.y;
            vec4 c = texelFetch(u3DHi, ivec2(int(floor(sx * u3DScale.x)), int(floor(sy * u3DScale.y))), 0);
            if (c.a < 0.5 / 31.0) return p;
            return Px(c.bgr, 1.0, 0x40u, c.a);
        }
        uint c = drawBG(n, mode, line, x, u, v, dispCnt, bgcnt);
        if (c == 0u) return p;
        return Px(vec3(float(c & 63u), float((c >> 8) & 63u), float((c >> 16) & 63u)) / 63.0, 1.0, 0x40u, float((c >> 24) & 31u) / 31.0);
    }
    if (mode == 6u) return p;
    vec4 c;
    if (n == 3 && mode >= 1u)
    {
        if (mode == 7u) return p;
        if (mode >= 3u && (bgcnt & 0x80u) != 0u)
        {
            uint b = bgExtended(3, line, u, v, dispCnt, bgcnt);
            if (b == 0u) return p;
            c = vec4(float(b & 63u) / 62.0, float((b >> 8) & 63u) / 62.0, float((b >> 16) & 63u) / 62.0, 1.0);
        }
        else c = hdAffine(3, line, u, v, dispCnt, bgcnt, mode >= 3u);
    }
    else if (n == 2 && (mode == 7u || mode == 5u || mode == 4u || mode == 2u))
    {
        if (mode == 7u) return p;
        if (mode == 5u && (bgcnt & 0x80u) != 0u)
        {
            uint b = bgExtended(2, line, u, v, dispCnt, bgcnt);
            if (b == 0u) return p;
            c = vec4(float(b & 63u) / 62.0, float((b >> 8) & 63u) / 62.0, float((b >> 16) & 63u) / 62.0, 1.0);
        }
        else c = hdAffine(2, line, u, v, dispCnt, bgcnt, mode == 5u);
    }
    else c = hdText(n, line, u, v, dispCnt, bgcnt);
    p.c = c.rgb;
    p.a = c.a;
    return p;
}

// The sprites here, by priority: colors times how much they cover.
void hdSprites(int line, float u, float v, uint dispCnt, out vec4 sum[4], out uint flag[4])
{
    for (int i = 0; i < 4; i++) { sum[i] = vec4(0.0); flag[i] = 0x10u; }
    int base = line * 129;
    int count = int(texelFetch(uList, base).r);
    float left = 1.0;
    for (int j = 0; j < count && left > 0.004; j++)
    {
        uint entry = texelFetch(uList, base + 1 + j).r;
        if (uPieceLayers != 0u && entry >> 8 != uPiece) continue;
        int num = int(entry & 0xFFu);
        uint a0 = texelFetch(uOAM, num * 4).r, a1 = texelFetch(uOAM, num * 4 + 1).r, a2 = texelFetch(uOAM, num * 4 + 2).r;
        int size = int((a0 >> 14) | ((a1 & 0xC000u) >> 12));
        int w = kSpriteW[size], h = kSpriteH[size];
        bool affine = (a0 & 0x100u) != 0u;
        int bw = affine && (a0 & 0x200u) != 0u ? w * 2 : w, bh = affine && (a0 & 0x200u) != 0u ? h * 2 : h;
        vec2 p = vec2(u - texelFetch(uSprPos, num * 2).r, mod(v - texelFetch(uSprPos, num * 2 + 1).r, 256.0));
        if (p.x < 0.0 || p.x >= float(bw) || p.y >= float(bh)) continue;
        if (affine)
        {
            int grp = int((a1 >> 9) & 0x1Fu) * 16;
            float pa = float(int(texelFetch(uOAM, grp + 3).r << 16) >> 16), pb = float(int(texelFetch(uOAM, grp + 7).r << 16) >> 16);
            float pc = float(int(texelFetch(uOAM, grp + 11).r << 16) >> 16), pd = float(int(texelFetch(uOAM, grp + 15).r << 16) >> 16);
            vec2 c = p - vec2(float(bw >> 1), float(bh >> 1));
            p = vec2(c.x * pa + c.y * pb, c.x * pc + c.y * pd) / 256.0 + vec2(float(w), float(h)) / 2.0;
            if (p.x < 0.0 || p.y < 0.0 || p.x >= float(w) || p.y >= float(h)) continue;
        }
        else
        {
            if ((a1 & 0x1000u) != 0u) p.x = max(float(w) - p.x, 0.0);
            if ((a1 & 0x2000u) != 0u) p.y = max(float(h) - p.y, 0.0);
        }
        p = min(p, vec2(float(w), float(h)) - 0.001);
        ivec2 cell = ivec2(p) >> 3, at = ivec2(p) & 7;
        uint e = texelFetch(uHdSpr, num * 64 + cell.y * (w >> 3) + cell.x).r;
        vec4 c;
        if ((e & 0xFFFFu) != 0u) c = hdTile(e, p - vec2(cell * 8));
        else
        {
            bool c256 = (a0 & 0x2000u) != 0u;
            uint tile = a2 & 0x3FFu, k;
            if ((dispCnt & 0x10u) != 0u) tile = (tile << ((dispCnt >> 20) & 3u)) + ((uint(cell.y) * uint(w >> 3)) << (c256 ? 1u : 0u));
            else tile += uint(cell.y) * 0x20u;
            if (c256) k = obj8((tile << 5) + (uint(at.y) << 3) + (uint(cell.x) << 6) + uint(at.x));
            else
            {
                uint b = obj8((tile << 5) + (uint(at.y) << 2) + (uint(cell.x) << 5) + uint(at.x >> 1));
                k = (at.x & 1) != 0 ? (b >> 4) : (b & 0xFu);
            }
            if (k == 0u) continue;
            c = vec4(color5(c256 ? (dispCnt & 0x80000000u) != 0u ? pal(16896 + int((a2 >> 12) * 256u + k)) : pal(256 + int(k))
                                 : pal(256 + int(((a2 >> 12) << 4) + k))), 1.0);
        }
        if (c.a <= 0.0) continue;
        uint prio = (a2 >> 10) & 3u;
        if (sum[prio].a <= 0.0) flag[prio] = ((a0 >> 10) & 3u) == 1u ? 0x80u : 0x10u;
        sum[prio] += vec4(c.rgb * c.a, c.a) * left;
        left *= 1.0 - c.a;
    }
}

// composite() with colors of 0 to 1.
vec3 hdComposite(vec3 c1, uint flag1, float ev, vec3 c2, uint flag2, uint wm, uint blendCnt, float eva, float evb, float evy)
{
    uint target2 = (flag2 & 0x80u) != 0u ? 0x1000u : (flag2 & 0x40u) != 0u ? 0x0100u : (flag2 << 8);
    if ((flag1 & 0x80u) != 0u && (blendCnt & target2) != 0u) return min(c1 * eva + c2 * evb, 1.0);
    if ((flag1 & 0x40u) != 0u && (blendCnt & target2) != 0u) return mix(c2, c1, min((ev * 31.0 + 1.0) / 32.0, 1.0));
    if ((flag1 & 0x80u) != 0u) flag1 = 0x10u;
    else if ((flag1 & 0x40u) != 0u) flag1 = 0x01u;
    if ((blendCnt & flag1) == 0u || (wm & 0x20u) == 0u) return c1;
    uint effect = (blendCnt >> 6) & 3u;
    if (effect == 1u) return (blendCnt & target2) != 0u ? min(c1 * eva + c2 * evb, 1.0) : c1;
    if (effect == 2u) return c1 + (1.0 - c1) * evy;
    if (effect == 3u) return c1 * (1.0 - evy);
    return c1;
}

vec4 hdPiece()
{
    vec2 at = vec2(gl_FragCoord.x, 192.0 * uTopScale.y - gl_FragCoord.y);
    int tline = clamp(int(at.y / uTopScale.y), 0, 191), tx = clamp(int(at.x / uTopScale.x), 0, uTopWide > 256.0 ? 254 : 255);
    #define T(i) texelFetch(uTopLines, tline * 32 + (i)).r
    uint topCnt = T(0);
    if ((topCnt & 0xE000u) != 0u && (windowMask(topCnt, T(17), T(18), T(15), T(16), tx) & 0x10u) == 0u) return vec4(0.0);
    vec2 p = uPieceFrom.xy + (at - uPieceTo.xy) / uPieceTo.zw * uPieceFrom.zw;
    if (p.x < 0.0 || p.y < 0.0 || p.y >= 192.0) return vec4(0.0);
    int line = int(floor(p.y));
    uint dispCnt = L(line, 0), mode = dispCnt & 7u;
    if ((L(line, 21) & 0xFFFFu) > 192u || (uEngine == 1 && L(line, 22) == 0u) || ((dispCnt >> 16) & 3u) != 1u ||
        (dispCnt & 0x80u) != 0u) return vec4(0.0);
    uint cnt01 = L(line, 1), cnt23 = L(line, 2);
    uint bgcnt[4] = uint[4](cnt01 & 0xFFFFu, cnt01 >> 16, cnt23 & 0xFFFFu, cnt23 >> 16);
    vec4 spr[4];
    uint flag[4];
    bool hasObj = (uPieceLayers & 16u) != 0u && (dispCnt & 0x1000u) != 0u;
    if (hasObj) hdSprites(line, p.x, p.y, dispCnt, spr, flag);
    vec4 sum = vec4(0.0);
    float left = 1.0;
    for (int k = 0; k < 4; k++)
    {
        if (hasObj)
        {
            sum += spr[k] * left * uOpacity.x;
            left *= 1.0 - spr[k].a;
        }
        for (int n = 0; n < 4; n++)
        {
            if ((uPieceLayers & dispCnt >> 8 & (1u << n)) == 0u || (bgcnt[n] & 3u) != uint(k)) continue;
            Px q = hdBG(n, mode, line, int(p.x), p.x, p.y, dispCnt, bgcnt[n]);
            sum += vec4(q.c * q.a, q.a) * left * uOpacity.y;
            left *= 1.0 - q.a;
        }
    }
    uint mb = T(20) >> 16;
    float f = float(min(mb & 0x1Fu, 16u)) / 16.0;
    if ((mb >> 14) == 1u) sum.rgb = mix(sum.rgb, vec3(sum.a), f);
    else if ((mb >> 14) == 2u) sum.rgb *= 1.0 - f;
    return sum;
}

void main()
{
    if (uPieceLayers != 0u) { oColor = hdPiece(); return; }
    float dsx = gl_FragCoord.x / uScale.x, dsy = 192.0 - gl_FragCoord.y / uScale.y;
    float u = dsx - uShift, v = dsy;
    int line = clamp(int(floor(dsy)), 0, 191);
    int x = clamp(int(floor(dsx)), 0, int(uWide) - 1);
    int wx = int(floor(dsx - uShift));
    wx = wx < 0 ? 0 : wx > (uWide > 256.0 ? 254 : 255) ? 254 : wx;
    uint dispCnt = L(line, 0);
    uint dispmode = (dispCnt >> 16) & (uEngine == 1 ? 1u : 3u);
    if ((L(line, 21) & 0xFFFFu) > 192u || (uEngine == 1 && L(line, 22) == 0u)) { oColor = vec4(1.0); return; }
    vec3 c = vec3(1.0);
    if (dispmode != 0u && (dispCnt & 0x80u) == 0u)
    {
        uint wm = (dispCnt & 0xE000u) != 0u ? windowMask(dispCnt, L(line, 17), L(line, 18), L(line, 15), L(line, 16), wx) : 0xFFu;
        bool beside = u < 0.0 || u >= 256.0;
        if (beside) wm &= ~uNarrow;
        wm &= ~(uNarrow >> 16);
        uint mode = dispCnt & 7u, bl = L(line, 19), blendCnt = bl & 0xFFFFu;
        float eva = float((bl >> 16) & 0xFFu) / 16.0, evb = float(bl >> 24) / 16.0, evy = float(L(line, 20) & 0xFFu) / 16.0;
        uint cnt01 = L(line, 1), cnt23 = L(line, 2);
        uint bgcnt[4] = uint[4](cnt01 & 0xFFFFu, cnt01 >> 16, cnt23 & 0xFFFFu, cnt23 >> 16);
        // What is under the next layer: its color and flag; c: what the screen shows with the layers so far.
        vec3 under = color5(pal(0));
        uint underFlag = 0x20u;
        c = hdComposite(under, underFlag, 0.0, under, underFlag, wm, blendCnt, eva, evb, evy);
        vec4 spr[4];
        uint flag[4];
        bool hasObj = (dispCnt & 0x1000u) != 0u && (wm & 0x10u) != 0u;
        if (hasObj) hdSprites(line, u, v, dispCnt, spr, flag);
        for (int p = 3; p >= 0; p--)
        {
            for (int n = 3; n >= 0; n--)
            {
                if ((bgcnt[n] & 3u) != uint(p) || (dispCnt & (0x100u << n)) == 0u || (wm & (1u << n)) == 0u) continue;
                Px q = hdBG(n, mode, line, x, beside && (uNarrow & (0x100u << n)) != 0u ? ((uNarrow >> 24) != 0u ? float(uNarrow >> 24) + 0.5 : u < 0.0 ? 0.5 : 255.5) : u, v, dispCnt, bgcnt[n]);
                if (q.a <= 0.0) continue;
                c = mix(c, hdComposite(q.c, q.f, q.ev, under, underFlag, wm, blendCnt, eva, evb, evy), q.a);
                under = mix(under, q.c, q.a);
                if (q.a >= 0.5) underFlag = q.f;
            }
            if (hasObj && spr[p].a > 0.0)
            {
                vec3 s = spr[p].rgb / spr[p].a;
                c = mix(c, hdComposite(s, flag[p], 0.0, under, underFlag, wm, blendCnt, eva, evb, evy), spr[p].a);
                under = mix(under, s, spr[p].a);
                if (spr[p].a >= 0.5) underFlag = flag[p];
            }
        }
    }
    if (dispmode != 0u)
    {
        uint mb = L(line, 20) >> 16;
        float f = float(min(mb & 0x1Fu, 16u)) / 16.0;
        if ((mb >> 14) == 1u) c += (1.0 - c) * f;
        else if ((mb >> 14) == 2u) c *= 1.0 - f;
    }
    oColor = vec4(c, 1.0);
}
)";

// Draws melonDS's own picture (a screen that falls back) scaled up, pixel for pixel (from uLeft
// on: a picture moved to the middle of a wide screen, black beside it).
const char* kBlitFragment = R"(#version 330 core
uniform sampler2D uSoft;
uniform vec2 uScale;
uniform float uLeft;
out vec4 oColor;
void main()
{
    ivec2 p = ivec2(floor((gl_FragCoord.xy - vec2(uLeft, 0.0)) / uScale));
    if (p.x < 0 || p.x > 255) { oColor = vec4(0.0, 0.0, 0.0, 1.0); return; }
    oColor = vec4(texelFetch(uSoft, ivec2(p.x, 191 - p.y), 0).rgb, 1.0);
}
)";

// The HUD's pieces that aren't of a screen (HudPiece), two triangles each. They come after kFragment's functions, whose windowMask
// they need.
const char* kHudVertex = R"(#version 330 core
uniform samplerBuffer uItems;
uniform vec2 uTopScale, uTarget;
uniform int uFirst;
flat out int vItem;
out vec2 vAt;                   // in it, in the target's pixels
void main()
{
    vItem = (uFirst + gl_VertexID / 6) * 5;
    int k = gl_VertexID % 6;
    vec2 corner = vec2(k == 1 || k == 2 || k == 4 ? 1.0 : 0.0, k == 2 || k == 4 || k == 5 ? 1.0 : 0.0);
    vec4 to = texelFetch(uItems, vItem) * uTopScale.xyxy;
    vAt = corner * to.zw + (corner * 2.0 - 1.0);        // (a pixel more, for smooth edges)
    vec2 at = (to.xy + vAt) / uTarget;
    gl_Position = vec4(at.x * 2.0 - 1.0, 1.0 - at.y * 2.0, 0.0, 1.0);
}
)";
const char* kHudFragment = R"(
uniform samplerBuffer uItems;
uniform sampler2D uSheet;
flat in int vItem;
in vec2 vAt;
void main()
{
    int line = clamp(int(192.0 - gl_FragCoord.y / uTopScale.y), 0, 191), x = clamp(int(gl_FragCoord.x / uTopScale.x), 0, uTopWide > 256.0 ? 254 : 255);
    #define T(i) texelFetch(uTopLines, line * 32 + (i)).r
    uint dispCnt = T(0);
    if ((dispCnt & 0xE000u) != 0u && (windowMask(dispCnt, T(17), T(18), T(15), T(16), x) & 0x10u) == 0u) discard;
    vec2 size = texelFetch(uItems, vItem).zw * uTopScale;
    vec4 color = texelFetch(uItems, vItem + 2), edge = texelFetch(uItems, vItem + 3), how = texelFetch(uItems, vItem + 4);
    float opacity = color.a, border = how.z * uTopScale.y;
    vec4 c;
    if (how.x < 1.5)
    {
        vec4 from = texelFetch(uItems, vItem + 1);
        c = texture(uSheet, (from.xy + vAt / size * from.zw) / vec2(textureSize(uSheet, 0)));
        if (any(lessThan(vAt, vec2(0.0))) || any(greaterThan(vAt, size))) c = vec4(0.0);
        c.rgb = mix(c.rgb, vec3(c.a), edge.a);
    }
    else
    {
        // How far outside this is.
        float d;
        if (how.x < 2.5)
        {
            float r = min(how.y * uTopScale.y, min(size.x, size.y) / 2.0);
            vec2 q = abs(vAt - size / 2.0) - size / 2.0 + r;
            d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
        }
        else
        {
            vec2 side = normalize(vec2(size.y, size.x / 2.0));
            float y = edge.a > 0.5 ? size.y - vAt.y : vAt.y;
            d = max(-y, dot(vec2(abs(vAt.x - size.x / 2.0) - size.x / 2.0, y), side));
        }
        c = vec4(mix(edge.rgb, color.rgb, border > 0.0 ? clamp(0.5 - d - border, 0.0, 1.0) : 1.0), 1.0);
        float rim = how.w * uTopScale.y;
        if (rim > 0.0) c.rgb = mix(texelFetch(uItems, vItem + 1).rgb, c.rgb, clamp(0.5 - d - rim, 0.0, 1.0));
        c *= clamp(0.5 - d, 0.0, 1.0);
    }
    c *= opacity;
    uint bl = T(19) & 0xFFFFu, how2 = (bl >> 6) & 3u;
    if ((bl & 0x10u) != 0u && how2 >= 2u)       // (the sprites are made lighter or darker)
    {
        float ev = float(min(T(20) & 0xFFu, 16u)) / 16.0;
        c.rgb = how2 == 2u ? mix(c.rgb, vec3(c.a), ev) : c.rgb * (1.0 - ev);
    }
    uint mb = T(20) >> 16;
    float f = float(min(mb & 0x1Fu, 16u)) / 16.0;
    if ((mb >> 14) == 1u) c.rgb = mix(c.rgb, vec3(c.a), f);
    else if ((mb >> 14) == 2u) c.rgb *= 1.0 - f;
    oColor = c;
}
)";

unsigned Compile(const char* vs, const char* fs, std::string& why, const char* fs2 = "")
{
    auto stage = [&](GLenum type, const char* src, const char* src2 = "") -> GLuint {
        GLuint s = glCreateShader(type);
        const char* both[2] = {src, src2};
        glShaderSource(s, 2, both, nullptr);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char log[4096];
            glGetShaderInfoLog(s, sizeof log, nullptr, log);
            why += std::string("shader: ") + log;
            glDeleteShader(s);
            return 0;
        }
        return s;
    };
    GLuint v = stage(GL_VERTEX_SHADER, vs), f = stage(GL_FRAGMENT_SHADER, fs, fs2);
    if (!v || !f) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[4096];
        glGetProgramInfoLog(p, sizeof log, nullptr, log);
        why += std::string("link: ") + log;
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

void MakeTBO(unsigned& buf, unsigned& tex, GLenum format, size_t bytes)
{
    glGenBuffers(1, &buf);
    glBindBuffer(GL_TEXTURE_BUFFER, buf);
    glBufferData(GL_TEXTURE_BUFFER, (GLsizeiptr)bytes, nullptr, GL_STREAM_DRAW);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_BUFFER, tex);
    glTexBuffer(GL_TEXTURE_BUFFER, format, buf);
}

void Fill(unsigned buf, const void* data, size_t bytes)
{
    glBindBuffer(GL_TEXTURE_BUFFER, buf);
    glBufferData(GL_TEXTURE_BUFFER, (GLsizeiptr)bytes, nullptr, GL_STREAM_DRAW);   // (a fresh store: no wait for the last draw)
    glBufferSubData(GL_TEXTURE_BUFFER, 0, (GLsizeiptr)bytes, data);
}

unsigned BlitProgram = 0;
}

uint64_t SupportedFeatures()
{
    uint64_t f = F_DispOff | F_DispNormal | F_BGText | F_BGAffine | F_BGExtTile | F_BGExtBmp256 | F_BGExtBmpDirect | F_3D |
                 F_Win0 | F_Win1 | F_BlendAlpha | F_BlendUp | F_BlendDown | F_MasterUp | F_MasterDown | F_Capture |
                 F_ForcedBlank | F_BGExtPal | F_OBJExtPal | F_OBJNormal | F_OBJSemi | F_OBJ8bpp | F_OBJ1D | F_OBJ2D |
                 F_OBJAffine | F_OBJDouble |
                 F_BGLineChange | F_EngineOff;
    for (int m = 0; m <= 7; m++)
        if (m != 6) f |= F_Mode0 << m;
    return f;
}

GLRenderer::GLRenderer() { Enemies.SetBelow(&Player); }

GLRenderer::~GLRenderer()
{
    if (!Program) return;
    glDeleteProgram(Program);
    if (HdProgram) glDeleteProgram(HdProgram);
    glDeleteProgram(HudProgram);
    glDeleteBuffers(1, &HudItems);
    glDeleteTextures(1, &HudItemsTex);
    for (Engine& e : E)
    {
        unsigned bufs[] = {e.bgVram, e.objVram, e.pal, e.oam, e.lines, e.scroll, e.sprList, e.sprPos, e.hudList};
        unsigned texs[] = {e.bgVramTex, e.objVramTex, e.palTex, e.oamTex, e.linesTex, e.scrollTex, e.sprListTex, e.sprPosTex, e.hudListTex};
        glDeleteBuffers(9, bufs);
        glDeleteTextures(9, texs);
        glDeleteFramebuffers(1, &e.fbo);
    }
    glDeleteBuffers(1, &LevelBuf);
    glDeleteTextures(1, &LevelTex);
    glDeleteTextures(2, ScreenTex);
    glDeleteTextures(2, SoftTex);
    glDeleteTextures(1, &Tex3D);
    glDeleteVertexArrays(1, &Vao);
}

bool GLRenderer::Init(std::string& why)
{
    Program = Compile(kVertex, kFragment, why, kFragmentPlain);
    if (!Program) return false;
    BlitProgram = Compile(kVertex, kBlitFragment, why);
    if (!BlitProgram) return false;
    HudProgram = Compile(kHudVertex, kFragment, why, kHudFragment);
    if (!HudProgram) return false;
    MakeTBO(HudItems, HudItemsTex, GL_RGBA32F, 1024);
    glGenVertexArrays(1, &Vao);
    for (int n = 0; n < 2; n++)
    {
        Engine& e = E[n];
        e.bgVramMask = n ? 0x1FFFF : 0x7FFFF;
        e.objVramMask = n ? 0x1FFFF : 0x3FFFF;
        MakeTBO(e.bgVram, e.bgVramTex, GL_R8UI, e.bgVramMask + 1);
        MakeTBO(e.objVram, e.objVramTex, GL_R8UI, e.objVramMask + 1);
        MakeTBO(e.pal, e.palTex, GL_R16UI, kPalSize * 2);
        MakeTBO(e.oam, e.oamTex, GL_R16UI, 1024);
        MakeTBO(e.lines, e.linesTex, GL_R32UI, 192 * L_Words * 4);
        MakeTBO(e.scroll, e.scrollTex, GL_R32F, 192 * 12 * 4);
        MakeTBO(e.sprList, e.sprListTex, GL_R16UI, 192 * kListStride * 2);
        MakeTBO(e.sprPos, e.sprPosTex, GL_R32F, 128 * 2 * 4);
        MakeTBO(e.hudList, e.hudListTex, GL_R16UI, 192 * kListStride * 2);
        glGenFramebuffers(1, &e.fbo);
    }
    MakeTBO(LevelBuf, LevelTex, GL_R16UI, 1024);
    glGenTextures(2, ScreenTex);
    glGenTextures(2, SoftTex);
    for (int s = 0; s < 2; s++)
    {
        glBindTexture(GL_TEXTURE_2D, SoftTex[s]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 192, 0, GL_BGRA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    glGenTextures(1, &Tex3D);
    glBindTexture(GL_TEXTURE_2D, Tex3D);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32UI, 256, 192, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // The 3D layer at the screens' size (melonDS's GL 3D renderer, adapted: gl3d.cpp). Without it the
    // 3D layer is melonDS's software picture.
    Hi3D = GL3D::New();
    if (!Hi3D) fprintf(stderr, "gpu: error: the 3D renderer did not start: the 3D layer stays 256x192\n");
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &MaxUnits);
    GLint maxTbo = 0;
    glGetIntegerv(GL_MAX_TEXTURE_BUFFER_SIZE, &maxTbo);
    if (maxTbo < 512 * 1024)
    {
        why = "the graphics driver's texture buffers are too small (" + std::to_string(maxTbo) + " texels)";
        return false;
    }
    return true;
}

bool GLRenderer::SetHd(bool on, std::string& why)
{
    if (on && !HdProgram)
    {
        HdProgram = Compile(kVertex, kFragment, why, kFragmentHd);
        if (!HdProgram) return false;
    }
    HdOn = on;
    return true;
}

void GLRenderer::UploadEngine(int n, const Frame& f)
{
    Engine& e = E[n];
    const EngineState& s = f.engine[n];
    e.screen = (n == 0) == f.engineAOnTop ? 0 : 1;
    e.fallback = (f.features[n] & ~SupportedFeatures()) != 0;
    if (e.fallback) return;

    Fill(e.bgVram, s.bgVram.data(), e.bgVramMask + 1);
    Fill(e.objVram, s.objVram.data(), e.objVramMask + 1);

    std::vector<uint16_t> pal(kPalSize);
    memcpy(pal.data(), s.palette, 1024);
    memcpy(pal.data() + kPalExtBG, s.bgExtPal.data(), 32 * 1024);
    memcpy(pal.data() + kPalExtObj, s.objExtPal.data(), 8 * 1024);
    Fill(e.pal, pal.data(), pal.size() * 2);
    Fill(e.oam, s.oam, 1024);

    std::vector<uint32_t> lines(192 * L_Words, 0);
    for (int y = 0; y < 192; y++)
    {
        const LineState& l = s.lines[y];
        uint32_t* w = &lines[y * L_Words];
        w[L_DispCnt] = l.dispCnt;
        w[L_BGCnt01] = l.bgCnt[0] | ((uint32_t)l.bgCnt[1] << 16);
        w[L_BGCnt23] = l.bgCnt[2] | ((uint32_t)l.bgCnt[3] << 16);
        for (int b = 0; b < 4; b++)
        {
            w[L_BGPos0 + b] = l.bgXPos[b] | ((uint32_t)l.bgYPos[b] << 16);
        }
        w[L_XRef0] = (uint32_t)l.bgXRef[0];
        w[L_YRef0] = (uint32_t)l.bgYRef[0];
        w[L_XRef1] = (uint32_t)l.bgXRef[1];
        w[L_YRef1] = (uint32_t)l.bgYRef[1];
        w[L_AB0] = (uint16_t)l.rotA[0] | ((uint32_t)(uint16_t)l.rotB[0] << 16);
        w[L_CD0] = (uint16_t)l.rotC[0] | ((uint32_t)(uint16_t)l.rotD[0] << 16);
        w[L_AB1] = (uint16_t)l.rotA[1] | ((uint32_t)(uint16_t)l.rotB[1] << 16);
        w[L_CD1] = (uint16_t)l.rotC[1] | ((uint32_t)(uint16_t)l.rotD[1] << 16);
        w[L_Win0] = l.win0[0] | (l.win0[1] << 8) | (l.win0[2] << 16) | ((uint32_t)l.win0[3] << 24);
        w[L_Win1] = l.win1[0] | (l.win1[1] << 8) | (l.win1[2] << 16) | ((uint32_t)l.win1[3] << 24);
        w[L_WinCnt] = l.winCnt[0] | (l.winCnt[1] << 8) | (l.winCnt[2] << 16) | ((uint32_t)l.winCnt[3] << 24);
        w[L_WinAct] = l.win0Active | (l.win1Active << 8);
        w[L_Blend] = l.blendCnt | ((uint32_t)l.eva << 16) | ((uint32_t)l.evb << 24);
        w[L_EVY] = l.evy | ((uint32_t)l.masterBright << 16);
        w[L_VCount] = l.vcount | ((uint32_t)l.x3d << 16);
        w[L_Enabled] = l.enabled;
    }
    Fill(e.lines, lines.data(), lines.size() * 4);
}

namespace
{
// The difference of two 9-bit (BG scroll, sprite X) or 8-bit (sprite Y) positions, the short way.
int Wrap9(int d) { return ((d + 256) & 511) - 256; }
int Wrap8(int d) { return ((d + 128) & 255) - 128; }
const int kSpriteW[16] = {8, 16, 8, 8, 16, 32, 8, 8, 32, 32, 16, 8, 64, 64, 32, 8};
const int kSpriteH[16] = {8, 8, 16, 8, 16, 8, 32, 8, 32, 16, 32, 8, 64, 32, 64, 8};
// How far something may move in one frame and still be drawn between its two positions; anything
// further jumped (a new screen, a teleport).
const int kMaxStep = 64, kMaxSpriteStep = 32;
}

namespace
{
// How well two pictures of the same kind go together that are so far apart. A list whose first one goes (scores, a trail, debris)
// moves up: the others are then where they were, one place further on in it, and not where the one before them was.
float PairScore(float distance, bool same) { return std::max(0.05f, 1.0f - distance / 24.0f) + (same ? 0.5f : 0.0f); }

// Which picture of the frame before each one is, by its owner and number: the owner's pictures in the order it draws them.
using PictureMap = std::unordered_map<uint64_t, const game::SpriteOwner*>;
uint64_t PictureKey(const game::SpriteOwner& o) { return (uint64_t)o.owner << 32 | o.picture; }

void PairPictures(const EngineState& nowState, const EngineState& beforeState, PictureMap& out)
{
    struct Picture { const game::SpriteOwner* o; uint32_t look; };
    using Lists = std::unordered_map<uint32_t, std::vector<Picture>>;
    auto list = [](const EngineState& s, Lists& lists) {
        const uint16_t* oam = (const uint16_t*)s.oam;
        std::unordered_map<uint64_t, bool> seen;
        for (int i = 0; i < 128; i++)
        {
            const game::SpriteOwner& o = s.owners[i];
            if (!o.owner || !seen.emplace(PictureKey(o), true).second) continue;
            lists[o.owner].push_back({&o, (uint32_t)(oam[i * 4 + 2] & 0xF3FF) | (uint32_t)(oam[i * 4] >> 14) << 16 | (uint32_t)(oam[i * 4 + 1] >> 14) << 18});
        }
        for (auto& [owner, l] : lists)
            std::sort(l.begin(), l.end(), [](const Picture& a, const Picture& b) { return a.o->picture < b.o->picture; });
    };
    Lists now, before;
    list(nowState, now);
    list(beforeState, before);
    std::vector<float> best;
    std::vector<uint8_t> step;                                      // 1: a pair, 2: a new picture, 3: one that is gone
    for (const auto& [owner, a] : now)
    {
        const auto old = before.find(owner);
        if (old == before.end()) continue;
        const std::vector<Picture>& b = old->second;
        const size_t n = a.size(), m = b.size(), w = m + 1;
        best.assign((n + 1) * w, 0.0f);
        step.assign((n + 1) * w, 0);
        for (size_t i = n; i-- > 0;)
            for (size_t j = m; j-- > 0;)
            {
                float score = best[(i + 1) * w + j];
                uint8_t s = 2;
                if (best[i * w + j + 1] > score) score = best[i * w + j + 1], s = 3;
                const int dx = std::abs(a[i].o->x - b[j].o->x), dy = std::abs(a[i].o->y - b[j].o->y);
                if (dx <= kMaxSpriteStep && dy <= kMaxSpriteStep)
                {
                    const float pair = best[(i + 1) * w + j + 1] + PairScore((float)std::hypot(dx, dy), a[i].look == b[j].look);
                    if (pair >= score) score = pair, s = 1;
                }
                best[i * w + j] = score;
                step[i * w + j] = s;
            }
        for (size_t i = 0, j = 0; i < n && j < m;)
            if (step[i * w + j] == 1) out[PictureKey(*a[i++].o)] = b[j++].o;
            else if (step[i * w + j] == 2) i++;
            else j++;
    }
}

// For the few sprites that nobody told their owner of (EngineState::owners).
// Which sprite of the previous frame each of this one's is (-1: none). The game lists its sprites in the same order every
// frame, but for those that come and go: the two lists are laid side by side so that the most sprites meet their like, the
// same picture before another of the same size and kind (an animation), and nearer ones before those further away.
void PairSprites(const EngineState& nowState, const EngineState& beforeState, int negX, int pairs[128])
{
    const uint16_t *now = (const uint16_t*)nowState.oam, *before = (const uint16_t*)beforeState.oam;
    struct Seen { int slot, x, y; uint16_t a0, a1, a2; };
    auto visible = [&](const uint16_t* oam, const game::SpriteOwner* owners, Seen* out) {
        int n = 0;
        for (int i = 0; i < 128; i++)
        {
            const uint16_t a0 = oam[i * 4], a1 = oam[i * 4 + 1];
            if (owners[i].owner || (!(a0 & 0x100) && (a0 & 0x200))) continue;       // (its owner knows, or hidden)
            const int x = a1 & 0x1FF;
            out[n++] = {i, x >= negX ? x - 512 : x, a0 & 0xFF, a0, a1, oam[i * 4 + 2]};
        }
        return n;
    };
    static thread_local Seen a[128], b[128];
    static thread_local float best[129][129];
    static thread_local uint8_t step[129][129];                     // 1: a pair, 2: a new sprite, 3: one that is gone
    const int na = visible(now, nowState.owners, a), nb = visible(before, beforeState.owners, b);
    std::fill(pairs, pairs + 128, -1);
    if (!na || !nb) return;
    for (int i = 0; i <= na; i++) best[i][0] = 0, step[i][0] = 2;
    for (int j = 0; j <= nb; j++) best[0][j] = 0, step[0][j] = 3;
    for (int i = 1; i <= na; i++)
        for (int j = 1; j <= nb; j++)
        {
            const Seen &p = a[i - 1], &q = b[j - 1];
            best[i][j] = best[i - 1][j];
            step[i][j] = 2;
            if (best[i][j - 1] > best[i][j]) best[i][j] = best[i][j - 1], step[i][j] = 3;
            if (((p.a0 ^ q.a0) & 0xC300) || ((p.a1 ^ q.a1) & 0xC000)) continue;
            const int dx = std::abs(Wrap9(p.x - q.x)), dy = std::abs(Wrap8(p.y - q.y));
            if (dx > kMaxSpriteStep || dy > kMaxSpriteStep) continue;
            const float score = best[i - 1][j - 1] + PairScore((float)std::hypot(dx, dy), ((p.a2 ^ q.a2) & 0xF3FF) == 0);
            if (score >= best[i][j]) best[i][j] = score, step[i][j] = 1;
        }
    for (int i = na, j = nb; i > 0 && j > 0;)
        if (step[i][j] == 1) pairs[a[--i].slot] = b[--j].slot;
        else if (step[i][j] == 2) i--;
        else j--;
}
}

// What moves between two frames, at alpha (0: the previous frame, 1: this one): the BGs' scroll
// (each line, each BG: text BGs' position; affine BGs' reference point as an offset) and the
// sprites' positions, with each line's list of the sprites on it in the order the DS lets them win.
void GLRenderer::FillMotion(int n, float alpha)
{
    Engine& e = E[n];
    const EngineState& c = Current->engine[n];
    const bool between = Previous && Previous != Current && alpha < 1.0f && Previous->number + 1 == Current->number;
    const EngineState* p = between ? &Previous->engine[n] : nullptr;
    const float back = 1.0f - alpha;

    std::vector<float> scroll(192 * 12, 0.0f);
    for (int y = 0; y < 192; y++)
    {
        const LineState& l = c.lines[y];
        const uint32_t mode = l.dispCnt & 7;
        for (int b = 0; b < 4; b++)
        {
            const bool affine = (b == 2 && (mode == 2 || mode == 4 || mode == 5)) || (b == 3 && mode >= 1 && mode <= 5);
            float x = affine ? 0.0f : (float)l.bgXPos[b], yy = affine ? 0.0f : (float)l.bgYPos[b];
            if (p)
            {
                const LineState& q = p->lines[y];
                // The same BG on this line in both frames: the mode, the BG's enable and BG0's 3D bit, its control.
                const bool same = ((q.dispCnt ^ l.dispCnt) & (0x7u | 0x8u | (0x100u << b))) == 0 && q.bgCnt[b] == l.bgCnt[b];
                if (same && affine)
                {
                    const int k = b - 2;
                    const long long dx = (long long)l.bgXRef[k] - q.bgXRef[k], dy = (long long)l.bgYRef[k] - q.bgYRef[k];
                    if (std::llabs(dx) <= kMaxStep * 256 && std::llabs(dy) <= kMaxStep * 256)
                    {
                        x = (float)(-dx * back);
                        yy = (float)(-dy * back);
                        scroll[y * 12 + 8 + k * 2] = (q.rotA[k] - l.rotA[k]) * back;
                        scroll[y * 12 + 9 + k * 2] = (q.rotC[k] - l.rotC[k]) * back;
                    }
                }
                else if (same)
                {
                    const int dx = Wrap9((l.bgXPos[b] & 0x1FF) - (q.bgXPos[b] & 0x1FF));
                    const int dy = Wrap9((l.bgYPos[b] & 0x1FF) - (q.bgYPos[b] & 0x1FF));
                    if (std::abs(dx) <= kMaxStep && std::abs(dy) <= kMaxStep)
                    {
                        x -= dx * back;
                        yy -= dy * back;
                    }
                }
            }
            scroll[y * 12 + b * 2] = x;
            scroll[y * 12 + b * 2 + 1] = yy;
        }
    }
    Fill(e.scroll, scroll.data(), scroll.size() * 4);

    const uint16_t* oam = (const uint16_t*)c.oam;
    const uint16_t* poam = p ? (const uint16_t*)p->oam : nullptr;
    std::vector<float> pos(256);
    std::vector<int> order;
    // OAM's 9-bit X: 448-511 is left of the screen (-64..-1), the rest positive, so that a wide
    // view shows sprites past 256 (on the DS's 256 pixels this is the same picture). A picture
    // moved to the middle shows from -shift to the screen's width - shift: what is past its
    // right end counts as left of it.
    const bool wideHere = e.screen == WideScreen();
    const float shift = wideHere ? TopShift : 0.0f;
    const int negX = shift > 0.0f ? (int)std::ceil(TopWide - shift) : 448;
    const float leftEnd = -shift, rightEnd = (wideHere ? TopWide : 256.0f) - shift;
    int pairs[128];
    if (poam) PairSprites(c, *p, negX, pairs);
    else std::fill(pairs, pairs + 128, -1);
    // The pictures the game drew in the frame before, by whose they are and which of theirs.
    PictureMap drawn;
    if (p) PairPictures(c, *p, drawn);
    const bool scrolls = p && n == 0 && Current->level.bg >= 0;
    for (int i = 0; i < 128; i++)
    {
        const uint16_t a0 = oam[i * 4], a1 = oam[i * 4 + 1];
        const int rawX = a1 & 0x1FF, cx = rawX >= negX ? rawX - 512 : rawX, cy = a0 & 0xFF;
        float x = (float)cx, y = (float)cy;
        const bool hidden = !(a0 & 0x100) && (a0 & 0x200);
        if (const int before = hidden ? -1 : pairs[i]; before >= 0)
        {
            const int bx = poam[before * 4 + 1] & 0x1FF;
            x -= Wrap9(cx - (bx >= negX ? bx - 512 : bx)) * back;
            y -= Wrap8(cy - (poam[before * 4] & 0xFF)) * back;
        }
        else if (const game::SpriteOwner& o = c.owners[i]; p && !hidden && o.owner)
        {
            // A sprite goes with its picture, whatever its picture looks like now. One that was not there goes with the level.
            const auto it = drawn.find(PictureKey(o));
            const bool still = !scrolls || (o.owner & PC_OWNER_HUD);
            const int dx = it != drawn.end() ? o.x - it->second->x : still ? 0 : (int)ScrollX;
            const int dy = it != drawn.end() ? o.y - it->second->y : still ? 0 : (int)ScrollY;
            if (std::abs(dx) <= kMaxSpriteStep && std::abs(dy) <= kMaxSpriteStep)
            {
                x -= dx * back;
                y -= dy * back;
            }
        }
        pos[i * 2] = x;
        pos[i * 2 + 1] = y;
        if (hidden) continue;
        const int mode = (a0 >> 10) & 3;
        if (mode == 2 || mode == 3) continue;           // window and bitmap sprites (the frame falls back)
        order.push_back(i);
    }
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return ((oam[a * 4 + 2] >> 10) & 3) < ((oam[b * 4 + 2] >> 10) & 3);
    });
    // (the HUD's sprites are in a list of their own, for its pieces)
    const bool apart = HudOn && HudFrame();
    std::vector<uint16_t> list(192 * kListStride, 0), hudList(apart ? list.size() : 0, 0);
    for (int i : order)
    {
        const uint16_t a0 = oam[i * 4], a1 = oam[i * 4 + 1];
        const int size = (a0 >> 14) | ((a1 & 0xC000) >> 12);
        const bool twice = (a0 & 0x100) && (a0 & 0x200);   // (an affine sprite's double-size box)
        const int w = kSpriteW[size] << (twice ? 1 : 0), h = kSpriteH[size] << (twice ? 1 : 0);
        const float x = pos[i * 2];
        if (x <= leftEnd - w || x >= rightEnd) continue;
        const bool inHud = apart && (c.owners[i].owner & 0xF0000000u) == PC_OWNER_HUD;
        const int y0 = (int)std::floor(pos[i * 2 + 1]);
        for (int y = 0; y < 192; y++)
        {
            if (((y - y0) & 0xFF) >= h + 1) continue;   // (one line more: a position between two lines)
            uint16_t* l = &(inHud ? hudList : list)[y * kListStride];
            l[1 + l[0]++] = (uint16_t)(inHud ? i | (c.owners[i].owner & 0xFF) << 8 : i);
        }
    }
    Fill(e.sprList, list.data(), list.size() * 2);
    if (apart) Fill(e.hudList, hudList.data(), hudList.size() * 2);
    Fill(e.sprPos, pos.data(), pos.size() * 4);
}

// A level's terrain (Frame::level) into LevelBuf, and where the BG's own coordinates are in the level:
// its reference point is the camera's place, or short of it by a multiple of 512 (the map's size).
void GLRenderer::UploadLevel(const Frame& f)
{
    const LevelLayer& l = f.level;
    LevelBG = -1;
    if (l.bg < 2 || l.bg > 3 || l.chunks.empty() || l.entries.empty()) return;
    const LineState& top = f.engine[0].lines[0];
    const int k = l.bg - 2;
    auto snap = [](int32_t d) { return (int32_t)std::lround(d / 512.0) * 512; };
    LevelOriginX = snap(l.cameraX - (top.bgXRef[k] >> 8));
    LevelOriginY = snap(l.cameraY - (top.bgYRef[k] >> 8));
    LevelLoop = l.loopMask;
    LevelChunkCount = (unsigned)(l.chunks.size() / 256);
    LevelTileCount = (unsigned)(l.entries.size() / 4);
    LevelEntries = 512 + (unsigned)l.chunks.size();
    LevelStaging.resize(LevelEntries + l.entries.size());
    for (int i = 0; i < 512; i++) LevelStaging[i] = l.chunkTable[i];
    std::copy(l.chunks.begin(), l.chunks.end(), LevelStaging.begin() + 512);
    std::copy(l.entries.begin(), l.entries.end(), LevelStaging.begin() + LevelEntries);
    Fill(LevelBuf, LevelStaging.data(), LevelStaging.size() * 2);
    LevelBG = l.bg;
}

void GLRenderer::Upload(const Frame& prev, const Frame& cur)
{
    Previous = &prev;
    Current = &cur;
    TopWide = std::max(256.0f, cur.topWidth);
    TopShift = std::clamp(cur.topShift, 0.0f, (TopWide - 256.0f) / 2.0f);
    // Each screen's edges in melonDS's picture (the same as this renderer's at 1x): 16 columns of one
    // color on every line (FillBar).
    for (int s = 0; s < 2; s++)
    {
        const std::vector<u32>& pic = cur.soft[s];
        bool left = pic.size() >= 256 * 192, right = left;
        for (int y = 0; y < 192 && (left || right); y++)
        {
            const u32* row = pic.data() + y * 256;
            for (int x = 1; x < 16; x++)
            {
                left = left && row[x] == row[0];
                right = right && row[255 - x] == row[255];
            }
        }
        EdgeUniform[s][0] = left;
        EdgeUniform[s][1] = right;
    }
    for (int n = 0; n < 2; n++) UploadEngine(n, cur);
    UploadLevel(cur);
    Pack.Prepare(cur);
    glBindTexture(GL_TEXTURE_2D, Tex3D);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 192, GL_RED_INTEGER, GL_UNSIGNED_INT, cur.layer3D.data());
    for (int s = 0; s < 2; s++)
    {
        glBindTexture(GL_TEXTURE_2D, SoftTex[s]);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, 192, GL_BGRA, GL_UNSIGNED_BYTE, cur.soft[s].data());
    }
    const bool follows = Previous != Current && Previous->number + 1 == Current->number;
    // How far a level's terrain moved: its BG's reference point, the game's camera.
    ScrollX = ScrollY = 0.0f;
    if (follows && Current->level.bg >= 0)
    {
        const LineState &p = Previous->engine[0].lines[0], &c = Current->engine[0].lines[0];
        ScrollX = (float)Wrap9((p.bgXRef[0] >> 8) - (c.bgXRef[0] >> 8));
        ScrollY = (float)Wrap9((p.bgYRef[0] >> 8) - (c.bgYRef[0] >> 8));
        if (std::fabs(ScrollX) > kMaxStep || std::fabs(ScrollY) > kMaxStep) ScrollX = ScrollY = 0.0f;
    }
    // (Fader's first member is its FadeMask: 4 bytes, then a Model of 0x90 for each shape, the last two of them the curtain)
    if (const uint32_t fader = game::Symbol("_ZN4Game5faderE")) Scene.SetCurtain(fader + 4 + 8 * 0x90, fader + 4 + 10 * 0x90);
    Behind.Prepare(cur, follows);
    Scene.Pair(follows ? &Previous->three : nullptr, Current->three, ScrollX * 256.0f / std::max(256.0f, Current->gameWidth), ScrollY,
               Hold3DOn && Current->level.bg >= 0);
    Enemies.Pair(follows ? &Previous->three : nullptr, Current->three, ScrollX * 256.0f / std::max(256.0f, Current->gameWidth), ScrollY);
    Player.Pair(follows ? &Previous->three : nullptr, Current->three, ScrollX * 256.0f / std::max(256.0f, Current->gameWidth), ScrollY);
    if (Scene.Held() && (++Held3DEvents <= 3 || Hold3DLogAll))
        fprintf(stderr, "render: %d 3D terrain tiles the game stopped drawing a frame before what replaces them drawn one frame "
                "longer, the game's frame %llu\n", Scene.Held(), (unsigned long long)Current->number);
}

void GLRenderer::Draw(float scale, float alpha)
{
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    for (int n = 0; n < 2; n++)
        if (Current && !E[n].fallback) FillMotion(n, alpha);
    const int h = std::max(1, (int)std::lround(192.0f * scale));
    float wide[2];   // each engine's width in DS pixels (the top screen's may be wide)
    int ew[2];
    for (int n = 0; n < 2; n++)
    {
        wide[n] = E[n].screen == WideScreen() ? TopWide : 256.0f;
        ew[n] = std::max(1, (int)std::lround(wide[n] * scale));
        if (ew[n] == CurW[n] && h == CurH) continue;
        glBindTexture(GL_TEXTURE_2D, ScreenTex[n]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, ew[n], h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, E[n].fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ScreenTex[n], 0);
        CurW[n] = ew[n];
    }
    CurH = h;
    // The 3D scene first, at the screens' size; it leaves its own GL state behind.
    const bool hi3d = High3D && Hi3D && Current && Current->three.valid && !E[0].fallback;
    if (hi3d)
    {
        // (engine A's 3D: the game squeezed its camera's width into 256 pixels; drawn at that width)
        Hi3D->SetScale(scale * std::max(256.0f, Current->gameWidth) / 256.0f, h / 192.0f);
        const Frame3D& now = Current->three;
        constexpr int kLiquidFrames = 1920;     // until their motion starts again
        Hi3D->SetTime(((float)(Current->number % kLiquidFrames) + alpha) / kLiquidFrames);
        if (Scene.Ready())
        {
            std::vector<Models*> others;
            HiddenByOthers.assign(now.Sent.size(), 0);
            for (Models* m : {&Enemies, &Player})
            {
                if (!m->IsOpen()) continue;
                others.push_back(m);
                m->At(alpha);
                for (size_t i = 0; i < std::min(HiddenByOthers.size(), m->Hidden().size()); i++) HiddenByOthers[i] |= m->Hidden()[i];
            }
            Scene.Hide(others.empty() ? nullptr : &HiddenByOthers);
            // (a picture for 256 pixels, seen wider: what goes across all of those, a fade, goes across the wide one)
            const float gw = Current->gameWidth, side = (gw - 256.0f) / 2.0f;
            const bool wider = TopShift > 0.0f && gw > 256.5f;
            Hi3D->Render(Scene.At(alpha, wider ? side * 256.0f / gw : 0.0f, wider ? (256.0f + side) * 256.0f / gw : 0.0f), now, HdActive() ? &Pack : nullptr, others);
        }
        else Hi3D->Render(now, now, HdActive() ? &Pack : nullptr);
    }
    BehindTex = HdActive() && Behind.Any() && !E[0].fallback && MaxUnits > kBehindUnit ? Behind.Draw(ew[0], h, alpha) : 0;
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_SCISSOR_TEST);
    glDepthMask(GL_TRUE);
    glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBindVertexArray(Vao);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    for (int n = 0; n < 2; n++)
    {
        Engine& e = E[n];
        const int w = ew[n];
        glViewport(0, 0, w, h);
        // (The engine's texture is the target; Screen() maps screens to engines.)
        glBindFramebuffer(GL_FRAMEBUFFER, e.fbo);
        FallbackScreen[e.screen] = e.fallback;
        if (e.fallback)
        {
            glUseProgram(BlitProgram);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, SoftTex[e.screen]);
            glUniform1i(glGetUniformLocation(BlitProgram, "uSoft"), 0);
            const bool moved = e.screen == WideScreen() && TopShift > 0.0f;
            const float sxs = moved ? w / wide[n] : w / 256.0f;
            glUniform2f(glGetUniformLocation(BlitProgram, "uScale"), sxs, h / 192.0f);
            glUniform1f(glGetUniformLocation(BlitProgram, "uLeft"), moved ? TopShift * sxs : 0.0f);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            continue;
        }
        BindEngine(n, false, hi3d, w / wide[n], h / 192.0f, wide[n]);
        glUniform1ui(glGetUniformLocation(Drawing, "uPieceLayers"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    if (HudOn && HudFrame() && !HudPieces.empty())
    {
        const int top = E[0].screen == Focus() ? 0 : 1;
        DrawHud(top, ew[top] / wide[top], h / 192.0f, ew[top], h, hi3d, wide);
    }
    glActiveTexture(GL_TEXTURE0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    // Screen() gives the texture of the engine on each screen.
    unsigned byEngine[2] = {ScreenTex[0], ScreenTex[1]};
    ScreenByScreen[E[0].screen] = byEngine[0];
    ScreenByScreen[E[1].screen] = byEngine[1];
}

// The HUD's pieces, over the screen that is shown.
void GLRenderer::DrawHud(int top, float sx, float sy, int w, int h, bool hi3d, const float* wide)
{
    constexpr size_t kTexels = 5;           // of a piece, for kHudVertex
    std::vector<float> items;
    items.reserve(HudPieces.size() * kTexels * 4);
    for (const HudPiece& p : HudPieces)
    {
        const auto color = [&](uint32_t c, float a) {
            for (int s = 16; s >= 0; s -= 8) items.push_back((c >> s & 255) / 255.0f);
            items.push_back(a);
        };
        items.insert(items.end(), {p.x, p.y, p.w, p.h});
        if (p.kind == HudPiece::Box) color(p.rimColor, 1.0f);
        else items.insert(items.end(), {p.sx, p.sy, p.sw, p.sh});
        color(p.color, p.sprites);
        color(p.edge, p.kind == HudPiece::Arrow ? (p.up ? 1.0f : 0.0f) : p.light);
        items.insert(items.end(), {(float)p.kind, p.radius, p.border, p.rim});
    }
    Fill(HudItems, items.data(), items.size() * sizeof(float));

    glBindFramebuffer(GL_FRAMEBUFFER, E[top].fbo);
    glViewport(0, 0, w, h);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    int bound = -1;                         // the engine BindEngine did
    for (size_t i = 0; i < HudPieces.size();)
    {
        const HudPiece& p = HudPieces[i];
        if (p.kind != HudPiece::Screen)
        {
            size_t end = i;
            while (end < HudPieces.size() && HudPieces[end].kind != HudPiece::Screen && HudPieces[end].face == p.face) end++;
            bound = -1;
            glUseProgram(HudProgram);
            const auto at = [&](const char* name) { return glGetUniformLocation(HudProgram, name); };
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_BUFFER, HudItemsTex);
            glUniform1i(at("uItems"), 0);
            glActiveTexture(GL_TEXTURE0 + 1);
            glBindTexture(GL_TEXTURE_2D, p.face == HudPiece::OwnFlag ? Player.Flag() : p.face ? Player.Face() : Pack.HudSheet());
            glUniform1i(at("uSheet"), 1);
            glActiveTexture(GL_TEXTURE0 + 11);
            glBindTexture(GL_TEXTURE_BUFFER, E[top].linesTex);
            glUniform1i(at("uTopLines"), 11);
            glUniform2f(at("uTopScale"), sx, sy);
            glUniform1f(at("uTopWide"), wide[top]);
            glUniform2f(at("uTarget"), (float)w, (float)h);
            glUniform1i(at("uFirst"), (GLint)i);
            glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(6 * (end - i)));
            i = end;
            continue;
        }
        i++;
        const int n = E[0].screen == p.screen ? 0 : 1;
        if (n != bound) BindEngine(n, true, hi3d, sx, sy, wide[n]);
        bound = n;
        glUniform1ui(glGetUniformLocation(Drawing, "uPieceLayers"), p.layers);
        glUniform4f(glGetUniformLocation(Drawing, "uPieceFrom"), p.sx, p.sy, p.sw, p.sh);
        glUniform4f(glGetUniformLocation(Drawing, "uPieceTo"), p.x * sx, p.y * sy, p.w * sx, p.h * sy);
        glUniform1ui(glGetUniformLocation(Drawing, "uPiece"), (unsigned)p.piece);
        glUniform2f(glGetUniformLocation(Drawing, "uOpacity"), p.sprites, p.ground);
        glUniform2f(glGetUniformLocation(Drawing, "uTopScale"), sx, sy);
        glUniform1f(glGetUniformLocation(Drawing, "uTopWide"), wide[top]);
        if (HdActive()) glUniform1f(glGetUniformLocation(Drawing, "uHdLod"), HdLod(sy * p.h / p.sh));
        glActiveTexture(GL_TEXTURE0 + 11);
        glBindTexture(GL_TEXTURE_BUFFER, E[top].linesTex);
        const int x0 = (int)std::floor(p.x * sx), x1 = (int)std::ceil((p.x + p.w) * sx);
        const int y0 = (int)std::floor(h - (p.y + p.h) * sy), y1 = (int)std::ceil(h - p.y * sy);
        glEnable(GL_SCISSOR_TEST);
        glScissor(x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0));
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glDisable(GL_SCISSOR_TEST);
    }
    glDisable(GL_BLEND);
}

// The program and an engine's memory for it.
void GLRenderer::BindEngine(int n, bool hud, bool hi3d, float scaleX, float scaleY, float wide)
{
    const Engine& e = E[n];
    const bool hd = HdActive();
    Drawing = hd ? HdProgram : Program;
    glUseProgram(Drawing);
    const struct { const char* name; GLenum target; unsigned tex; } binds[] = {
        {"uBG", GL_TEXTURE_BUFFER, e.bgVramTex}, {"uOBJ", GL_TEXTURE_BUFFER, e.objVramTex},
        {"uPal", GL_TEXTURE_BUFFER, e.palTex}, {"uOAM", GL_TEXTURE_BUFFER, e.oamTex},
        {"uLines", GL_TEXTURE_BUFFER, e.linesTex}, {"uList", GL_TEXTURE_BUFFER, hud ? e.hudListTex : e.sprListTex},
        {"uScroll", GL_TEXTURE_BUFFER, e.scrollTex}, {"uSprPos", GL_TEXTURE_BUFFER, e.sprPosTex},
        {"u3D", GL_TEXTURE_2D, Tex3D}, {"u3DHi", GL_TEXTURE_2D, hi3d ? Hi3D->OutputTexture() : 0u},
        {"uLevel", GL_TEXTURE_BUFFER, LevelTex}, {"uTopLines", GL_TEXTURE_BUFFER, e.linesTex},
        {"uHdMap", GL_TEXTURE_BUFFER, hd ? Pack.MapTexture(n) : 0u}, {"uHdSpr", GL_TEXTURE_BUFFER, hd ? Pack.SpriteTexture(n) : 0u},
        {"uHdXf", GL_TEXTURE_BUFFER, hd ? Pack.Transforms() : 0u}, {"uHdTiles", GL_TEXTURE_2D_ARRAY, hd ? Pack.Tiles() : 0u}};
    for (int i = 0; i < (hd ? 16 : 12); i++)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(binds[i].target, binds[i].tex);
        glUniform1i(glGetUniformLocation(Drawing, binds[i].name), i);
    }
    if (hd)
    {
        glUniform4iv(glGetUniformLocation(Drawing, "uHdBase"), 1, Pack.TileBase(n));
        glUniform4iv(glGetUniformLocation(Drawing, "uHdGroundAt"), 1, Pack.GroundPlace());
        glUniform1f(glGetUniformLocation(Drawing, "uHdLod"), HdLod(scaleY));
        const bool behind = n == 0 && BehindTex;
        glUniform1i(glGetUniformLocation(Drawing, "uHasBehind"), behind ? 1 : 0);
        if (MaxUnits > kBehindUnit)
        {
            glActiveTexture(GL_TEXTURE0 + kBehindUnit);
            glBindTexture(GL_TEXTURE_2D, behind ? BehindTex : 0);
            glUniform1i(glGetUniformLocation(Drawing, "uBehind"), kBehindUnit);
        }
    }
    glUniform1i(glGetUniformLocation(Drawing, "uEngine"), n);
    glUniform2f(glGetUniformLocation(Drawing, "uScale"), scaleX, scaleY);
    glUniform1f(glGetUniformLocation(Drawing, "uWide"), wide);
    const float wide3D = std::max(256.0f, Current ? Current->gameWidth : 256.0f);
    glUniform1f(glGetUniformLocation(Drawing, "u3DWide"), wide3D);
    glUniform1i(glGetUniformLocation(Drawing, "uLevelBG"), LevelBG);
    glUniform2i(glGetUniformLocation(Drawing, "uLevelOrigin"), LevelOriginX, LevelOriginY);
    glUniform1i(glGetUniformLocation(Drawing, "uLevelLoop"), LevelLoop);
    glUniform1i(glGetUniformLocation(Drawing, "uLevelEntries"), (int)LevelEntries);
    glUniform1ui(glGetUniformLocation(Drawing, "uLevelChunkCount"), LevelChunkCount);
    glUniform1ui(glGetUniformLocation(Drawing, "uLevelTileCount"), LevelTileCount);
    // (a moved 2D picture: the 3D layer centered on it)
    const float shift = e.screen == WideScreen() ? TopShift : 0.0f;
    glUniform1f(glGetUniformLocation(Drawing, "uShift"), shift);
    glUniform1ui(glGetUniformLocation(Drawing, "uNarrow"), e.screen == Focus() && Current ? Current->narrowLayers | (Current->message == PC_MESSAGE_INTERRUPTED && HasHudSheet() ? 0x100000u : 0u) : 0u);    // (the program writes that one)
    glUniform1f(glGetUniformLocation(Drawing, "u3DShift"), shift > 0.0f ? shift - (wide3D - 256.0f) / 2.0f : 0.0f);
    glUniform1ui(glGetUniformLocation(Drawing, "uBGMask"), e.bgVramMask);
    glUniform1ui(glGetUniformLocation(Drawing, "uOBJMask"), e.objVramMask);
    glUniform1i(glGetUniformLocation(Drawing, "uHi3D"), hi3d ? 1 : 0);
    glUniform2f(glGetUniformLocation(Drawing, "u3DScale"), hi3d ? Hi3D->Width() / 256.0f : 1.0f,
                hi3d ? Hi3D->Height() / 192.0f : 1.0f);
}

float GLRenderer::HudAway(float alpha) const
{
    if (!Current) return 0.0f;
    const bool follows = Previous && Previous->hud && Previous->number + 1 == Current->number;
    const float before = (float)(follows ? Previous->hudSlide : Current->hudSlide);
    return std::clamp(-(before + (Current->hudSlide - before) * alpha) / kHudSlide, 0.0f, 1.0f);
}

void GLRenderer::Read(int screen, std::vector<uint32_t>& bgra)
{
    const int engine = E[0].screen == screen ? 0 : 1;
    const int w = CurW[engine], h = CurH;
    std::vector<uint8_t> rgba((size_t)w * h * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, E[engine].fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    bgra.resize((size_t)w * h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
        {
            const uint8_t* p = &rgba[((size_t)(h - 1 - y) * w + x) * 4];
            bgra[(size_t)y * w + x] = 0xFF000000u | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
        }
}
}
