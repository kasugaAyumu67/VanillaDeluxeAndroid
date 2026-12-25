#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"

// Rocks from the volcano in the background: small ones fly up from its crater as sprites, and when all of them are out
// of sight others fall down where the player is. Object 0x79.
class VolcanoEruption : public StageEntity {
public:
    enum { ROCK_COUNT = 10 };

    typedef bool (VolcanoEruption::*StateFunction)();

    Model rockModel;
    StateFunction updateFunction;
    ActiveCollider rockColliders[ROCK_COUNT];
    Vec2 rockPositions[ROCK_COUNT];
    Vec2 rockVelocities[ROCK_COUNT];
    Vec2 rockScales[ROCK_COUNT];
    Vec3s rockRotations[ROCK_COUNT];
    u16 bigRocks;                           // a bit for each rock, as in the next ones
    u16 activeRocks;
    u16 hiddenRocks;                        // out of sight, or not there any more
    u16 destroyedRocks;                     // something else has hit them
    u16 skippedRocks;                       // they would have come down behind the flagpole
    u8 rockSpawnCooldown;
    u8 rockSet;                             // of eruptionVelocitySets; when they fall, how many are still to come
    u8 fallSpreadSet;                       // of fallOffsets
    u8 fallScalesSet;                       // of eruptionScaleSets
    u8 fastBigRocksCount;                   // how many big ones may still have the highest speed
    s8 closestPlayerID;
    u8 rockDrawPriority[ROCK_COUNT];        // OAM::Flags
    u8 rockDrawPrioTimer[ROCK_COUNT];
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~VolcanoEruption() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onBlockHit();
    virtual void onStageBeaten(Player& player);

    s32 getRockSlot(ActiveCollider& collider) const;        // -1: none
    s32 getFreeRockSlot() const;
    void spawnBrokenRock(s32 rockID);
    void spawnFallingRock(s32 rockID);
    void spawnEruptingRock(s32 rockID);

    bool updateState();
    bool switchState(StateFunction function);
    bool eruptState();
    bool waitState();
    bool rocksFallingState();

    static VolcanoEruption* erupt(const Vec3& position, u8 viewID);     // at the crater, as BG_TILES is scrolled
    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::PointSensor bottomSensorSmall;
    static const fx32 fallVelocitiesY[3];
    static const CollisionMgr::LineSensorH bottomSensorBig;
    static const fx16 eruptionVelocitiesX[ROCK_COUNT];
    static const AcConfig acConfig;
    static const u8 eruptionVelocitySets[3][ROCK_COUNT];
    static const u8 eruptionScaleSets[10][ROCK_COUNT];      // whether a falling rock is a big one
    static const u16 fallOffsetFactors[6][ROCK_COUNT];      // pixels from the left edge of the screen
    static const ActorProfile profile;
    static GXOamAttr rockPicture[];

private:
    bool allRocksHidden() const { return activeRocks != 0 && hiddenRocks == 0xFFFF; }
    void removeRock(s32 rockID);
};
CHECK_SIZEOF(VolcanoEruption, 0xD74);
