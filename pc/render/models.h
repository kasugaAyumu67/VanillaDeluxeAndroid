// Models of the player's own to draw in place of the DS's (made by tools/models): where the game draws a model that the pack
// has another for, the DS's polygons are left out and the other one moves with the DS model's joints, so everything that the
// game does with it stays. What the DS has only flat pictures of (PCModel) comes with motions of its own.
//
// The game tells which model it draws and where its joints are (command 0x0E, pc/game/Models.cpp).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "capture.h"

namespace render
{
class Models
{
public:
    // Both need the OpenGL context of the renderer. enemies, objects: which of the pack's are used; objects are star coins, flags
    // and such, which go with the coins, blocks and HUD (render/hdtex.h).
    bool Open(const std::string& path, bool enemies, bool objects, std::string& why);
    void Close();
    bool IsOpen() const { return Program != 0; }
    int Count() const { return (int)List.size(); }
    // A character's head as a picture, kFace pixels square, its colors times how opaque it is (0: the pack is none).
    unsigned Face() const { return FaceTexture; }
    // Its flag, for the strip that shows how far a level is: likewise.
    unsigned Flag() const { return FlagTexture; }
    static const int kFace = 256;
    // What the game has to know (PC_MODELS in decomp/include/PC/Values.hpp).
    uint32_t ForTheGame() const { return IsOpen() ? 0x80000000u | (Original ? 0 : Pictures) : 0; }
    // The DS's own models, with the pack kept ready. (The game still draws what it draws with models alone for the frames that it
    // has made already: those stay until its next ones, which have ForTheGame's pictures.)
    void SetOriginal(bool on) { Original = on; NowNumber = ~0ull; }

    // Where that pack (while it is open) has a model too, this one's isn't drawn.
    void SetBelow(const Models* other) { Above = other; }

    // As Scene3D::Pair. Afterwards Hidden says which of the frame's polygons are not to be drawn (one for each it was sent).
    void Pair(const Frame3D* before, const Frame3D& now, float scrollX, float scrollY);
    const std::vector<char>& Hidden() const { return Gone; }
    // Where they are, alpha of the way from the frame before to this one; then Any and Draw.
    void At(float alpha);
    bool Any() const { return !Now.empty(); }
    bool WBuffer() const { return !Now.empty() && Now[0].wBuffer; }
    // Between the opaque polygons and the others: depth test on, the DS's colors and attributes the targets.
    void Draw(bool fog);

    // (tests) For every model of the frame: its number, where the DS's polygons are and where the other one is.
    void Report() const;

private:
    struct Texture { unsigned name; };
    struct Material
    {
        int texture, light, shine, around;      // pictures; -1: none
        uint32_t wrapU, wrapV;
        float tint[4];
        uint32_t flags;
        int looks[4];
    };
    struct Range { uint32_t material, first, count; };
    struct Bone { int parent, joint, before, follows, and_; float pivot[3], linear[9], place[3]; };
    struct Motion { uint32_t number, laps, mask, frames; std::vector<float> matrices; };
    struct Model
    {
        std::string name;
        std::vector<Bone> bones;
        std::vector<std::array<float, 12>> joints;      // of the DS's model at rest, the other way around
        std::vector<Material> materials;
        std::vector<Range> ranges;
        std::vector<Motion> motions;
        std::vector<float> points;                      // (Report)
        std::vector<uint8_t> pointBones;
        uint32_t firstVertex, firstIndex;
    };
    struct Thing                            // one that is drawn
    {
        int model;
        uint32_t owner, part, key, variant;
        uint32_t mask;                      // of its ranges
        uint32_t attributes;
        bool wBuffer, own;
        float x, y;                         // -1..1 across the layer
        float projection[16], viewport[6];
        std::vector<float> bones;           // 3 x 4 each
        int partner = -1;
        float dx = 0, dy = 0;               // what has none moves along with the level
        float seen[4] = {0, 0, 0, 1};       // the side of this plane that is (a player in a pipe)
        uint32_t first, end;                // the DS's polygons
    };
    struct Clock { uint32_t motion, time, lap; };

    void Find(const Frame3D& f, std::vector<Thing>& out, bool clocks);
    void Place(const Model& m, const Frame3D& f, const melonDS::SentModel& s, Thing& t) const;
    void Move(const Model& m, const melonDS::SentModel& s, Thing& t, bool clocks);
    static void InPipe(const melonDS::SentModel& s, Thing& t);

    std::vector<Model> List;
    std::vector<unsigned> Textures;
    std::unordered_map<uint64_t, int> Bindings;
    uint32_t Pictures = 0;
    unsigned FaceTexture = 0, FlagTexture = 0;      // (of Textures)
    const Models* Above = nullptr;
    bool Original = false;
    std::vector<Thing> Now, Before;
    const Frame3D* Frame = nullptr;
    uint64_t NowNumber = ~0ull;
    std::vector<char> Gone;
    std::unordered_map<uint64_t, Clock> Clocks, ClocksNext;
    std::vector<float> Bones;                // of what is drawn, all after each other
    float Alpha = 1;
    unsigned Program = 0, Vao = 0, Vertices = 0, Indices = 0, BoneBuffer = 0;
    int UProjection = -1, UViewport = -1, UTint = -1, UFlags = -1, UAlpha = -1, UAttributes = -1, UWBuffer = -1, UStar = -1, USeen = -1;
};
}
