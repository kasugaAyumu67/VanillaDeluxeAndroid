#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Graphics/Model.hpp"

// Fire Snake: objects 0x2E and 0x6A, two that do the same. It jumps towards the player, and four flames follow its way.
class FireSnake : public StageEntity {
public:
    typedef bool (FireSnake::*StateFunction)(void* arg);

    enum { TAIL_COUNT = 4 };
    enum { TRAIL_LENGTH = 64, TAIL_DELAY = 8 };             // each flame is so many frames behind the one before it

    Model model;
    Model flameModel;
    Animation headAnimation;
    Animation flameAnimation;
    StateFunction updateFunction;
    ActiveCollider tailColliders[TAIL_COUNT];
    Vec2 tailPositions[TAIL_COUNT];
    Vec2 trail[TRAIL_LENGTH];               // where it was
    s8 updateStep;                          // -1: the state ends
    u8 waitTimer;
    u8 trailIndex;                          // where the next place goes, counts up
    u8 frame;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~FireSnake() {}
    virtual bool updateMain();
    virtual void onMegaWalkShockwave();
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY);

    void turnToPlayer();
    void renderTail();
    void removeTail();                      // it touches nothing any more
    void clearTailCollisions();
    void updateTail();
    void unlinkTail();
    void createTail();
    void fillTrail();                       // it was always here

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool defeatedState(void* arg);
    bool waitState(void* arg);
    bool jumpState(void* arg);

    static bool loadResources();
    static Object* construct();
    static Object* constructOther();        // object 0x6A

    static const s16 jumpVelocitiesX[2];                    // by direction
    static const fx32 jumpVelocitiesY[2];                   // one of them by chance
    static const CollisionMgr::PointSensor bottomSensor;
    static const AcConfig tailAcConfig;
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static const ActorProfile otherProfile;
};
CHECK_SIZEOF(FireSnake, 0xB50);

inline bool isSet(const FireSnake::StateFunction& function) { return *(const u32*)&function != 0; }
