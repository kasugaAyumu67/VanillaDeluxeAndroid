#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/TextureHelper.hpp"
#include "Physics/Collider.hpp"

// Draws the floor: its two ends, 16 pixels wide each, and the middle.
class BumpFloorRenderer {
public:
    enum Part { PART_MIDDLE, PART_LEFT, PART_RIGHT, PART_COUNT };

    Texture textures[PART_COUNT];
    TextureInfo infos[PART_COUNT];

    // heights: every 4 pixels from its left end, in units of 1/64 pixel. flat: all are the same.
    void render(const Vec3& position, const fx16* heights, s32 count, fx32 left, bool flat);
    void create();
    bool prepareTextures();
    static void loadTextures();

    static const u16 textureFiles[PART_COUNT];
};
CHECK_SIZEOF(BumpFloorRenderer, 0x30);

// The place where a player hit the floor from below: it goes up once and comes back.
class FloorBump {
public:
    typedef void (FloorBump::*StateFunction)();

    StateFunction updateFunction;
    fx32 x;                                 // from the floor's position
    fx32 velocity;
    fx32 height;
    s8 playerID;                            // who hit it, or -1

    bool start(fx32 x, s8 playerID);        // false while it is still moving
    void update();
    void create(fx32 x);
    void beginMove();
    void beginIdle();
    void moveState();
    void idleState();

    bool isIdle() const { return updateFunction == &FloorBump::idleState; }
};
CHECK_SIZEOF(FloorBump, 0x18);

// A floor that bends upward where a player hits it from below. That throws off who stands there. Object 0xBC.
class BumpFloor : public StageEntity {
public:
    enum Setting { SETTING_WIDTH = 0xF };   // in tiles, less 1

    enum {
        BUMP_COUNT = 1,
        BUMP_HEIGHTS = 8,                   // so wide is a bump
        HEIGHTS_PER_TILE = 4,
        HEIGHT_COUNT = 16 * HEIGHTS_PER_TILE + 1
    };

    CollisionMgr::PointSensor topSensor;    // where the bump is, for the coins and blocks above
    BumpFloorRenderer renderer;
    Collider collider;
    FloorBump bumps[BUMP_COUNT];
    fx16 heights[HEIGHT_COUNT];
    fx32 left;
    u8 heightCount;

    BumpFloor() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~BumpFloor();
    virtual bool updateMain();

    void updateHeights();
    void checkActors();                     // who hits it and who is on it

    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::PointSensor defaultTopSensor;
    static const ActorProfile profile;

private:
    bool isFlat() const;
    void raise(s32 index, u32 count, s16 angle, fx32 height);
    void startBump(const CollisionMgr& manager);
    void throwOff(StageActor& actor);
};
CHECK_SIZEOF(BumpFloor, 0x540);
