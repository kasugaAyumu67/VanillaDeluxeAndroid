// The 3D scene between two frames of the game. Each polygon the game sends says whose it is (command 0x0F, src: PC_tag3D), so
// a thing is found in the frame before by what it is, not by what looks alike; its polygons are moved as the game sent them,
// before culling and clipping, which are done anew for each picture by the rules of melonDS's geometry engine.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
// Culling, clipping and the viewport: from melonDS's GPU3D.cpp, Copyright 2016-2025 melonDS team, GPL-3.0-or-later.
#pragma once
#include <string>
#include <unordered_map>
#include <vector>

#include "capture.h"

namespace render
{
class Scene3D
{
public:
    // Finds what the frame shows in the one before (null: there is none to go by). scrollX, scrollY: how far what stands still
    // in the world moved in the 3D layer since, in its pixels, or 0; what was not there before goes along with it.
    // holdTiles: 3D terrain tiles (pipes) that the game stops drawing a frame before what flies off in their place appears are
    // drawn that frame too.
    void Pair(const Frame3D* before, const Frame3D& now, float scrollX, float scrollY, bool holdTiles);
    // The scene, alpha of the way from the frame before (0) to this one (1). Polygons across all of stretchFrom..stretchTo (pixels
    // of the layer; none when they are the same) reach across the whole layer. Valid until the next call.
    const Frame3D& At(float alpha, float stretchFrom = 0.0f, float stretchTo = 0.0f);
    // Which of the frame's polygons are not in it (one for each; null or empty: all are), from the next At on.
    void Hide(const std::vector<char>* hidden) { Hidden = hidden && !hidden->empty() ? hidden : nullptr; }
    // The game's curtain, which comes down and goes up between a pipe's two ends, is as wide as the DS's screen: what these parts
    // (from up to end) draw goes on to both sides, until it reaches across the layer.
    void SetCurtain(u32 from, u32 end) { CurtainFrom = from, CurtainEnd = end; }
    // Whether there is a scene to draw this way (after a save state is loaded the first frame has melonDS's polygons only).
    bool Ready() const { return Now && Now->valid && (!Now->Sent.empty() || Now->Polys.empty()); }
    bool Moves() const { return Moving; }

    int Paired() const { return PairedCount; }
    int Unpaired() const { return UnpairedCount; }
    int Held() const { return (int)HeldTiles.size(); }
    // (tests) How many polygons differ from those melonDS made of the same frame.
    int DifferFromDS();
    void Dump(const std::string& path) const;

private:
    struct Run                          // what was drawn at once
    {
        u32 owner, part;
        int first, count;
        float x, y;                     // its middle: -1..1 across the layer
        float left, right, bottom, top; // its edges
        bool placed;                    // it has one
        int partner;                    // the run it was in the frame before, or -1
    };
    struct Match                        // what a polygon does between the frames
    {
        int before;                     // the same polygon in the frame before, or -1: it moves by dx, dy
        float dx, dy;                   // -1..1 across the layer
    };
    static void FindRuns(const Frame3D& f, std::vector<Run>& runs);
    void PairRuns(Run& now, const Run& before);
    void Emit(const melonDS::SentPolygon& p);
    static void Widen(melonDS::Vertex* v, int n);

    const std::vector<char>* Hidden = nullptr;
    u32 CurtainFrom = 0, CurtainEnd = 0;
    const Frame3D* Now = nullptr;
    const Frame3D* Before = nullptr;
    bool Moving = false;
    float ScrollX = 0, ScrollY = 0;     // -1..1 across the layer
    std::vector<Run> Runs, RunsBefore;
    std::vector<Match> Matches;
    std::vector<int> HeldTiles;         // polygons of the frame before
    int PairedCount = 0, UnpairedCount = 0;
    Frame3D Out;
    int Hires = 256;
    struct Order { u32 key; u32 index; };
    std::vector<Order> Sorted;
    std::vector<melonDS::Polygon> Polys;
    std::vector<melonDS::Vertex> Verts;
};
}
