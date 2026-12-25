// The backgrounds of New Super Mario Bros. U Deluxe behind the levels: scenes in 3D that take the place of the DS's two pictures
// (BG1, the far one, and BG3, the near one). They come out of a pack that tools/models/make_scenes.py makes from the player's own
// copy; it says which scene is behind which level and how each is looked at.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "capture.h"

namespace render
{
class Scenery
{
public:
    ~Scenery() { Close(); }
    // These need the renderer's OpenGL context.
    bool Open(const std::string& path, std::string& why);
    void Close();
    bool IsOpen() const { return !Places.empty(); }
    int Count() const { return (int)Entries.size(); }

    // For the frame that Draw goes to (follows: the one it comes from is right before it); loads the scene when a level with another
    // one begins.
    void Prepare(const Frame& now, bool follows);
    // Whether the frame has a scene.
    bool Any() const { return Current != nullptr; }
    // Draws it for a screen of w x h pixels, alpha of the way from the frame before to this one; the picture is the texture returned.
    unsigned Draw(int w, int h, float alpha);

private:
    struct Look { std::string code; bool cut; int fog; unsigned program; int view, place, eye, moves, bends, colors[7], ref, fogColor, fogReach; };
    struct Place { uint32_t back, world, level, scene; };
    struct Entry { std::string name; uint64_t at, size; };
    struct Material { int look, pictures[6]; uint8_t wraps[12]; uint32_t blend, write, faces, test; float numbers[69]; };
    struct Track { uint32_t material, number, frames; std::vector<float> values; };
    struct Joint { uint32_t frames; std::vector<float> matrices; };     // 3 x 4 each
    struct Part { uint32_t material; int joint; uint32_t joints, first, count; };    // (its corners say which of the joints, from this one on)
    struct Fog { bool on; float start, reach, color[3]; };
    struct Scene
    {
        int number;
        uint64_t used;
        float x[2], y, tall, up, most, lift, wide, empty[3];
        Fog fogs[2];
        std::vector<unsigned> textures;
        std::vector<Material> materials;
        std::vector<Track> tracks;
        std::vector<Joint> joints;
        std::vector<Part> parts;
        unsigned vertices = 0, indices = 0, vao = 0;
    };
    struct View { float x = 0, y = 0, shift = 0; double time = 0; };

    Scene* Load(int number, std::string& why);
    void Drop(Scene& s);
    bool Compile(Look& l, std::string& why);
    View Look_(const Scene& s, const Backdrop& b);

    std::string Path;
    std::vector<Look> Looks;
    std::vector<Place> Places;
    std::vector<Entry> Entries;
    std::vector<std::unique_ptr<Scene>> Loaded;     // the last few
    std::vector<char> Broken;                       // scenes that could not be loaded
    Scene* Current = nullptr;
    View From, To;
    // How the level's way becomes the scene's: kept until the player is somewhere else at once.
    float Rate = 1, Offset = 0, UpRate = 0, UpStart = 0, Way = 0, LastX = 0, LastY = 0;
    uint64_t LastFrame = ~0ull;
    uint64_t Uses = 0;
    int Shown = -1;                                 // the scene that the way is for
    unsigned Fbo = 0, ColorBuffer = 0, DepthBuffer = 0, Out = 0, OutFbo = 0;
    int W = 0, H = 0;
};
}
