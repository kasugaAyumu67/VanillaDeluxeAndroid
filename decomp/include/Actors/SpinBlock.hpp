#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"
#include "Physics/Collider.hpp"

// A block that turns whoever stands on it and throws them up, spinning. Object 0xFE.
class SpinBlock : public StageEntity3D {
public:
    typedef bool (SpinBlock::*StateFunction)();

    Collider collider;
    ColliderInfo colliderInfo;
    const StateFunction* updateFunction;
    Vec3 colliderScale;
    VecFx32 boardTranslation;               // of the upper part, which goes down under a player
    u32 spinAccel;
    fx32 boardY;                            // how far that has gone, 0 or below
    u32 spinSpeed;
    bool spinsFast;                         // faster than when nobody is on it
    s8 playersOnTop[Game::PLAYER_MAX];      // the player's number, or -1
    s8 playerTimers[Game::PLAYER_MAX];      // frames since then in which the upper part stays down
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual bool onPrepareResources();
    virtual ~SpinBlock() {}
    virtual bool updateMain();

    void setModelCallback(NNSG3dSbcCallBackFunc function);
    void setModelOwner(void* owner);
    bool isPressed() const { return playerTimers[0] != 0 || playerTimers[1] != 0; }
    bool hasPlayer() const { return playersOnTop[0] != -1 || playersOnTop[1] != -1; }

    bool mainState();
    void updateBoardPosition();
    void updateSpin();
    bool stepRotation(s16& angle, s16 target, s16 step);
    void updatePlayers();
    void turnPlayer(s8 playerID);
    void updateState();
    bool switchState(const StateFunction* function);

    static void modelCallback(NNSG3dRS* rs);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);
    static bool loadResources();
    static Object* construct();

    static const StateFunction mainFunction;
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpinBlock, 0x55C);

// The same as objects 0xFF and 0x100.
class SpinBlock255 : public SpinBlock {
public:
    virtual ~SpinBlock255() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpinBlock255, 0x55C);

class SpinBlock256 : public SpinBlock {
public:
    virtual ~SpinBlock256() {}

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(SpinBlock256, 0x55C);
