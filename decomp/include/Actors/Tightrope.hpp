#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Graphics/TightropeStrip.hpp"
#include "Math/SpringFunction.hpp"
#include "Physics/Platform.hpp"

// A tightrope: object 0xE8. It bends where the players stand on it, and they jump higher from its middle.
class Tightrope : public StageEntity {
public:
    enum Setting {
        SETTING_RISE_SHIFT = 24,            // of the right end, in tiles, 4 bits with a sign
        SETTING_WIDTH_SHIFT = 28            // in tiles; 0 is as 16
    };

    enum Point {
        POINT_START,
        POINT_BEND_1,                       // where the left player stands, or the only one
        POINT_BEND_2,
        POINT_END,
        POINT_COUNT
    };

    DeformingPlatform platform;
    TightropeStrip strip;
    SpringFunction springs[2];              // of each player; without one the rope swings back
    Model endModel;
    RotatingPlatform endPlatforms[2];
    Vec2 points[POINT_COUNT];               // from the left end; y of the bends is from the straight line
    fx32 halfWidth;
    u8 playersOnIt;                         // a bit for each

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Tightrope() {}
    virtual bool updateMain();

    Vec2 getBendPoint(bool second) const;   // from the left end

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

private:
    fx32 getTargetY(s32 index, s32 playerCount) const;
    void updatePlayerOnIt(s32 index, s32 playerCount, Player& player);
    void updateStrip();
};
CHECK_SIZEOF(Tightrope, 0x7B4);
