#pragma once

#include "Graphics/TextureHelper.hpp"
#include "Graphics/TileGrid.hpp"
#include "Math/Vec.hpp"

// A wave that runs to both sides from where something fell into the liquid. How high the middle was in each of the last
// frames is how high the surface is now, one column for each frame further away.
class Ripple {
public:
    enum { HEIGHT_COUNT = 64 };                 // a power of 2: head goes around

    fx32 heights[HEIGHT_COUNT];
    void (Ripple::*updateFunction)();
    fx32 x;                                     // in the stage
    fx32 strength;
    u16 angleStep;
    u16 angle;
    u8 timer;
    u8 head;                                    // where the next height goes

    void start(fx32 x, fx32 strength);
    void update();
    void init(u32 speedID);
    void spread();
    void rest();
    void addHeight();
    void fade();

    bool isResting() const { return updateFunction == &Ripple::rest; }
    fx32 getHeight(s32 column) const { return heights[(head - 1 - column) & (HEIGHT_COUNT - 1)]; }

    static const u16 speeds[3];                 // by WaveSettings::rippleSpeedID
};
CHECK_SIZEOF(Ripple, 0x118);

// The picture: strips of 2 pixels, each with its own height.
class LiquidMesh {
public:
#ifdef NSMB_PC
    enum { COLUMN_COUNT = 360, TEXTURE_COUNT = 8 };     // for the widest view; draw() takes as many as this one needs
#else
    enum { COLUMN_COUNT = 224, TEXTURE_COUNT = 8 };
#endif

    fx32 heights[COLUMN_COUNT];                 // pixels
    TextureInfo info;                           // the texture of this frame
    u32 textureParams[TEXTURE_COUNT];
    const u32* current;                         // in textureParams
    u8 timer;
    u8 delay;                                   // frames for each texture

    void draw(const Vec3& position, u32 alpha, fx16 textureScale);
    void animate();
    void setup(Texture& texture, u8 delay);
    void loadTextures(Texture& texture);
};
#ifndef NSMB_PC
CHECK_SIZEOF(LiquidMesh, 0x3B0);
#endif

// The surface of water, lava and poison, as wide as the screen: two waves that always go on, and ripples.
class LiquidSurface {
public:
    enum { RIPPLE_COUNT = 8, STRENGTH_COUNT = 4 };
    enum Type { TYPE_WATER, TYPE_LAVA, TYPE_POISON, TYPE_COUNT };

    struct WaveSettings {                       // A and B are the two waves
        fx32 frequencyA;                        // how far the angle moves when the camera does
        fx32 frequencyB;
        fx16 heightA;
        u16 stepA;                              // of the angle from one column to the next
        fx16 heightB;
        u16 stepB;
        s16 speedA;                             // of the angle in a frame
        s16 speedB;
        fx16 textureScale;
        u8 textureDelay;
        u8 rippleSpeedID;
    };

    Ripple ripples[RIPPLE_COUNT];
    LiquidMesh mesh;
    const WaveSettings* settings;
    fx32 offset;                                // for the places where the stage repeats itself: how far the camera went back
    u16 phaseA;
    u16 phaseB;
    u8 nextRipple;

    void addRipple(fx32 x, u32 strengthID);
    void draw(const Vec3& position, u32 alpha);
    void updateHeights(const Vec3& position, const Vec3& wrapped);
    void update();
    void setup(Texture& texture, u32 type);     // Type
    void limitHeights();
    void addWaves(fx32 x);

    static const fx32 rippleStrengths[STRENGTH_COUNT];
    static const WaveSettings waveSettings[TYPE_COUNT];

private:
    void addToColumn(u32 column, fx32 height)
    {
        if (column < LiquidMesh::COLUMN_COUNT)
            mesh.heights[column] += height;
    }
};
#ifndef NSMB_PC
CHECK_SIZEOF(LiquidSurface, 0xC80);
#endif
