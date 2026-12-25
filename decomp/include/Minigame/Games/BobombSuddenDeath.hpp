#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/VersusGame.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Object 367, ov129: Bob-omb Sudden Death, Sort or Splode for two teams. Each team has a field with four rooms in the corners,
// the left ones for pink Bob-ombs and the right ones for black ones, and sees the other team's field on the upper screen. The
// players drag the Bob-ombs into the rooms before their fuses have burned down. A full room throws its Bob-ombs over to the
// other team. A Bob-omb that blows up or is put into a wrong room loses the game for its team.
class BobombSuddenDeath : public VersusGame {
public:
    typedef void (BobombSuddenDeath::*StepFunction)();
    typedef void (BobombSuddenDeath::*IndexFunction)(s32 index);

    enum {
        MAX_BOMBS = 84,                 // at the same time,
        MAX_SPAWNED_BOMBS = 80,         // and altogether
        GATE_COUNT = 4,                 // of each team an upper and a lower one
        ROOM_COUNT = 8,
        NO_PLAYER = 0xFF
    };

    enum Step { SETUP, PLAY, END, STEP_COUNT };

    enum BombState {
        BOMB_COMING,                    // through the gate
        BOMB_WALKING,
        BOMB_HELD,                      // by a player
        BOMB_LAST,                      // the game is lost: this one blows up as well in a moment
        BOMB_EXPLODING,
        BOMB_IN_ROOM,
        BOMB_THROWN,                    // on its way to the other team, see ThrowStep
        BOMB_STATE_COUNT
    };

    enum ThrowStep { THROW_START, THROW_UP, THROW_DOWN, THROW_END, THROW_STEP_COUNT };

    enum Animation { STANDING, WALKING, FLASHING, EXPLODING, ANIMATION_COUNT };

    enum GateState { GATE_CLOSED, GATE_OPENING, GATE_OPEN, GATE_CLOSING, GATE_STATE_COUNT };

    enum RoomState { ROOM_STILL, ROOM_ROCKING, ROOM_RESET, ROOM_STATE_COUNT };

    enum {                              // bits of a room's or a gate's number
        LOWER = 1,
        RIGHT_ROOM = 2,                 // for the black Bob-ombs
        OTHER_TEAM_ROOM = 4,            // of team 1
        OTHER_TEAM_GATE = 2
    };

    struct Bomb {
        fx32 x;                         // the middle, on the lower screen of its team
        fx32 y;
        fx32 grabX;                     // from there to the stylus
        fx32 grabY;
        fx32 speed;
        s32 unk14;
        fx32 landingY;                  // where a thrown one comes down
        fx32 lastX;                     // these two are never used
        fx32 lastY;
        u32 soundID;                    // of its burning fuse
        s32 unk28;
        u16 angle;                      // where it walks
        u16 animationTimer;
        s16 timer;
        s16 fuse;                       // frames until it blows up
        u8 animation;                   // Animation
        u8 frame;                       // of the animation
        u8 black;                       // or pink
        u8 state;                       // BombState
        u8 active;
        u8 visible;
        u8 unk3A;
        u8 throwStep;                   // ThrowStep
        u8 unk3C[3];
        u8 holder;                      // the player, or NO_PLAYER
        u8 team;
    };
    CHECK_SIZEOF(Bomb, 0x44);

    struct Gate {
        fx32 x;
        fx32 y;
        u16 timer;
        u16 team;
        u8 state;                       // GateState
        u8 active;
        u8 visible;
        u8 frame;                       // 0 closed to 4 open
    };
    CHECK_SIZEOF(Gate, 0x10);

    // Turns in front of a gate for as long as it is open.
    struct Roller {
        fx32 x;
        fx32 y;
        u16 timer;
        u8 unkA[2];
        u8 active;
        u8 visible;
        u8 frame;
        u8 team;
    };
    CHECK_SIZEOF(Roller, 0x10);

    struct Room {
        s32 column;                     // of its upper left corner, in tiles
        s32 row;
        u16 timer;
        u8 unkA[2];
        u8 state;                       // RoomState
        u8 frame;
    };
    CHECK_SIZEOF(Room, 0x10);

    Bomb bombs[MAX_BOMBS];
    Gate gates[GATE_COUNT];
    Roller rollers[GATE_COUNT];
    Room rooms[ROOM_COUNT];
    s32 step;                           // Step
    s32 spawnedCount;
    s32 spawnPauses[2];                 // no new ones for a team that has just been thrown some
    s16 spawnTimer;
    u8 holding[Touch::CONSOLE_COUNT];      // whether a player holds a Bob-omb
    u8 teams[Touch::CONSOLE_COUNT];
    u8 lost;
    u8 losingTeam;

    BobombSuddenDeath() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~BobombSuddenDeath();
    virtual void restart(s32 step);

    void drawRoom(s32 index);
    void resetRoom(s32 index);
    void rockRoom(s32 index);
    void waitRoom(s32 index);
    void emptyRoom(s32 index);          // throws what is in it over to the other team
    void updateRooms();
    void setupRooms();

    void drawRollers();
    void updateRollers();
    void showRoller(s32 index, s32 team);
    void resetRollers();

    void openTeamGate(s32 index, s32 team);     // index: 0 or LOWER
    void drawGates();
    void closeGate(s32 index);
    void waitGateOpen(s32 index);
    void openGate(s32 index);
    void waitGateClosed(s32 index);
    void updateGates();
    void setupGates();
    void resetGates();

    void dropBomb(s32 index);
    void explodeRest(s32 index);        // the team's other Bob-ombs too
    void checkWrongRoom(s32 index);
    void checkRightRoom(s32 index);
    void checkTouch(s32 index);
    void collideBomb(s32 index);        // with the edges of the field and the rooms
    void animateBomb(s32 index);
    void endThrow(s32 index);
    void throwDown(s32 index);
    void throwUp(s32 index);
    void startThrow(s32 index);
    void updateThrown(s32 index);
    void updateInRoom(s32 index);
    void updateExploding(s32 index);
    void updateLast(s32 index);
    void updateHeld(s32 index);
    void updateWalking(s32 index);
    void updateComing(s32 index);

    void checkLost();
    void checkRooms();
    void drawBombs();
    void updateBombs();
    void spawnBombs();
    void resetBombs();

    void updateEnd();
    void updatePlay();
    void setupPlay();
    void setupTeams();
    void reset();

private:
    void lose(s32 index);
    s32 getSide(s32 team) const { return teams[Net::localAid] == 0 ? team != 0 : team != 1; }      // ScreenSide

    static const StepFunction stepFunctions[STEP_COUNT];
    static const IndexFunction bombFunctions[BOMB_STATE_COUNT];
    static const IndexFunction throwFunctions[THROW_STEP_COUNT];
    static const IndexFunction gateFunctions[GATE_STATE_COUNT];
    static const IndexFunction roomFunctions[ROOM_STATE_COUNT];
};
CHECK_SIZEOF(BobombSuddenDeath, 0x182C);

Object* createBobombSuddenDeath();
extern GameProfile bobombSuddenDeathProfile;

}
