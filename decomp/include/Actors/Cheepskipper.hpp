#pragma once

#include "Actors/BossFlash.hpp"
#include "Actors/CheepskipperChild.hpp"
#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// The boss of world 3's castle, object 0x87. It swims to and fro below the bridge and jumps up through it. Three little ones
// swim along, and they all take turns to jump.
class Cheepskipper : public StageEntity {
public:
    typedef bool (Cheepskipper::*StateFunction)(void* arg);

    enum { CHILD_COUNT = 3 };

    enum Jumper {                           // whose turn it is: the little ones by their number, or
        JUMPER_BOSS = CHILD_COUNT,
        JUMPER_COUNT
    };

    enum Animation {
        ANIMATION_DAMAGE,
        ANIMATION_DEATH_1,
        ANIMATION_DEATH_2,
        ANIMATION_SWIM,
        ANIMATION_JUMP
    };

    enum Move {                             // what the animation is for
        MOVE_SWIMS,
        MOVE_JUMPS,
        MOVE_HURT
    };

    enum Damage {
        DAMAGE_FIREBALL = 10,
        DAMAGE_STOMP = 30,
        DAMAGE_GROUND_POUND = 60,
        DAMAGE_MAX = 90,                    // that is its end
        DAMAGE_STAGE = 30                   // it gets faster each time it has taken that much
    };

    enum DefeatStep {
        DEFEAT_HURT,
        DEFEAT_TWITCHES,
        DEFEAT_FALLS,
        DEFEAT_GONE,                        // the key is there
        DEFEAT_4
    };

    enum Submerged {                        // while it falls into the water, beaten
        ABOVE_SURFACE,
        AT_SURFACE,
        BELOW_SURFACE
    };

    ModelAnm model;
    AnimationCtrl patternAnimation;         // its face
    Vec3 spawnPosition;                     // where the little ones come from
    Vec3 bodyPosition;                      // of a node, when it was drawn last
    fx32 roomLeft;                          // the picture's edges when the fight began
    fx32 roomRight;
    Base* children[CHILD_COUNT];
    u32 childGUIDs[CHILD_COUNT];
    u32 burnEmitterIDs[2];
    fx32 lastSwimVelocity;                  // nothing reads it
    FxRect hitbox;
    s32 bumpCooldown;                       // after a player in a shell ran into it
    s32 spawnTimer;                         // until the next little one comes
    s32 jumpTimer;                          // until the next one jumps
    StateFunction updateFunction;
    s16 updateStep;                         // -1: the state ends
    s16 defeatStep;                         // DefeatStep
    s16 blinkTimer;                         // nothing hurts it until then
    u16 damage;
    u8 flashStep;                           // BossFlash::Step
    u8 unk541;
    u8 flashTimer;
    u8 unk543;
    u8 flashCount;
    u8 fogDensity;
    u32 fogTable[BossFlash::TABLE_WORDS];
    u8 unk568;
    u8 jumping[JUMPER_COUNT];               // bool
    u8 jumpOrder[JUMPER_COUNT];             // Jumper
    u8 childSpawned[JUMPER_COUNT];          // bool; the last one isn't used
    u8 turn;                                // of jumpOrder
    u8 whiteFlag;
    u8 unk577;
    u8 unk578;
    u8 submerged;                           // jumping: bool, it has yet to come down; beaten: Submerged
    u8 spawnPhase;                          // 0: no little ones come; counts up with each
    u8 move;                                // Move
    u8 lastMove;
    u8 bumped;                              // bool: Mega Mario stopped it, it falls through everything
    u8 squashed;                            // bool
    u8 squashTimer;
    Vec3 squash;                            // times its scale
    u8 burning;                             // bool
    s32 burnTimer;
    s32 burnDelay;                          // more the higher it is

    Cheepskipper() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~Cheepskipper() {}
    virtual bool updateMain();
    virtual void onFireballHit();
    virtual void onGroundPound();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void updateBodyPosition();
    void updateBlinking();
    void updateChildren();                  // they come one after the other

    // For the little ones too: jumper is their number, or JUMPER_BOSS.
    void endJump(s32 jumper);               // after the last one's a new round begins
    bool waitsForTurn(s32 jumper);          // false: it jumps now
    void onChildGone(s32 child);
    Actor* spawnChild(s32 child);

    bool updateState(void* arg);
    bool switchState(StateFunction function, void* arg);
    bool isInState(StateFunction function) const { return updateFunction == function; }
    bool defeatedState(void* arg);
    bool squashedState(void* arg);          // by a mega player
    bool jumpState(void* arg);              // from the surface up and down again
    bool diveState(void* arg);              // to get up speed
    bool swimState(void* arg);
    bool waitState(void* arg);              // until Bowser Jr. is gone

    void takeDamage(s32 amount);

    static bool loadResources();
    static Object* construct();

    static const fx32 bumpVelocities[2];    // of a player in a shell, by direction
    static const u16 jumpVelocities[4];     // one of them
    // By damage.
    static const s32 jumpDelays[3];
    static const s32 hitPoints[4];          // the kind of points, by the hits before
    static const fx32 swimVelocities[3][2]; // and direction
    static const CollisionMgr::PointSensor bottomSensor;
    static const VecFx32 bodyOffset;        // from its node
    static const AcConfig acConfig;
    static const u8 jumpOrders[8][JUMPER_COUNT];
    static const s32 burnDelays[11];        // by the height, in tiles
    static const ActorProfile profile;

private:
    void playAnimation(u32 id, FrameCtrl::Type type)
    {
        model.init(id, type, FX32(0.5), 0);
        patternAnimation.init(id, type, FX32(0.5), 0);
    }
    void playDamage()
    {
        playAnimation(ANIMATION_DAMAGE, FrameCtrl::ONCE);
        lastMove = move;
        move = MOVE_HURT;
    }
    bool isBeaten() const { return damage >= DAMAGE_MAX; }
    s32 getStage() const { return damage / DAMAGE_STAGE; }
    fx32 getSurface() const;
    void setFog();
    void splash();                          // into the water or out of it
    void leaveKey();
    void updateFlashing();
};
CHECK_SIZEOF(Cheepskipper, 0x59C);

inline bool isSet(const Cheepskipper::StateFunction& function) { return *(const u32*)&function != 0; }
