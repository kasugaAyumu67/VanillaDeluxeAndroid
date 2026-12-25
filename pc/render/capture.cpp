// The DS picture of each frame, captured (capture.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "capture.h"

#include "PC/Values.hpp"

#include <cstring>

#include "GPU.h"
#include "GPU2D_Soft.h"
#include "GPU3D.h"

using namespace melonDS;

namespace render
{
std::string FeatureNames(uint64_t f)
{
    static const char* const names[] = {
        "display off", "normal display", "VRAM display", "FIFO display",
        "mode 0", "mode 1", "mode 2", "mode 3", "mode 4", "mode 5", "mode 6", "mode 7",
        "text BG", "affine BG", "extended tile BG", "256-color bitmap BG", "direct-color bitmap BG", "large BG", "3D",
        "BG mosaic", "OBJ mosaic", "window 0", "window 1", "OBJ window",
        "alpha blending", "brightness up", "brightness down",
        "master brightness up", "master brightness down", "display capture", "forced blank",
        "VCOUNT moved", "BG extended palettes", "OBJ extended palettes",
        "sprites", "affine sprites", "double-size sprites", "semi-transparent sprites",
        "window sprites", "bitmap sprites", "256-color sprites", "1D sprite mapping", "2D sprite mapping",
        "per-line BG changes", "engine off"};
    std::string out;
    for (int i = 0; i < (int)(sizeof names / sizeof *names); i++)
        if (f & (1ull << i)) out += (out.empty() ? "" : ", ") + std::string(names[i]);
    return out.empty() ? "nothing" : out;
}

// ---------------------------------------------------------------- 3D

Frame3D& Frame3D::operator=(const Frame3D& o)
{
    if (this == &o) return *this;
    CopyGeometry(o);
    Sent = o.Sent;
    Models = o.Models;
    Joints = o.Joints;
    Texture = o.Texture;
    TexPal = o.TexPal;
    return *this;
}

void Frame3D::CopyGeometry(const Frame3D& o)
{
    if (this == &o) return;
    CopyState(o);
    RenderNumPolygons = o.RenderNumPolygons;
    HiresScale = o.HiresScale;
    Polys = o.Polys;
    Verts = o.Verts;
    Submission = o.Submission;
    Relink();
}

void Frame3D::CopyState(const Frame3D& o)
{
    ManualSort = o.ManualSort;
    valid = o.valid;
    whole = o.whole;
    number = o.number;
    RenderDispCnt = o.RenderDispCnt;
    RenderAlphaRef = o.RenderAlphaRef;
    memcpy(RenderToonTable, o.RenderToonTable, sizeof RenderToonTable);
    memcpy(RenderEdgeTable, o.RenderEdgeTable, sizeof RenderEdgeTable);
    RenderFogColor = o.RenderFogColor;
    RenderFogOffset = o.RenderFogOffset;
    RenderFogShift = o.RenderFogShift;
    memcpy(RenderFogDensityTable, o.RenderFogDensityTable, sizeof RenderFogDensityTable);
    RenderClearAttr1 = o.RenderClearAttr1;
    RenderClearAttr2 = o.RenderClearAttr2;
}

void Frame3D::Relink()
{
    RenderPolygonRAM.resize(Polys.size());
    for (size_t i = 0; i < Polys.size(); i++)
    {
        RenderPolygonRAM[i] = &Polys[i];
        for (int k = 0; k < 10; k++) Polys[i].Vertices[k] = &Verts[i * 10 + k];
    }
}

Capture3D::Capture3D(std::unique_ptr<melonDS::Renderer3D> inner) : Renderer3D(false), InnerRenderer(std::move(inner))
{
    Done.Texture.resize(512 * 1024);
    Done.TexPal.resize(96 * 1024);
}

void Capture3D::RenderFrame(melonDS::GPU& gpu)
{
    InnerRenderer->RenderFrame(gpu);   // (it makes the flat texture copies current)
    const GPU3D& g = gpu.GPU3D;
    Frame3D& f = Done;
    f.valid = true;
    f.whole = g.RenderWhole;
    f.number = ++Count;
    f.RenderDispCnt = g.RenderDispCnt;
    f.RenderAlphaRef = g.RenderAlphaRef;
    memcpy(f.RenderToonTable, g.RenderToonTable, sizeof f.RenderToonTable);
    memcpy(f.RenderEdgeTable, g.RenderEdgeTable, sizeof f.RenderEdgeTable);
    f.RenderFogColor = g.RenderFogColor;
    f.RenderFogOffset = g.RenderFogOffset;
    f.RenderFogShift = g.RenderFogShift;
    memcpy(f.RenderFogDensityTable, g.RenderFogDensityTable, sizeof f.RenderFogDensityTable);
    f.RenderClearAttr1 = g.RenderClearAttr1;
    f.RenderClearAttr2 = g.RenderClearAttr2;
    const u32 n = g.RenderNumPolygons;
    f.RenderNumPolygons = n;
    f.Polys.resize(n);
    f.Verts.resize((size_t)n * 10);
    f.Submission.resize(n);
    for (u32 i = 0; i < n; i++)
    {
        const Polygon* p = g.RenderPolygonRAM[i];
        f.Polys[i] = *p;
        f.Submission[i] = p->Ordinal;
        for (u32 k = 0; k < p->NumVertices && k < 10; k++) f.Verts[i * 10 + k] = *p->Vertices[k];
    }
    f.Relink();
    f.Sent = g.RenderSentPolygons;
    f.Models = g.RenderSentModels;
    f.Joints = g.RenderSentJoints;
    f.ManualSort = g.RenderFlushAttributes & 1;
    memcpy(f.Texture.data(), gpu.VRAMFlat_Texture, 512 * 1024);
    memcpy(f.TexPal.data(), gpu.VRAMFlat_TexPal, 96 * 1024);
}

// ---------------------------------------------------------------- 2D

Capture::Capture(melonDS::GPU& gpu) : GPU(gpu), Soft(std::make_unique<GPU2D::SoftRenderer>(gpu))
{
    for (Frame* f : {&Building, &Done})
    {
        f->engine[0].bgVram.resize(512 * 1024);
        f->engine[0].objVram.resize(256 * 1024);
        f->engine[1].bgVram.resize(128 * 1024);
        f->engine[1].objVram.resize(128 * 1024);
        for (EngineState& e : f->engine)
        {
            e.bgExtPal.resize(32 * 1024);
            e.objExtPal.resize(8 * 1024);
        }
        f->soft[0].resize(256 * 192);
        f->soft[1].resize(256 * 192);
        f->layer3D.resize(256 * 192);
    }
}

Capture::~Capture() = default;

void Capture::Snapshot(GPU2D::Unit* unit)
{
    EngineState& e = Building.engine[unit->Num];
    if (unit->Num == 0)
    {
        memcpy(e.bgVram.data(), GPU.VRAMFlat_ABG, sizeof GPU.VRAMFlat_ABG);
        memcpy(e.bgExtPal.data(), GPU.VRAMFlat_ABGExtPal, sizeof GPU.VRAMFlat_ABGExtPal);
        memcpy(e.objExtPal.data(), GPU.VRAMFlat_AOBJExtPal, sizeof GPU.VRAMFlat_AOBJExtPal);
        memcpy(e.palette, &GPU.Palette[0], 1024);
    }
    else
    {
        memcpy(e.bgVram.data(), GPU.VRAMFlat_BBG, sizeof GPU.VRAMFlat_BBG);
        memcpy(e.bgExtPal.data(), GPU.VRAMFlat_BBGExtPal, sizeof GPU.VRAMFlat_BBGExtPal);
        memcpy(e.objExtPal.data(), GPU.VRAMFlat_BOBJExtPal, sizeof GPU.VRAMFlat_BOBJExtPal);
        memcpy(e.palette, &GPU.Palette[0x400], 1024);
    }
}

void Capture::DrawScanline(u32 line, GPU2D::Unit* unit)
{
    Soft->SetFramebuffer(Framebuffer[0], Framebuffer[1]);
    if (!Enabled)
    {
        Soft->DrawScanline(line, unit);
        return;
    }
    const int n = unit->Num;
    LineState& s = Building.engine[n].lines[line];
    s.dispCnt = unit->DispCnt;
    for (int i = 0; i < 4; i++)
    {
        s.bgCnt[i] = unit->BGCnt[i];
        s.bgXPos[i] = unit->BGXPos[i];
        s.bgYPos[i] = unit->BGYPos[i];
        s.winCnt[i] = unit->WinCnt[i];
        s.win0[i] = unit->Win0Coords[i];
        s.win1[i] = unit->Win1Coords[i];
    }
    for (int i = 0; i < 2; i++)
    {
        s.bgXRef[i] = unit->BGXRefInternal[i];
        s.bgYRef[i] = unit->BGYRefInternal[i];
        s.rotA[i] = unit->BGRotA[i];
        s.rotB[i] = unit->BGRotB[i];
        s.rotC[i] = unit->BGRotC[i];
        s.rotD[i] = unit->BGRotD[i];
        s.bgMosaic[i] = unit->BGMosaicSize[i];
        s.objMosaic[i] = unit->OBJMosaicSize[i];
    }
    s.win0Active = (u8)unit->Win0Active;
    s.win1Active = (u8)unit->Win1Active;
    s.bgMosaicY = unit->BGMosaicY;
    s.objMosaicY = unit->OBJMosaicY;
    s.blendCnt = unit->BlendCnt;
    s.eva = unit->EVA;
    s.evb = unit->EVB;
    s.evy = unit->EVY;
    s.enabled = unit->Enabled;
    s.masterBright = unit->MasterBrightness;
    s.vcount = GPU.VCount;
    s.x3d = GPU.GPU3D.GetRenderXPos();
    s.captureCnt = unit->CaptureCnt;

    Soft->DrawScanline(line, unit);

    if (line == 0) Snapshot(unit);   // (after the software renderer made the flat VRAM views current)
    if (line == 0 && n == 0)
    {
        // The 3D scene this frame shows: the last one given to the 3D renderer.
        if (Scenes) Building.three = Scenes->Last();
        else Building.three.valid = false;
    }
    if (n == 0 && (s.dispCnt & 0x8))
    {
        // The 3D layer as melonDS's software 3D renderer made it, before its X scroll (s.x3d).
        // (Peeked: the 2D renderer has just waited for this line; waiting again would hang.)
        if (u32* l3 = GPU.GPU3D.PeekRawLine(line)) memcpy(&Building.layer3D[line * 256], l3, 256 * 4);
        else memset(&Building.layer3D[line * 256], 0, 256 * 4);
    }

    // The census.
    uint64_t& f = Building.features[n];
    const u32 dispmode = (s.dispCnt >> 16) & (n ? 1 : 3);
    f |= F_DispOff << dispmode;
    if (!s.enabled && n) f |= F_EngineOff;
    if (s.vcount != line) f |= F_VCountMoved;
    if (dispmode == 1)
    {
        if (s.dispCnt & 0x80) f |= F_ForcedBlank;
        const u32 mode = s.dispCnt & 7;
        f |= F_Mode0 << mode;
        for (int bg = 0; bg < 4; bg++)
        {
            if (!(s.dispCnt & (0x100 << bg))) continue;
            if (bg == 0 && !n && (s.dispCnt & 0x8)) { f |= F_3D; continue; }
            int kind = 0;   // 0 text, 1 affine, 2 extended, 3 large
            if (mode == 6) kind = bg == 2 ? 3 : -1;
            else if (bg == 3) kind = mode >= 3 ? 2 : mode >= 1 ? 1 : 0;
            else if (bg == 2) kind = mode == 5 ? 2 : (mode == 4 || mode == 2) ? 1 : 0;
            if (mode == 7 && bg >= 2) kind = -1;
            if (kind == 0) f |= F_BGText;
            else if (kind == 1) f |= F_BGAffine;
            else if (kind == 3) f |= F_BGLarge;
            else if (kind == 2)
                f |= !(s.bgCnt[bg] & 0x80) ? F_BGExtTile : (s.bgCnt[bg] & 0x4) ? F_BGExtBmpDirect : F_BGExtBmp256;
            if (s.bgCnt[bg] & 0x40 && s.bgMosaic[0]) f |= F_BGMosaic;
        }
        if (s.dispCnt & 0x2000) f |= F_Win0;
        if (s.dispCnt & 0x4000) f |= F_Win1;
        if (s.dispCnt & 0x8000) f |= F_WinObj;
        const u32 effect = (s.blendCnt >> 6) & 3;
        if (effect == 1) f |= F_BlendAlpha;
        if (effect == 2) f |= F_BlendUp;
        if (effect == 3) f |= F_BlendDown;
        if (s.dispCnt & (1u << 30)) f |= F_BGExtPal;
        if (line > 0)
        {
            const LineState& p = Building.engine[n].lines[line - 1];
            if (memcmp(p.bgXPos, s.bgXPos, sizeof s.bgXPos) || memcmp(p.bgYPos, s.bgYPos, sizeof s.bgYPos) ||
                memcmp(p.bgCnt, s.bgCnt, sizeof s.bgCnt) || p.dispCnt != s.dispCnt)
                f |= F_BGLineChange;
        }
    }
    if ((s.masterBright >> 14) == 1 && (s.masterBright & 0x1F)) f |= F_MasterUp;
    if ((s.masterBright >> 14) == 2 && (s.masterBright & 0x1F)) f |= F_MasterDown;
    if (!n && (s.captureCnt & (1u << 31))) f |= F_Capture;

    if (line == 191 && n == 1)
    {
        // The frame is complete: melonDS's two pictures, then hand it over.
        bool aTop = true;
        for (int b = 0; b < 2; b++)
            if (Framebuffer[0] == GPU.Framebuffer[b][1].get()) aTop = false;
        Building.engineAOnTop = aTop;
        memcpy(Building.soft[aTop ? 0 : 1].data(), Framebuffer[0], 256 * 192 * 4);
        memcpy(Building.soft[aTop ? 1 : 0].data(), Framebuffer[1], 256 * 192 * 4);
        Building.number = ++Count;
        Building.topWidth = TopWidth;
        Building.gameWidth = GameWidth;
        Building.topShift = TopShift;
        Building.narrowLayers = NarrowLayers;
        Building.level = Level;
        Building.backdrop = Behind;
        Building.bottomFocus = BottomFocus;
        Building.bothScreens = BothScreens;
        Building.touchBack = TouchBack;
        Building.hud = Hud;
        if (Finish) Finish(Building);
        Seen[0] |= Building.features[0];
        Seen[1] |= Building.features[1];
        std::lock_guard<std::mutex> lock(Lock);
        std::swap(Building, Done);
        HaveDone = true;
        Building.features[0] = Building.features[1] = 0;
    }
}

void Capture::DrawSprites(u32 line, GPU2D::Unit* unit)
{
    Soft->SetFramebuffer(Framebuffer[0], Framebuffer[1]);
    Soft->DrawSprites(line, unit);
    if (!Enabled) return;
    const int n = unit->Num;
    EngineState& e = Building.engine[n];
    if (line < 192) e.objMosaicYAtSprites[line] = unit->OBJMosaicY;
    if (line != 0) return;
    memcpy(e.objVram.data(), n ? GPU.VRAMFlat_BOBJ : GPU.VRAMFlat_AOBJ, n ? sizeof GPU.VRAMFlat_BOBJ : sizeof GPU.VRAMFlat_AOBJ);
    memcpy(e.oam, &GPU.OAM[n ? 0x400 : 0], 1024);
    if (const game::SpriteOwner* o = game::SpriteOwners(n)) memcpy(e.owners, o, sizeof e.owners);
    else memset(e.owners, 0, sizeof e.owners);
    Building.hudDrawn = game::GetValue(PC_OUT_HUD_DRAWN);
    Building.hudSlide = (int)game::GetValue(PC_OUT_HUD_SLIDE);
    for (int i = 0; i < 7; i++) Building.hudValues[i] = game::GetValue(PC_OUT_HUD_COINS + i);
    static const uint32_t vsMode = game::Symbol("_ZN4Game6vsModeE"), matchHud = game::Symbol("PC_matchHud"), message = game::Symbol("PC_message");
    Building.match = game::At<int32_t>(vsMode) != 0;
    if (Building.match) Building.matchHud = game::At<PCMatchHud>(matchHud);
    Building.message = game::At<uint32_t>(message);
    for (int i = 0; i < 2; i++) Building.files[i] = game::GetValue(PC_OUT_FILES + i);
    for (int i = 0; i < 3; i++) Building.loops[i] = game::GetValue(PC_OUT_LOOPS) >> (8 * i) & 255;
    Building.loops[3] = game::GetValue(PC_OUT_HUD_LIVES) & 0x10000 ? 128 : 0;
    memcpy(e.palette + 512, &GPU.Palette[n ? 0x600 : 0x200], 512);

    // The census of the sprites.
    if (!(unit->DispCnt & 0x1000)) return;
    uint64_t& f = Building.features[n];
    const u16* oam = (const u16*)e.oam;
    for (int i = 0; i < 128; i++)
    {
        const u16 a0 = oam[i * 4], a1 = oam[i * 4 + 1];
        (void)a1;
        const bool affine = a0 & 0x100;
        if (!affine && (a0 & 0x200)) continue;   // hidden
        f |= affine ? F_OBJAffine : F_OBJNormal;
        if (affine && (a0 & 0x200)) f |= F_OBJDouble;
        switch ((a0 >> 10) & 3)
        {
        case 1: f |= F_OBJSemi; break;
        case 2: f |= F_OBJWindow; break;
        case 3: f |= F_OBJBitmap; break;
        }
        if (a0 & 0x2000) f |= F_OBJ8bpp;
        if (a0 & 0x1000 && unit->OBJMosaicSize[0]) f |= F_OBJMosaic;
    }
    f |= (unit->DispCnt & 0x10) ? F_OBJ1D : F_OBJ2D;
    if (unit->DispCnt & (1u << 31)) f |= F_OBJExtPal;
}

void Capture::VBlankEnd(GPU2D::Unit* unitA, GPU2D::Unit* unitB)
{
    Soft->SetFramebuffer(Framebuffer[0], Framebuffer[1]);
    Soft->VBlankEnd(unitA, unitB);
}

bool Capture::Latest(Frame& out)
{
    std::lock_guard<std::mutex> lock(Lock);
    if (!HaveDone) return false;
    out = Done;
    return true;
}
}
