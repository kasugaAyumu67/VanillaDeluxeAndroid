#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/Model.hpp"
#include "Physics/Platform.hpp"
#include "Player/Player.hpp"

// A turntable, object 0xD2: turns by half a circle with the player that steps on it, to behind the scenery and back.
class Turntable : public StageEntity {
public:
    typedef void (Turntable::*StateFunction)();

    enum { SETTING_DIRECTION_SHIFT = 20 };

    enum State {
        STATE_FRONT,
        STATE_TURN_THERE,
        STATE_BACK,
        STATE_TURN_BACK,
        STATE_COUNT
    };

    enum TurnStep {
        STEP_STOP_PLAYER,
        STEP_SINK,
        STEP_SUNK,
        STEP_RISE = 10,
        STEP_TURN = 30
    };

    enum Ride {
        RIDE_NOBODY = -1,                   // it turns back alone
        RIDE_THERE,
        RIDE_BACK = 2
    };

    enum { SFX_CLACK = 0x0A };

    Model model;
    RotatingPlatform platform;
    Vec3s node2Rotation;                    // of the model's nodes
    Vec3s node3Rotation;
    Vec3 platformPlace;                     // node 3 has it: so in the stage since it was drawn last
    u32 unk51C[3];
    Player* player;                         // that it turns
    Vec3 playerPosition;
    Vec3s playerRotation;
    Vec3 unk548[7];
    StateFunction updateFunction;
    s32 state;                              // State
    u32 stateIsNew;
    u32 unk5C8;
    fx32 playerDistance;                    // from the middle; to the back when it is negative
    u16 turnStep;                           // TurnStep; behind: 0 once the player has left it
    u16 stepTimer;
    s16 hasBeenEmpty;                       // since the last turn: a player that comes now starts it
    u16 turnTimer;
    u16 unk5D8;
    s8 ride;                                // Ride
    u8 measuresFromMiddle;                  // never set

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~Turntable() {}
    virtual bool updateMain();

    static bool loadResources();
    static Object* construct();

    void updatePlatformPlace();
    void setModelCallback(NNSG3dSbcCallBackFunc function);
    static void modelCallback(NNSG3dRS* rs);
    void setModelOwner(void* owner);

    Player* getPlayerOnIt(fx32* distance);              // distance: not set when nobody is on it
    fx32 getPerspectiveScale(fx32 depth, s16 angle);

    void updateState();
    void setState(s32 state);
    void updateFront();
    void startFront();
    void updateTurn();
    void startTurn();
    void updateBack();
    void startBack();

    static const StateFunction updateFunctions[STATE_COUNT];
    static const StateFunction startFunctions[STATE_COUNT];
    static const s16 turnSpeeds[2];         // by direction
    static const s16 startAngles[2];
    static const VecFx32 platformOffset;    // from node 3
    static const ActorProfile profile;

private:
    void takePlayer(Player& player, fx32 distance, bool behind);
    void movePlayer();
    void finishTurn();
};
CHECK_SIZEOF(Turntable, 0x5DC);
