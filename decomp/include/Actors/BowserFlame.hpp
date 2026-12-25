#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Object 0x4E: a flame that Bowser breathes.
class BowserFlame : public StageEntity {
public:
    enum ObjectID { BOWSER_FLAME_ID = 0x4E };

    enum Type {
        STRAIGHT,                       // to the left
        SLOWS_DOWN,                     // then it goes after the player
        SPREADS,                        // around the player first, then after it: the giant Bowser's come in threes
        AT_AN_ANGLE,                    // one of a burst
        TYPE_COUNT
    };

    enum Setting {
        SETTING_TYPE = 0xF,             // Type
        SETTING_ANGLE_SHIFT = 4,        // AT_AN_ANGLE: the way it goes
        SETTING_HEIGHT_SHIFT = 8,       // SPREADS: index of spreadHeights
        SETTING_SHORT_SHIFT = 12,       // SLOWS_DOWN: when set, it goes after the player earlier
        SETTING_KIND_SHIFT = 28         // STRAIGHT: Bowser::Kind that breathes it
    };

    enum HitResult {
        HIT_NOTHING,
        HIT_PLAYER,                     // or something that puts it out
        HIT_BELOW_VIEW                  // the player, where nobody sees it
    };

    typedef bool (BowserFlame::*StateFunction)(bool switching);     // true from switchState(); no state asks

    struct ParticlePair {
        u32 first;
        u32 second;
    };

    Model model;
    AnimationCtrl textureAnimation;
    StateFunction state;
    s8 updateStep;                      // -1: the state ends
    u32 emitterIDs[2];
    u32 particleIDs[2];
    Vec2 target;                        // where a flame that spreads goes at first
    Vec2 targetStep;                    // how target moves with each turn
    fx32 speed;
    s16 turnTimer;                      // counts to 32: then it aims again
    s16 targetAngle;
    s16 turnFrames;                     // how much longer it turns
    s16 angle;                          // that it goes in
    s16 lifeTime;                       // frames
    s8 polygonNumber;                   // so that flames don't hide each other's transparent parts

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~BowserFlame() {}
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onStageBeaten(Player& player);

    static bool loadGiantResources();   // the blue flames too
    static bool loadResources();
    static Object* construct();

    bool isOutOfView();
    void aimAtAngle();                  // these four set which way it goes, by type
    void aimAroundPlayer();
    void aimSlowing();
    void aimStraight();
    void setBurstParticles();
    void setSpreadParticles();
    void setSlowParticles();
    void setStraightParticles();        // by kind
    bool beginState();
    s16 getAngleTo(const Vec2& place);

    bool spreadState(bool switching);
    bool slowState(bool switching);
    bool angleState(bool switching);
    bool straightState(bool switching);

    s32 checkPlayerHit();               // HitResult
    bool updateState();
    bool switchState(StateFunction next, bool switching);

    static const fx32 spreadHeights[2]; // from the player
    static const fx32 velocities[2];    // by direction
    static const u32 modelFiles[TYPE_COUNT];
    static const u32 animationFiles[TYPE_COUNT];
    static const ParticlePair straightParticles[3];     // by Bowser::Kind
    static const AcConfig acConfig;
    static const ActorProfile profile;
    static s8 lastPolygonNumber;

private:
    void setVelocity(fx32 length);
    void vanish();
    void aimAt(const Vec2& place);
    void turnToTarget(fx32 length);
    void aimAtPlayer();
    bool isAimTime();
    bool isLifeOver();
};
CHECK_SIZEOF(BowserFlame, 0x4F4);

inline bool isSet(const BowserFlame::StateFunction& function) { return *(const u32*)&function != 0; }
