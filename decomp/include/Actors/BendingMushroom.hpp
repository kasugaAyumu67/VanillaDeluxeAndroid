#pragma once

#include "Actors/MushroomPictures.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Platform.hpp"

class BendingMushroom;

class BendingMushroomStem {
public:
    enum { SEGMENT_COUNT = 8, VERTEX_COUNT = (SEGMENT_COUNT + 1) * 2 };

    Texture texture;
    QuadStrip::Vertex vertices[VERTEX_COUNT];
    u32 textureParams;
    u32 paletteParams;

    void render(const Vec3& position);
    // Turns every segment but the first by a seventh of angle. end: where the last one begins, from the middle.
    void bend(Vec3& end, s16 angle);
    void setup();
};
CHECK_SIZEOF(BendingMushroomStem, 0x58);

// The cap and what there is to stand on it: a slope, the top and another slope.
class BendingMushroomCap {
public:
    enum { PLATFORM_COUNT = 3, POINT_COUNT = PLATFORM_COUNT + 1 };

    enum Side { SIDE_NONE, SIDE_LEFT, SIDE_RIGHT };

    Vec3 offset;                            // of where the stem's last segment begins, from the stem's middle
    u8 middles;                             // the cap's pieces
    SegmentPlatform platforms[PLATFORM_COUNT];
    Vec2 points[POINT_COUNT];
    MushroomCap cap;

    BendingMushroomCap() {}
    ~BendingMushroomCap();                  // takes the platforms away

    void render(const Vec3& stemPlace, u16 angle);
    s32 getPlayerSide(fx32 x);              // of a point, by 12 pixels at least
    void rotatePoints(Vec2* turned, s16 angle);
    void updatePlatforms(BendingMushroom* owner);
    void initPlatforms(BendingMushroom* owner);
    void setup();
};
CHECK_SIZEOF(BendingMushroomCap, 0x1AC);

inline BendingMushroomCap::~BendingMushroomCap()
{
    for (s32 i = 0; i < PLATFORM_COUNT; i++)
        platforms[i].unlink();
}

// A mushroom that bends to the side where a player stands. Object 0x69.
class BendingMushroom : public StageEntity {
public:
    typedef bool (BendingMushroom::*StateFunction)(void* arg);

    enum Setting {
        SETTING_BEND_SPEED = 3,
        SETTING_WIDTH = 0x30                // of the cap: its middle pieces
    };

    StateFunction updateFunction;
    s16 updateStep;
    s16 angle;
    s16 lastAngle;
    s8 side;                                // BendingMushroomCap::Side
    Vec3 unk404;
    Vec3 pictureOrigin;                     // the stem's middle while it is straight. The position is its top
    s16 bendSpeed;
    s16 bendAccel;
    BendingMushroomStem stem;
    BendingMushroomCap cap;

    BendingMushroom() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BendingMushroom() {}
    virtual bool updateMain();

    bool updateState(void* arg);
    void bend(s32 side);
    bool mainState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const u32 stemTexCoords[BendingMushroomStem::VERTEX_COUNT];
    static const ActorProfile profile;

private:
    void setBendAccel();
};
CHECK_SIZEOF(BendingMushroom, 0x62C);

inline bool isSet(const BendingMushroom::StateFunction& function) { return *(const u32*)&function != 0; }
