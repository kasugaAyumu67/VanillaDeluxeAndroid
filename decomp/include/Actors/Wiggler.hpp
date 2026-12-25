#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"

// A Wiggler: object 0x6F. Only the head moves by itself; the body goes where the head has been. A hit makes it angry:
// it gets red and fast.
class Wiggler : public StageEntity {
public:
    typedef bool (Wiggler::*StateFunction)();

    enum Setting {
        SETTING_BIG = 1,                        // twice as large
        SETTING_WIDE_ACTIVE = 0x10000000        // it stays there from much farther away
    };

    enum Mood { CALM, ANGRY };

    enum {
        PART_COUNT = 5,                         // the head and four of the body
        ALL_PARTS = (1 << PART_COUNT) - 1,
        HISTORY_FRAMES = 120,
        ROTATION_Z_FRAMES = 31,
        ANIMATION_FRAMES = 16
    };

    u32 emitterID;                              // of the steam
    fx32 animationSpeed;
    u8 animationIndex;                          // the newest place in the histories
    u8 rotationZIndex;
    u8 heightIndex;
    u8 timer;
    u8 turnTimer;                               // how long it still walks away from the player
    bool isOnGround;
    u8 mood;                                    // Mood
    u8 hiddenParts;                             // bits
    bool wigglesUpDown;                         // after a stomp: only the height changes
    s8 updateStep;
    StateFunction updateFunction;
    AcConfig partAcConfig;
    CollisionMgr bodyCollisionMgr;
    CollisionMgr::LineSensorH bodySensor;       // as long as the body is
    Vec3 positionHistory[HISTORY_FRAMES];       // of the head
    fx32 heightHistory[HISTORY_FRAMES];         // the same while it is in the air on its back
    s16 rotationYHistory[HISTORY_FRAMES];
    s16 rotationZHistory[ROTATION_Z_FRAMES];
    ModelAnm models[PART_COUNT];
    Animation colorAnimations[PART_COUNT];      // the frame: how red it is
    Vec3 partPositions[PART_COUNT];
    s16 partRotationsY[PART_COUNT];
    s16 partRotationsZ[PART_COUNT];
    ActiveCollider colliders[PART_COUNT];
    fx32 frameHistory[ANIMATION_FRAMES];
    u32 animationHistory[ANIMATION_FRAMES];
    u8 historyIndices[PART_COUNT];              // where each part is in positionHistory

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Wiggler() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual bool updateDefeated();
    virtual bool updateDefeatedMega();
    virtual void updateAnimation();
    virtual void updateFireballWiggle();
    virtual void onBlockHit();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onGroundPound();
    virtual void entityCollision(ActiveCollider& self, StageActor& actor);
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg);
    virtual void defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY);

    void updateParts();
    void advanceHistory();
    void moveFlippedParts();                    // one after the other as high as the head was
    void moveParts();
    void updatePartAnimations();
    void updatePartRotationsZ();

    bool turnState();
    bool angerState();
    bool backState();                           // lies on its back, then turns over
    bool flipState();
    bool walkState();
    bool updateState();
    bool switchState(StateFunction function);

    bool isInState(StateFunction function) const { return updateFunction == function; }
    inline void turnRed();
    inline void startWiggle(u16 frames);
    inline void updateGround();
    inline void speedUp();
    inline void placeCollider(s32 part, u32 bigShift);

    static bool loadResources();
    static Object* construct();

    static const s16 turnSpeeds[2];             // these three by direction
    static const s16 rotationsY[2];
    static const s16 walkSpeeds[2][2];          // by mood first
    static const fx32 middleHeights[2];         // what a part turns around; by size
    static const CollisionMgr::PointSensor bottomSensor;
    static const CollisionMgr::LineSensorH initialBodySensor;
    static const u32 modelFiles[PART_COUNT];
    static const u32 animationFiles[PART_COUNT];
    static const u32 colorAnimationFiles[PART_COUNT];
    static const CollisionMgr::PointSensor sideSensors[2];      // by size
    static const AcConfig acConfig;
    static const s32 partDelays[2][PART_COUNT]; // frames behind the head, by mood
    static const FxRect partBoxes[PART_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(Wiggler, 0x17C8);

inline bool isSet(const Wiggler::StateFunction& function) { return *(const u32*)&function != 0; }
