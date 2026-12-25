#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Animation.hpp"

// Sends a Flame Chomp from the right edge of the view, as long as the local player is in its zone and there is none:
// object 0x6B.
class FlameChompSpawner : public StageEntity {
public:
    typedef bool (FlameChompSpawner::*StateFunction)(void* arg);

    enum Setting { SETTING_ZONE = 0xFF00 };

    StateFunction updateFunction;
    u32 chompGUID;                          // 0: none
    u16 cooldown;
    s8 updateStep;                          // -1: the state ends
    u8 zoneID;

    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual ~FlameChompSpawner() {}

    bool spawnState(void* arg);
    u32 spawnChomp(const Player& player);   // its GUID or 0
    bool updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(FlameChompSpawner, 0x404);

inline bool isSet(const FlameChompSpawner::StateFunction& function) { return *(const u32*)&function != 0; }

// A Flame Chomp, object 0x6C: flies after the player with four fireballs behind it, spits them one by one and then
// explodes.
class FlameChomp : public StageEntity {
public:
    typedef bool (FlameChomp::*StateFunction)(void* arg);

    enum { FLAME_CHOMP = 0x6C };
    enum { BALL_COUNT = 4, TRAIL_LENGTH = 64 };

    ModelAnm model;
    Model ballModel;
    Animation ballPattern;
    Vec2 trail[TRAIL_LENGTH];               // where it was; the fireballs follow there
    StateFunction updateFunction;
    u16 angle;                              // to the player
    s8 updateStep;                          // -1: the state ends
    u8 ballCount;
    u8 trailIndex;                          // the next one, goes on past TRAIL_LENGTH
    u8 ballSpacing;                         // in trail
    u8 timer;
    u8 ballFrame;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~FlameChomp() {}
    virtual bool updateMain();
    virtual void onEntityHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onSlidingHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool defeatedState(void* arg);
    bool explodeState(void* arg);
    bool spitState(void* arg);
    bool chaseState(void* arg);

    void steer();                           // faster and faster to the player
    u16 updateAngle();
    void getPlayerDistance(Vec2& distance) const;
    void clearTrail();
    bool updateState();
    bool switchState(StateFunction function, void* arg);

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const ActorProfile profile;

private:
    bool isInState(const StateFunction& function) const { return updateFunction == function; }
    void die();                             // in its own way, not StageEntity's
    void drawBall(const Vec3& center, const Vec3& ballScale);
};
CHECK_SIZEOF(FlameChomp, 0x85C);

inline bool isSet(const FlameChomp::StateFunction& function) { return *(const u32*)&function != 0; }

// What a Flame Chomp spits: object 0x6D.
class FlameChompFireball : public StageEntity {
public:
    enum { FLAME_CHOMP_FIREBALL = 0x6D };

    Model model;
    Animation pattern;
    fx32 speed;
    fx16 directionX;
    fx16 directionY;
    u8 frame;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~FlameChompFireball() {}
    virtual bool updateMain();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onBlueShellHit();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    void setDirection(u16 angle);
    void burst();

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const ActorProfile profile;
};
CHECK_SIZEOF(FlameChompFireball, 0x4B0);
