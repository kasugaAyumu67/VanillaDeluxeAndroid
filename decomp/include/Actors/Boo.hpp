#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Nitro/Gx.hpp"

// Boo, a sprite: object 0x29. It chases a player who looks away and stops when they look at it.
// BalloonBoo below shares all its code.
class Boo : public StageEntity3DAnm {
public:
    typedef bool (Boo::*StateFunction)();

    enum Setting {
        SETTING_SPEED = 0xF,                // SpeedType, only the first two
        SETTING_CHASER_SHIFT = 4,           // of BalloonBoo: not 0 for the small one that doesn't inflate
        SETTING_CHASER_MASK = 0xF,
        SETTING_ZONE_SHIFT = 8,             // the zone it stays in,
        SETTING_IN_ZONE_SHIFT = 16,         // if this isn't 0
        SETTING_IN_ZONE_MASK = 0xF
    };

    enum Type {
        TYPE_BOO,
        TYPE_BALLOON,                       // inflates while the player looks at it
        TYPE_EVENT_BALLOON,                 // lets the air out when its event comes, then inflates again
        TYPE_CHASER_BALLOON                 // always the same size
    };

    enum SpeedType {
        SPEED_SLOW,
        SPEED_FAST,
        SPEED_BALLOON,
        SPEED_BALLOON_FAR,                  // it isn't in the player's view
        SPEED_CHASER_BALLOON,
        SPEED_COUNT
    };

    enum BooAnimation { BOO_CHASES, BOO_TURNS, BOO_SHY };
    enum BalloonAnimation { BALLOON_DEFLATES, BALLOON_INFLATES, BALLOON_WAITS };

    enum { PICTURE_COUNT = 7 };

    AnimationCtrl faceAnimation;
    FxRect hitbox;
    Vec3 rootPosition;                      // of the model, from its position
    Vec3 spawnPositionCentered;             // both: nothing reads them
    Vec3 tailPosition;
    Vec3 mouthPosition;
    Vec3 spawnPosition;
    const StateFunction* updateFunction;
    fx32 spawnY;                            // nothing reads it
    fx32 balloonScale;
    fx32 bobOffsetY;
    u32 inflateSoundTimer;
    u32 unk55C;
    u32 type;                               // Type
    u32 isBalloon;
    u32 speedType;                          // SpeedType
    u32 isChaser;                           // of a balloon: SETTING_CHASER
    u32 staysInZone;
    u32 deflateEmitterLeft;
    u32 deflateEmitterRight;
    u32 inflateSmallEmitterRight;
    u32 inflateLargeEmitterRight;
    u32 inflateSmallEmitterLeft;
    u32 inflateLargeEmitterLeft;
    u32 unk58C;
    u32 unk590;
    s16 bobAngle;
    u16 unk596;
    u16 booAnimation;                       // BooAnimation
    u16 chaseSoundTimer;
    u16 animationFrame;
    u16 picture;                            // index in pictures
    u16 animationTimer;
    u16 turning;
    u16 stopped;                            // by the music's beat, for good
    u16 turnTimer;                          // until its turn shows
    u16 shyTimer;                           // it waits a moment after the player looked away
    u8 stackIndex;                          // the next one of eight: they don't all go to the same height
    u8 balloonAnimation;                    // BalloonAnimation
    u8 zoneID;
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onRender();
#ifdef NSMB_PC
    bool drawModel(const Vec3& place);
#endif
    virtual bool onPrepareResources();
    virtual ~Boo() {}
    virtual bool updateMain();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool destroyViewLeft();                 // true when it is gone

    bool eventInflateState();
    bool eventDeflateState();
    bool mainState();
    void updateState();
    bool switchState(const StateFunction& function);
    bool isInState(const StateFunction& function) const { return updateFunction == &function; }

    inline void setScale(fx32 size);
    inline void setHitboxSize(fx32 halfSize);       // for scale 1

    void updateZoneLimited();
    void updateStandard();
    void updateAnimations(BalloonAnimation change);
    bool updateChase();                     // true when the player looks at it
    void updateInflateSound();
    void updateChaseSound();
    void updateDeflateParticles();
    void updateInflateParticles();
    bool updateZoneLimit();                 // true when it had left its zone
    bool checkPlayerInZone(Player* player);
    bool updateTurnRotation();              // true once it has turned around
    bool hasLeftCamera();
    void updateMusicEvents();
    void updateSpriteAnimation();

    static bool loadResources();
    static Object* construct();

    static const s16 rotationYStep[2];              // by direction
    static const s16 balloonRotationY[2];
    static const s16 balloonRotationYStep[2];
    static const s16 rotationY[2];
    static const u16 waveFrameIDs[4];
    static const u16 turnFrameIDs[2][4];
    static const AcConfig acConfig;
    static const fx32 stackOffsets[8];
    static const fx32 chaseVelocitiesY[SPEED_COUNT][2];     // the fastest: up and down, right and left
    static const fx32 chaseAccelerationsX[SPEED_COUNT][2];
    static const fx32 balloonChaseAccelerationsX[SPEED_COUNT][2];   // while it also moves up or down
    static const fx32 chaseVelocitiesX[SPEED_COUNT][2];
    static const fx32 balloonChaseVelocitiesX[SPEED_COUNT][2];
    static const fx32 chaseAccelerationsY[SPEED_COUNT][2];

    static const StateFunction eventInflateFunction;
    static const StateFunction mainFunction;
    static const StateFunction eventDeflateFunction;
    static const ActorProfile profile;
    static GXOamAttr* const pictures[PICTURE_COUNT];
};
CHECK_SIZEOF(Boo, 0x5B0);

// A Boo that fills itself with air, a model: object 0x2A.
class BalloonBoo : public Boo {
public:
    virtual ~BalloonBoo();

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BalloonBoo, 0x5B0);
