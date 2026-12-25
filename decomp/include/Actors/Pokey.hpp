#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"

// Pokey: object 0x62. Its parts are numbered from the head down, so what lies on part n are the parts before it. Each hit takes
// the one that was hit out; without its head it falls apart.
class Pokey : public StageEntity {
public:
    typedef bool (Pokey::*StateFunction)(void* arg);

    enum { PART_COUNT = 9 };

    enum Setting { SETTING_HEIGHT = 7 };        // two less than it has parts

    Model bodyPartModels[PART_COUNT];
    Vec3 bodyPartPositions[PART_COUNT];         // from its own position
    ActiveCollider bodyPartColliders[PART_COUNT];
    StateFunction updateFunction;
    StateFunction lastUpdateFunction;
    AcConfig currentAcConfig;
    u16 removedBodyParts;                       // a bit for each, as the next three
    u16 hiddenBodyParts;                        // out of the picture, too
    u16 fallingBodyParts;
    u16 activeBodyParts;                        // all that it began with
    bool groundHit;                             // it stood on the ground in the last frame
    u8 initialHeight;
    s8 updateStep;                              // -1: the state ends
    s8 bodyPartHitSlot;
    Vec2 bodyPartVelocities[PART_COUNT];
    fx32 bodyPartPositionsY[PART_COUNT];        // in the stage, where they fall to
    bool bodyPartsDestroyed[PART_COUNT];
    u8 bodyPartWiggleTimers[PART_COUNT];
    s16 bodyPartRotations[PART_COUNT];

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Pokey() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void updateFireballWiggle();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onSpinDrillHit();
    virtual void onBlueShellHit();

    bool isBodyPartInactive(u32 slot) const;
    void destroyBodyPart(ActiveCollider& collider);
    s32 getBodyPartSlot(ActiveCollider& collider) const;        // -1 for none
    void damaged();
    void explodeMega();
    void explode();

    // Inline.
    bool isRemoved(s32 slot) const { return removedBodyParts & 1 << slot; }
    void turnAround();
    void turnAwayFrom(fx32 overlap);            // what it touched
    void loseBodyPart();                        // with the points and the sound for it
    void scatterBodyParts();
    bool updateScattered();

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool mainState(void* arg);

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);
    static bool loadResources();
    static Object* construct();

    static const s16 rotationsY[2];                         // by direction
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const fx16 heightVelocitiesX[PART_COUNT][2];     // by the number of parts, then by direction
    static const fx32 hitVelocities[PART_COUNT][2];         // x and y of each part when it falls apart
    static const ActorProfile profile;
};
CHECK_SIZEOF(Pokey, 0x10B0);

inline bool isSet(const Pokey::StateFunction& function) { return *(const u32*)&function != 0; }
