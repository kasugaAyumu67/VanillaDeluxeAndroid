#pragma once

#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/StageEntity3D.hpp"

// A big bubble that throws back whoever touches it. An event can make it go away. Object 0x7C.
class Bubble : public StageEntity3D {
public:
    typedef bool (Bubble::*StateFunction)();

    enum Setting {
        SETTING_RIGHT = 0xF,                // the shift goes to the right, else to the left
        SETTING_SHIFT = 0xF0                // in units of 2 pixels
    };

    enum WobbleStep {                       // what it does to its shape
        WOBBLE_TALLER,
        WOBBLE_TALL_BACK,
        WOBBLE_WIDER,
        WOBBLE_WIDE_BACK,
        WOBBLE_STEP_COUNT
    };

    const StateFunction* updateFunction;
    Vec2 pushVelocities[Game::PLAYER_MAX];
    fx32 wobbleSpeed;
    fx32 wobbleSize;                        // the scale it turns back at
    fx32 unk4C4;
    u16 wobbleTimer;                        // how long a touch makes it wobble fast
    u16 pushTimers[Game::PLAYER_MAX];
    s8 touchingPlayers[Game::PLAYER_MAX];   // the player's number, or -1
    u8 unk4D0;
    u8 touched;                             // bool: it wobbles fast
    u8 wobbleStep;                          // WobbleStep
    s8 pushedPlayers[Game::PLAYER_MAX];     // the player's number, or -1
    s8 updateStep;

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Bubble() {}
    virtual bool updateMain();
    virtual void onBlockHit();
    virtual void onFireballHit();
    virtual void onStarmanHit();
    virtual void onMegaHit();
    virtual void onStomped();
    virtual void damagePlayer(ActiveCollider& self, Player& player);

    bool growState();
    bool hiddenState();
    bool shrinkState();
    bool mainState();

    void wobble(BOOL fast);
    void pushPlayers();
    void pushPlayer(s32 playerID);
    void updateState();
    bool switchState(const StateFunction* function);

    static bool loadResources();
    static Object* construct();

    static const AcConfig acConfig;
    static const StateFunction mainFunction;
    static const StateFunction growFunction;
    static const StateFunction hiddenFunction;
    static const StateFunction shrinkFunction;
    static const ActorProfile profile;

private:
    bool hasEvents() const { return events.first != 0 || events.second != 0; }
    void nextWobbleStep() { wobbleStep = (wobbleStep + 1) % WOBBLE_STEP_COUNT; }
};
CHECK_SIZEOF(Bubble, 0x4D8);
