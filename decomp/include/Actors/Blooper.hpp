#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// A Blooper, alone or with four babies behind it. The babies are only bodies of this actor that go where it has been.
class Blooper : public StageEntity {
public:
    typedef bool (Blooper::*StateFunction)(void* arg);      // what switchState() got, else NULL; nothing uses it

    enum ObjectID {
        BLOOPER = 0x8F,
        NANNY = 0x90,
        SCATTERING_NANNY = 0x91             // babies join it one by one until it lets go of all of them as BabyBloopers
    };

    enum Setting {
        SETTING_FOLLOWS_PLAYER = 1          // it goes the way the player looks, not to the player
    };

    enum {
        BODY_COUNT = 5,                     // its own is the first one
        HISTORY_LENGTH = 48,
        BABY_DELAY = 8                      // how many frames each one is behind the next
    };

    ModelAnm models[BODY_COUNT];
    StateFunction updateFunction;
    AcConfig acConfig;
    ActiveCollider colliders[BODY_COUNT];   // sharedData: which body it is
    Vec3 scatterPosition;
    // What it did in the last frames, each around in a circle.
    Vec3 positionHistory[HISTORY_LENGTH];
    fx32 frameHistory[HISTORY_LENGTH];
    u32 animationHistory[HISTORY_LENGTH];
    s16 rotationHistory[HISTORY_LENGTH];    // only set at the start; nothing reads it
    Vec3 bodyPositions[BODY_COUNT];
    fx32 bodyFrames[BODY_COUNT];
    u32 bodyAnimations[BODY_COUNT];
    u8 positionIndices[BODY_COUNT];         // where each body is in the histories
    u8 animationIndices[BODY_COUNT];
    u8 rotationIndices[BODY_COUNT];
    fx32 appearScale;
    u8 babyTimer;                           // until the next one joins it
    s8 updateStep;                          // -1: the state ends
    u8 bodyCount;
    u8 sinkTimer;                           // before it can swim up again
    u32 onGround;
    u8 groundTimer;
    u8 swimCount;
    u8 scatterTimer;                        // it stands still and shivers before the babies go
    u8 destroyedBodies;                     // a bit for each
    u8 hitBody;                             // the one that was hit last
    u8 goneBabies;                          // a bit for each that was destroyed or has scattered
    u8 babiesToScatter;

    Blooper() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Blooper() {}
    virtual bool updateMain();
    virtual bool updateDefeated();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onMegaKicked();
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY);
    virtual void approachVelocityY();       // velocity.y towards targetVelocity.y, up or down

    void updateBodies();
    void moveBodies();
    void advanceIndices();
    void initBodies();
    void initColliders();

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool swimState(void* arg);              // up
    bool sinkState(void* arg);
    bool appearState(void* arg);            // when its event comes

    static void activeCallback(ActiveCollider& self, ActiveCollider& other);

    static bool loadResources();
    static Object* constructScatteringNanny();
    static Object* constructNanny();
    static Object* construct();

    static const CollisionMgr::PointSensor topSensor;
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::PointSensor sideSensor;
    static const fx32 halfHeights[BODY_COUNT];
    static const fx32 halfWidths[BODY_COUNT];
    static const AcConfig defaultAcConfig;
    static const ActorProfile nannyProfile;
    static const ActorProfile scatteringNannyProfile;
    static const ActorProfile profile;

private:
    bool isGone(u32 body) const { return (destroyedBodies & 1 << body) != 0; }
    void setTargetVelocity(fx32 x, fx32 y);
    void setBodyConfig(u32 body);
    void linkCollider(u32 body);
    u8 useAllBodies();                      // the babies' places are kept up before they are there; the count until now
    void unlinkColliders();
    void addBaby();
    void leaveBabies();
    void scatterBabies();
    bool destroyHitBaby();                  // false when it was hit itself
};
CHECK_SIZEOF(Blooper, 0x105C);

inline bool isSet(const Blooper::StateFunction& function) { return *(const u32*)&function != 0; }
