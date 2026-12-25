#pragma once

#include "Graphics/CurveStrip.hpp"
#include "Graphics/QuadStrip.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/TileGrid.hpp"

// The mushrooms to stand on: a cap each and, but for those that stretch, a stem that bends. Points of a cap are in
// units of 64 pixels, from its mushroom's middle.

// A cap of 32 pixels wide pieces: an end on each side and any number of middle ones.
class MushroomCap {
public:
    enum Type {
        TYPE_ORANGE,
        TYPE_GREEN,
        TYPE_PURPLE,
        TYPE_COUNT
    };

    Texture texture;
    TextureInfo info;
    fx16 top;
    fx16 bottom;
    fx16 left;
    fx16 rightEnd;                          // where the last piece begins

    void render(const Vec3& position, u16 angle);
    void setup(fx32 y, s32 middles);
    void setY(fx32 y);                      // of its middle
    bool load(s32 type);
    static void loadFile(s32 type);

    static const s32 fileIDs[TYPE_COUNT];
};
CHECK_SIZEOF(MushroomCap, 0x18);

// Leaves the cap at a right angle and goes straight down at its foot. The position is its middle, where it bends.
class MushroomStem {
public:
    enum { CORNER_COUNT = 3 };

    CurveStrip strip;
    CurvePoint points[CurveStrip::PIECE_POINTS + 1];
    Vec2 corners[CORNER_COUNT];
    fx32 lengths[CORNER_COUNT - 1];
    fx32 length;

    void render(const Vec3& position, u16 angle);
    void setup(fx32 length, s8 halfWidth, fx32 textureWidth, u16 angle);
    void updateCorners(u16 angle);
    bool load(u32 fileID);
    static bool loadFile(u32 fileID);
};
CHECK_SIZEOF(MushroomStem, 0x168);

class SwayingMushroomPicture {
public:
    MushroomCap cap;
    MushroomStem stem;

    SwayingMushroomPicture() {}
    virtual ~SwayingMushroomPicture();

    void setLength(fx32 length);
    void render(const Vec3& position, u16 angle);
    void setup(fx32 length, s32 middles);
    bool load(s32 type);
    static void loadFiles(s32 type);
};
CHECK_SIZEOF(SwayingMushroomPicture, 0x184);

// Bulges in its middle while it is pressed together.
class BouncyMushroomCap {
public:
    Texture texture;
    TextureInfo info;
    fx16 top;
    fx16 bottom;

    void render(const Vec3& position, fx32 bulge);
    void setup(fx32 y);
    void setY(fx32 y);
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(BouncyMushroomCap, 0x14);

class BouncyMushroomStem : public MushroomStem {
public:
    bool load();
    static bool loadFile();
};

class BouncyMushroomPicture {
public:
    BouncyMushroomCap cap;
    BouncyMushroomStem stem;

    void render(const Vec3& position, fx32 bulge);
    void setup(fx32 length);
    bool load();
    static void loadFiles();
};
CHECK_SIZEOF(BouncyMushroomPicture, 0x17C);

// Two ends of 16 pixels and a middle that stretches between them.
class WideningMushroomCap {
public:
    Texture texture;
    TextureInfo info;
    fx16 top;
    fx16 bottom;

    void render(const Vec3& position, fx32 width);      // width: the middle's
    void setup(fx32 top, fx32 bottom);
    void setBottom(fx32 y);
    void setTop(fx32 y);
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(WideningMushroomCap, 0x14);

class WideningMushroomStem : public MushroomStem {
public:
    bool load();
    static bool loadFile();
};

class WideningMushroomPicture {
public:
    WideningMushroomCap cap;
    WideningMushroomStem stem;
    Vec3 position;                          // of its foot
    fx32 height;
    fx32 stemLength;

    void setCapHeight(fx32 capHeight);
    void render(fx32 width);
    void setup(const Vec3& position, fx32 height, fx32 capHeight);
    bool load();
    static void loadFiles();
};
CHECK_SIZEOF(WideningMushroomPicture, 0x194);

class SeesawMushroomCap : public MushroomCap {
public:
    bool load();
    static void loadFile();
};

class SeesawMushroomStem : public MushroomStem {
public:
    bool load();
    static bool loadFile();
};

class SeesawMushroomPicture {
public:
    enum { LENGTH = FX32(100) };

    SeesawMushroomCap cap;
    SeesawMushroomStem stem;

    void render(const Vec3& position, u16 angle);
    void setup(s32 middles);
    bool load();
    static void loadFiles();
};
CHECK_SIZEOF(SeesawMushroomPicture, 0x180);

// Like MushroomCap, of 16 pixels wide pieces.
class StretchingMushroomCap {
public:
    enum Type {
        TYPE_ORANGE,
        TYPE_YELLOW,
        TYPE_COUNT
    };

    Texture texture;
    TextureInfo info;
    fx16 top;
    fx16 bottom;
    fx16 left;
    fx16 rightEnd;

    void render(const Vec3& position);
    void setup(fx32 y, s32 middles);
    void setY(fx32 y);
    bool load(s32 type);
    static void loadFiles();

    static const s32 fileIDs[TYPE_COUNT];
};
CHECK_SIZEOF(StretchingMushroomCap, 0x18);

// Straight. The position is its foot.
class StretchingMushroomStem {
public:
    Texture texture;
    u32 topParams;                          // textures: just below the cap,
    u32 params;                             // and the rest, which repeats
    u32 paletteParams;

    void render(const Vec3& position, fx32 fullHeight, fx32 height);
    void setup();
    bool load();
    static void loadFile();
};
CHECK_SIZEOF(StretchingMushroomStem, 0x14);

class StretchingMushroomPicture {
public:
    StretchingMushroomCap cap;
    StretchingMushroomStem stem;
    fx32 fullHeight;
    fx32 height;

    void setHeight(fx32 height);
    void render(const Vec3& position);      // of its foot
    void setup(fx32 fullHeight, fx32 height, s32 middles);
    bool load(s32 type);
    static void loadFiles();
};
CHECK_SIZEOF(StretchingMushroomPicture, 0x34);
