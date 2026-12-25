#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// What a Skeeter drops, object 0x7A: it sinks and bursts on what it touches.
class SkeeterBomb : public StageEntity {
public:
    typedef bool (SkeeterBomb::*StateFunction)(void* arg);

    enum { SKEETER_BOMB = 0x7A };

    enum SinkStage {
        ABOVE_WATER,
        IN_WATER,
        MADE_BUBBLES                        // some way below the surface
    };

    ModelAnm model;
    Animation pattern;
    StateFunction updateFunction;
    fx32 surfaceY;                          // of the water; nothing reads it
    s16 updateStep;                         // -1: the state ends
    s16 unk4CA;
    u8 unk4CC;
    s8 sinkStage;                           // SinkStage
    s8 onScreen;                            // bool

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool preRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SkeeterBomb() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onBlockHit();
    virtual void onStomped();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);

    void burst();
    void slowDown();                        // to the speed it sinks with

    bool fallState(void* arg);
    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const CollisionMgr::LineSensorH bottomSensor;
    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SkeeterBomb, 0x4D0);

inline bool isSet(const SkeeterBomb::StateFunction& function) { return *(const u32*)&function != 0; }
