#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity3D.hpp"
#include "Math/Vec.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"

// The eels: object 0x4B is an Unagi, which swims along or waits in a hole in the wall and bites. Object 0x4C, BigMoray,
// is the Mega Unagi that chases the players and breaks through blocks; nothing hurts it.
class Moray : public StageEntity3DAnm {
public:
    typedef bool (Moray::*StateFunction)();

    enum { OBJECT_BIG = 0x4C };

    enum Setting {
        SETTING_TYPE = 0xF,                 // of the small one: MorayType
        SETTING_LEFTWARDS_SHIFT = 4,
        SETTING_ZONE_ID_SHIFT = 8,          // eight bits
        SETTING_HAS_ZONE_SHIFT = 16,        // the small one then swims back and forth instead
        SETTING_SLOW_SHIFT = 20
    };

    enum MorayType {
        TYPE_SWIMS,
        TYPE_BITES,
        TYPE_BIG
    };

    struct Corners {                        // y of a trapezoid's
        fx32 leftTop;
        fx32 leftBottom;
        fx32 rightTop;
        fx32 rightBottom;
    };

    // Only for the big one, up to hitbox. The numbers are those of the model's nodes: head_01 and so on.
    CollisionMgr::LineSensorV sideSensor;   // breaks the blocks
    ActiveCollider head1Collider;
    ActiveCollider head2Collider;
    ActiveCollider head3Collider;
    ActiveCollider mouth1Collider;
    ActiveCollider mouth2Collider;
    ActiveCollider mouth3Collider;
    ActiveCollider neckCollider;            // from the neck to fin_01
    ActiveCollider body1Collider;           // from fin_01 to fin_02
    ActiveCollider body2Collider;
    ActiveCollider body3Collider;
    ActiveCollider body4Collider;
    u8 unkC5C[0x10];
    FxRect hitbox;                          // of activeCollider
    FxRect head1Box;
    FxRect head2Box;
    FxRect head3Box;
    FxRect mouth1Box;
    FxRect mouth2Box;
    FxRect mouth3Box;
    u8 unkCDC[0x10];
    FxRect segmentBox;                      // what setSegment() finds
    Player* closestPlayer;
    StateFunction updateFunction;
    Corners segmentCorners;
    Vec3 unkD18;
    Vec3 head1Position;                     // of the nodes in the stage, as it was last drawn
    Vec3 head2Position;
    Vec3 head3Position;
    Vec3 smallHeadPosition;                 // of the small one
    Vec3 mouth1Position;
    Vec3 mouth2Position;
    Vec3 mouth3Position;
    Vec3 fin1Position;
    Vec3 fin2Position;
    Vec3 fin3Position;
    Vec3 fin4Position;
    Vec3 fin5Position;
    Vec3 neckPosition;
    fx32 baseHalfWidth;                     // of the hitbox
    fx32 startX;
    fx32 hitboxShift;                       // how the hitbox moves and gets wider as it turns, by the angle
    fx32 hitboxWidening;
    s32 unkE08;
    fx32 lastSoundFrame;
    u32 isOutsideCamera;
    u32 isSlow;
    u32 isInvincible;
    s32 type;                               // MorayType
    u16 unkE20;
    u16 waitTimer;                          // until it bites again
    u8 hasZone;                             // it turns around, or waits for somebody in the zone
    u8 zoneID;
    u8 unkE26;
    s8 updateStep;

    Moray();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Moray();
    virtual bool updateMain();
    virtual bool skipRender();
    virtual bool updateDefeated();
    virtual void onBlockHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);
    virtual void preRender3D();
    virtual void postRender3D();

    bool biteState();
    bool lurkState();                       // in its hole
    bool chaseState();                      // the big one's
    bool waitState();                       // until a player is in its zone
    bool swimState();
    bool switchState(StateFunction function);
    bool updateState();

    void playSwimSound();
    bool isPlayerInStartZone(Player* player, u8 zoneID);
    bool restartAfterZone();                // back to where it came from once it is out of its zone
    void turnAtEdge(s32 playerID);
    bool isBehindEdge(s32 playerID);        // out of the camera on the side it swims to
    void placeColliders();
    // The part of the body between two nodes: how far it reaches above and below each.
    void setSegment(const Vec3& front, const Vec3& back, fx32 aboveFront, fx32 belowFront, fx32 aboveBack,
                    fx32 belowBack);
    void updateHitbox();
    void bumpPlayer();
    void knockOut();

    inline void initHeadCollider(ActiveCollider& collider, FxRect& box, fx32 radius);
    inline void initBodyCollider(ActiveCollider& collider);
    inline void placeHead(ActiveCollider& collider, FxRect& box, const Vec3& node);
    inline void placeBody(ActiveCollider& collider);

    static bool loadResources();
    static Object* construct();

    // By direction.
    static const s16 rotationsY[2];
    static const fx32 startOffsetsX[2];
    static const fx32 sensorsX[2];
    static const fx32 hitboxOffsetsX[2];
    static const fx32 defeatVelocitiesX[2];
    static const fx32 farSpeeds[2];             // of the big one while the player is far away
    static const fx32 slowFarSpeeds[2];
    static const fx32 nearSpeeds[2];            // when it has reached the player
    static const fx32 slowNearSpeeds[2];
    static const fx32 chaseSpeeds[2];
    static const fx32 slowChaseSpeeds[2];
    static const fx32 swimSpeeds[2];
    static const fx32 bigStartOffsetsX[2];
    static const fx32 bumpVelocitiesX[2];
    static const AcConfig acConfig;
    static const AcConfig partAcConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(Moray, 0xE28);

class BigMoray : public Moray {
public:
    virtual ~BigMoray() {}

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(BigMoray, 0xE28);

inline bool isSet(const Moray::StateFunction& function) { return *(const u32*)&function != 0; }
