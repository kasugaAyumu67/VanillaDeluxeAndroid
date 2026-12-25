#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"

// Splunkin, a walking pumpkin: object 0x7F. The first stomp cracks it and makes it faster, the second one ends it.
class Splunkin : public StageEntity {
public:
    typedef bool (Splunkin::*StateFunction)(void* arg);

    ModelAnm bodyModel;
    Animation crackPattern;
    u32 unk4BC;
    StateFunction updateFunction;
    s8 updateStep;
    u8 health;
    s8 crackingTimer;
    fx32 crackingScale;                     // it wobbles after the first stomp, less and less
    fx32 crackingFactor;
    fx32 walkSpeed;                         // of its animation

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Splunkin() {}
    virtual bool updateMain();
    virtual void onStomped();
    virtual bool playerCollision(ActiveCollider& self, ActiveCollider& other);
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateCrackingFactor();
    void updateCracking();
    void setCrackingScale();
    void animateCracking();
    inline void resetScale();
    inline void lookTo(u8 newDirection);    // and walk there

    bool turnState(void* arg);
    bool walkState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }

    static void setMaterialPalette(Model& model, u32 material, u32 palette);
    static bool loadResources();
    static Object* construct();

    static const u16 paletteOffsets[2];             // whole, cracked
    static const s16 turnRotationSteps[2];          // by direction
    static const s16 turnRotations[2];
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static u16 paletteBase;
};
CHECK_SIZEOF(Splunkin, 0x4D8);

inline bool isSet(const Splunkin::StateFunction& function) { return *(const u32*)&function != 0; }
