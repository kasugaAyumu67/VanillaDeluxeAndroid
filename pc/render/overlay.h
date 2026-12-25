// Pieces drawn over the game's picture in the window (OpenGL 3.3, into the bound framebuffer):
// parts of the screens' textures (the world map's overview panel, the star coins and the stored
// item from the bottom screen) and rounded boxes, blended, in window pixels from the top left.
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#pragma once
#include <string>

namespace render
{
struct Rect
{
    float x = 0, y = 0, w = 0, h = 0;
    bool Contains(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};

class Overlay
{
public:
    ~Overlay();
    // Needs a current OpenGL 3.3 context with the functions loaded.
    bool Init(std::string& why);
    // Before the pieces of one picture: the window's drawable size.
    void Begin(int dw, int dh);
    // Part of a texture: src in the texture's own units over (tw, th), from its top left (the
    // screens' textures have row 0 at the bottom: given here as seen), into dst, its alpha times a.
    void Image(unsigned tex, float tw, float th, const Rect& src, const Rect& dst, float a = 1.0f);
    // A box with rounded corners: fill, then a border of this width inside its edge (colors RGBA 0-1).
    void Box(const Rect& dst, float radius, const float fill[4], float border, const float edge[4]);
    // Around a picture that is narrower than the window: this texture (as wide as the window, its middle), out of focus and dark.
    void Backdrop(unsigned tex, float aspect);
    void End();

private:
    unsigned Program = 0, Vao = 0, Sampler = 0;
    int W = 1, H = 1;
};
}
