// The DS picture of each frame, captured for the program's own GPU renderer: each 2D engine's
// registers on every scanline, its VRAM, palettes and OAM, and the 3D layer. melonDS's software
// renderer still draws every frame (the game can read its picture back through display capture,
// and it is the reference the GPU renderer is tested against); this wraps it and records what it
// was given.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "GPU2D.h"
#include "GPU3D.h"
#include "game_host.h"
#include "level_layer.h"
#include "PC/Link.hpp"

namespace melonDS { class GPU; namespace GPU2D { class SoftRenderer; } }

namespace render
{
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using s16 = int16_t;
using s32 = int32_t;

// One engine on one scanline, as melonDS drew it.
struct LineState
{
    u32 dispCnt;
    u16 bgCnt[4];
    u16 bgXPos[4], bgYPos[4];
    s32 bgXRef[2], bgYRef[2];       // the affine BGs' internal reference point for this line
    s16 rotA[2], rotB[2], rotC[2], rotD[2];
    u8 win0[4], win1[4], winCnt[4];
    u8 win0Active, win1Active;
    u8 bgMosaic[2], objMosaic[2];
    u8 bgMosaicY, objMosaicY;
    u16 blendCnt;
    u8 eva, evb, evy;
    u8 enabled;
    u16 masterBright;
    u16 vcount;                     // the line melonDS drew (differs when the game wrote VCOUNT)
    u16 x3d;                        // the 3D layer's horizontal offset
    u32 captureCnt;
};

struct EngineState
{
    LineState lines[192];
    std::vector<u8> bgVram, objVram;        // as the engine sees them (melonDS's flat views)
    std::vector<u8> bgExtPal, objExtPal;
    u8 palette[1024];                       // BG 512 bytes, then OBJ 512
    u8 oam[1024];
    game::SpriteOwner owners[128];          // what each of the sprites belongs to
    u8 objMosaicYAtSprites[192];            // (sprites of a line are drawn the line before)
};

// The 3D scene of one frame as melonDS's 3D renderer was given it (the fields named as GPU3D's, so
// melonDS's GL renderer reads them as it reads the emulated GPU's): its polygons and vertices
// (copied, the polygons pointing at this frame's own vertices), the render state, and the texture
// memory and palettes.
struct Frame3D
{
    bool valid = false;
    bool whole = true;                                 // not the scene that a save state was made in the middle of, or before
    uint64_t number = 0;
    u32 RenderDispCnt = 0;
    u8 RenderAlphaRef = 0;
    u16 RenderToonTable[32] = {};
    u16 RenderEdgeTable[8] = {};
    u32 RenderFogColor = 0, RenderFogOffset = 0, RenderFogShift = 0;
    u8 RenderFogDensityTable[34] = {};
    u32 RenderClearAttr1 = 0, RenderClearAttr2 = 0;
    u32 RenderNumPolygons = 0;
    std::vector<melonDS::Polygon*> RenderPolygonRAM;   // into Polys
    std::vector<melonDS::Polygon> Polys;
    std::vector<melonDS::Vertex> Verts;                // 10 for each polygon
    // Each polygon's place among all the game sent in the frame, culled ones too (melonDS sorts the
    // list it renders by screen position, which changes as things move; this stays from frame to
    // frame while the same models are drawn).
    std::vector<u32> Submission;
    // Every polygon as the game sent it, and what is needed to make the list above of them again (scene3d.h).
    std::vector<melonDS::SentPolygon> Sent;
    std::vector<melonDS::SentModel> Models;            // which of those are models, and where these' joints are
    std::vector<melonDS::SentJoint> Joints;
    bool ManualSort = false;                           // the translucent ones stay as they were sent
    int HiresScale = 16;                               // HiresPosition is in these parts of a pixel
    std::vector<u8> Texture;                           // 512 KB: the four texture slots
    std::vector<u8> TexPal;                            // 96 KB: the six texture palette slots

    Frame3D() = default;
    Frame3D(const Frame3D& o) { *this = o; }
    // (moving keeps the vectors' memory, so the polygon pointers stay right)
    Frame3D(Frame3D&&) = default;
    Frame3D& operator=(Frame3D&&) = default;
    Frame3D& operator=(const Frame3D& o);
    void CopyGeometry(const Frame3D& o);   // all but the texture memory
    void CopyState(const Frame3D& o);      // neither polygons nor texture memory
    void Relink();   // the polygons' pointers into this frame's own arrays
};

// In a level: which of the DS's backgrounds is behind it and where the camera is in the part of the level it can see (scenery.h),
// in pixels.
struct Backdrop
{
    int back = -1;                          // StageScreen::screenID; -1: none
    int world = 0, level = 0;               // from 1 on
    float x = 0, width = 0;                 // how far it is from the left end, and how far it can go
    float up = 0, height = 0;               // from the lower end
    int loop = 0;                           // after so many pixels the level goes on where it began; 0: it doesn't
    int repeats = 0;                        // the same of a part that is gone through again and again
};

// What the DS showed in one frame.
struct Frame
{
    Frame3D three;                          // the 3D scene shown in this frame (engine A's BG0)
    uint64_t number = 0;
    EngineState engine[2];
    bool engineAOnTop = true;
    std::vector<u32> soft[2];               // melonDS's picture: top, bottom (BGRA, 256x192)
    std::vector<u32> layer3D;               // the 3D layer (melonDS's software 3D, 6-bit color + 5-bit alpha), 256x192
    uint64_t features[2] = {0, 0};          // what each engine used (Feature bits), for the census
    float topWidth = 256.0f;                // the top screen's width in DS pixels (more: the game drew a wide view)
    float gameWidth = 256.0f;               // the game camera's width (its 3D is squeezed from this into 256 pixels)
    // The top screen's 2D picture moved right by this many DS pixels: a picture the game draws for
    // 256 pixels, in the middle of a wide screen (its 3D, gameWidth wide, is centered on it too).
    float topShift = 0.0f;
    uint32_t narrowLayers = 0;  // of the moved screen: layers (bits 0-3) and sprites (bit 4) that aren't drawn beside the DS's 256 pixels,
                                // layers (bits 8-11) whose first and last columns go on there, layers (16-19) that aren't drawn at all,
                                // and in bits 24-31 the column that goes on instead of those two, if it isn't 0
    // In a level: its whole terrain, to draw that BG from rather than from the DS's map (level_layer.h).
    LevelLayer level;
    Backdrop backdrop;
    bool bottomFocus = false;               // a menu the game draws on the bottom screen is up: show that one
    bool bothScreens = false;               // both are shown, one above the other (a minigame)
    bool touchBack = false;                 // and there is an arrow to touch (nsmb::GameState)
    // In a level: its HUD's pieces (PC/Values.hpp: PCHudPiece), which the renderer can put elsewhere (GLRenderer::SetHud).
    bool hud = false;
    uint32_t hudDrawn = 0;                  // a bit for each one drawn, PC_HUD_MEGA_METER too
    int hudSlide = 0;                       // how far the game has them out of the picture (0 down to -kHudSlide)
    uint32_t hudValues[7] = {};             // what they show: PC_OUT_HUD_COINS and the ones after it
    bool match = false;                     // it is Mario vs. Luigi's, which shows this
    PCMatchHud matchHud = {};
    uint32_t message = 0;                   // PC_message
    uint32_t files[2] = {0, 0};             // PC_OUT_FILES and PC_OUT_FILES_MORE
    int loops[4] = {0, 0, 0, 0};            // how far the coins, the ? blocks and the bricks are in their motion, of 256; 128: Luigi plays
};
const int kHudSlide = 20;                   // (COUNTER_HEIGHT)

// The census of what the game uses (bits of Frame::features).
enum Feature : uint64_t
{
    F_DispOff = 1ull << 0, F_DispNormal = 1ull << 1, F_DispVram = 1ull << 2, F_DispFifo = 1ull << 3,
    F_Mode0 = 1ull << 4,   // (bits 4-11: BG modes 0-7)
    F_BGText = 1ull << 12, F_BGAffine = 1ull << 13, F_BGExtTile = 1ull << 14, F_BGExtBmp256 = 1ull << 15,
    F_BGExtBmpDirect = 1ull << 16, F_BGLarge = 1ull << 17, F_3D = 1ull << 18,
    F_BGMosaic = 1ull << 19, F_OBJMosaic = 1ull << 20, F_Win0 = 1ull << 21, F_Win1 = 1ull << 22, F_WinObj = 1ull << 23,
    F_BlendAlpha = 1ull << 24, F_BlendUp = 1ull << 25, F_BlendDown = 1ull << 26,
    F_MasterUp = 1ull << 27, F_MasterDown = 1ull << 28, F_Capture = 1ull << 29, F_ForcedBlank = 1ull << 30,
    F_VCountMoved = 1ull << 31, F_BGExtPal = 1ull << 32, F_OBJExtPal = 1ull << 33,
    F_OBJNormal = 1ull << 34, F_OBJAffine = 1ull << 35, F_OBJDouble = 1ull << 36, F_OBJSemi = 1ull << 37,
    F_OBJWindow = 1ull << 38, F_OBJBitmap = 1ull << 39, F_OBJ8bpp = 1ull << 40, F_OBJ1D = 1ull << 41, F_OBJ2D = 1ull << 42,
    F_BGLineChange = 1ull << 43,   // scroll or BG control changed between scanlines (raster effects)
    F_EngineOff = 1ull << 44,
};
std::string FeatureNames(uint64_t f);

// Wraps melonDS's 3D renderer: records each scene it is given (Frame3D), then lets it render.
class Capture3D : public melonDS::Renderer3D
{
public:
    explicit Capture3D(std::unique_ptr<melonDS::Renderer3D> inner);
    melonDS::Renderer3D& Inner() { return *InnerRenderer; }

    void Reset(melonDS::GPU& gpu) override { InnerRenderer->Reset(gpu); }
    void VCount144(melonDS::GPU& gpu) override { InnerRenderer->VCount144(gpu); }
    void Stop(const melonDS::GPU& gpu) override { InnerRenderer->Stop(gpu); }
    void RenderFrame(melonDS::GPU& gpu) override;
    void RestartFrame(melonDS::GPU& gpu) override { InnerRenderer->RestartFrame(gpu); }
    u32* GetLine(int line) override { return InnerRenderer->GetLine(line); }
    u32* PeekLine(int line) override { return InnerRenderer->PeekLine(line); }
    void Blit(const melonDS::GPU& gpu) override { InnerRenderer->Blit(gpu); }
    void SetupAccelFrame() override { InnerRenderer->SetupAccelFrame(); }
    void PrepareCaptureFrame() override { InnerRenderer->PrepareCaptureFrame(); }
    void BindOutputTexture(int buffer) override { InnerRenderer->BindOutputTexture(buffer); }

    // The last scene given to the renderer (it shows in the next frame).
    const Frame3D& Last() const { return Done; }

private:
    std::unique_ptr<melonDS::Renderer3D> InnerRenderer;
    Frame3D Done;
    uint64_t Count = 0;
};

class Capture : public melonDS::GPU2D::Renderer2D
{
public:
    explicit Capture(melonDS::GPU& gpu);
    // The 3D scenes to attach to the frames (each frame shows the scene given before it).
    void SetCapture3D(Capture3D* c) { Scenes = c; }
    ~Capture() override;

    void DrawScanline(u32 line, melonDS::GPU2D::Unit* unit) override;
    void DrawSprites(u32 line, melonDS::GPU2D::Unit* unit) override;
    void VBlankEnd(melonDS::GPU2D::Unit* unitA, melonDS::GPU2D::Unit* unitB) override;

    // The newest complete frame (copied out; false until there is one).
    bool Latest(Frame& out);
    // Recording on or off (off: only melonDS's own picture is made, as without this).
    void SetEnabled(bool on) { Enabled = on; }
    // The width the game draws its top screen at from now on (screen/widescreen.cpp), given to the
    // frames completed after this.
    void SetTopWidth(float w) { TopWidth = w; }
    void SetGameWidth(float w) { GameWidth = w; }
    void SetTopShift(float s) { TopShift = s; }
    void SetNarrowLayers(uint32_t mask) { NarrowLayers = mask; }
    // The level's terrain, for the frames completed after this (the game's thread, as the frames are).
    void SetLevelLayer(const LevelLayer& l) { Level = l; }
    void SetBackdrop(const Backdrop& b) { Behind = b; }
    void SetBottomFocus(bool on) { BottomFocus = on; }
    void SetBothScreens(bool on, bool touchBack) { BothScreens = on, TouchBack = touchBack; }
    void SetHud(bool on) { Hud = on; }
    // Called with every complete frame before it is handed over (on the game's thread).
    void SetFinish(void (*f)(Frame&)) { Finish = f; }
    // Every feature an engine used since the last call (the census), cleared by reading it.
    uint64_t TakeFeatures(int engine) { return Seen[engine].exchange(0); }

private:
    void Snapshot(melonDS::GPU2D::Unit* unit);
    melonDS::GPU& GPU;
    std::unique_ptr<melonDS::GPU2D::SoftRenderer> Soft;
    Capture3D* Scenes = nullptr;
    bool Enabled = true;
    Frame Building;                 // the frame being drawn
    Frame Done;                     // the last complete one
    bool HaveDone = false;
    uint64_t Count = 0;
    std::mutex Lock;
    std::atomic<uint64_t> Seen[2] = {0, 0};
    std::atomic<float> TopWidth{256.0f};
    std::atomic<float> GameWidth{256.0f};
    std::atomic<float> TopShift{0.0f};
    std::atomic<uint32_t> NarrowLayers{0};
    LevelLayer Level;
    Backdrop Behind;
    std::atomic<bool> BottomFocus{false}, BothScreens{false}, TouchBack{false};
    std::atomic<bool> Hud{false};
    void (*Finish)(Frame&) = nullptr;
};
}
