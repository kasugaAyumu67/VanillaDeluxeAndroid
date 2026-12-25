#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Object 344, ov128: Sort or Splode. Bob-ombs come through two gates at the upper and the lower edge. The player drags the
// pink ones into the room on the left and the black ones into the room on the right before their fuses have burned down.
// Forty in a room leave through a door at the side and appear on an elevator on the upper screen, where they are counted.
// It is over when one blows up or is put into the wrong room.
class SortOrSplode : public OnePlayerGame {
public:
    typedef void (SortOrSplode::*StepFunction)();
    typedef void (SortOrSplode::*IndexFunction)(s32 index);

    enum {
        MAX_BOMBS = 112,                // at the same time
        ROOM_SIZE = 40,                 // Bob-ombs until it is cleared
        WAVE_COUNT = 13,
        NO_BOMB = 0xFF                  // heldColor
    };

    enum Step { SETUP, START, PLAY, COUNT, END, STEP_COUNT };

    enum CountStep {                    // what happens in COUNT
        SEND_BOMBS,                     // out through the side doors
        WAIT_FOR_BOMBS,                 // until they have lined up on the elevator
        COUNT_BOMBS,
        END_COUNT,                      // the elevator takes them away
        COUNT_STEP_COUNT
    };

    enum Loss { NOT_LOST, FUSE_BURNED, BLACK_IN_WRONG_ROOM, PINK_IN_WRONG_ROOM };

    enum BombState {
        BOMB_COMING,                    // through the gate
        BOMB_WALKING,
        BOMB_HELD,                      // by the player
        BOMB_LAST,                      // the game is lost: this one blows up as well in a moment
        BOMB_EXPLODING,
        BOMB_IN_ROOM,
        BOMB_LEAVING,                   // for the elevator, see LeaveStep
        BOMB_STATE_COUNT
    };

    enum LeaveStep { TO_DOOR, THROUGH_DOOR, ABOVE_ELEVATOR, TO_PLACE, AT_PLACE, LEAVE_STEP_COUNT };

    enum Activity { NOT_ACTIVE, ACTIVE, COUNTED };

    enum Animation { STANDING, WALKING, FLASHING, EXPLODING, ANIMATION_COUNT };

    enum GateState { GATE_CLOSED, GATE_OPENING, GATE_OPEN, GATE_CLOSING, GATE_STATE_COUNT };

    enum { UPPER_GATE, LOWER_GATE, GATE_COUNT };
    enum { LEFT_DOOR, RIGHT_DOOR, DOOR_COUNT };         // for the pink and for the black Bob-ombs

    enum ElevatorState { ELEVATOR_STILL, ELEVATOR_LEAVING, ELEVATOR_COMING };

    struct Bomb {
        fx32 x;                         // the middle. On the upper screen y is that of drawPictureOnBoth()
        fx32 y;
        fx32 grabX;                     // from there to the stylus
        fx32 grabY;
        fx32 speed;
        s32 unk14;
        s32 unk18;
        fx32 lastX;                     // these two are only written
        fx32 lastY;
        u32 soundID;                    // of its burning fuse
        u32 dragSoundID;
        u16 angle;                      // where it walks
        u16 animationTimer;
        u16 timer;
        u16 fuse;                       // frames until it blows up
        u8 animation;                   // Animation
        u8 frame;                       // of the animation
        u8 black;                       // or pink
        u8 state;                       // BombState
        u8 active;                      // Activity
        u8 visible;
        u8 wrongRoom;                   // it blows up there: 1 for a black one, 2 for a pink one
        u8 leaveStep;                   // LeaveStep
        u8 place;                       // on the elevator, ten times the row and the column
        u8 isFirst;                     // the one that has blown up by itself
        u8 overRoom;                    // held over the right room
    };
    CHECK_SIZEOF(Bomb, 0x40);

    struct Gate {
        fx32 x;
        fx32 y;
        u16 timer;
        u8 unkA[2];
        u8 state;                       // GateState
        u8 active;
        u8 visible;
        u8 frame;                       // 0 closed to 4 open
    };
    CHECK_SIZEOF(Gate, 0x10);

    struct ElevatorGate {               // on the upper screen, above the elevator
        fx32 x;
        fx32 y;
        u16 timer;
        u8 unkA[2];
        u8 state;                       // GateState
        u8 active;
        u8 frame;
        u8 visible;
    };
    CHECK_SIZEOF(ElevatorGate, 0x10);

    struct Roller {                     // turns in front of an open gate
        fx32 x;
        fx32 y;
        u16 timer;
        u8 unkA[2];
        u8 active;
        u8 visible;
        u8 frame;
    };
    CHECK_SIZEOF(Roller, 0x10);

    Bomb bombs[MAX_BOMBS];
    Gate gates[GATE_COUNT];
    Gate doors[DOOR_COUNT];
    ElevatorGate elevatorGates[1];
    Roller rollers[GATE_COUNT];
    s32 step;                           // Step
    s32 countStep;                      // CountStep
    s32 spawnedCount;
    fx32 elevatorY;                     // how far it is away
    u16 countPause;
    u16 spawnTimer;
    u16 timer;                          // of COUNT and END
    u16 countTimer;
    u16 count;                          // the points that come now
    u16 freezeTimer;                    // everything stands still as the first Bob-omb blows up
    u16 elevatorTimer;
    u8 elevatorState;                   // ElevatorState
    u8 clearedRoom;                     // whose Bob-ombs are counted, like black
    u8 heldColor;                       // what the player drags, like black; or NO_BOMB
    u8 loss;                            // Loss
    u8 countVisible;
    u8 elevatorEdgeVisible;
    u8 stopped;                         // the Bob-ombs in the middle, while others are counted
    u8 otherGate;                       // the next wave comes from the lower gate

    SortOrSplode() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~SortOrSplode();
    virtual void restart(s32 endStep);

    static Object* create();

    void drawElevatorEdge();
    void showElevatorEdge();
    void updateElevator();
    void resetElevator();

    void drawRollers();
    void updateRollers();
    void showRoller(s32 index);
    void resetRollers();

    void drawScore();

    void closeElevatorGate();
    void openElevatorGate();
    void drawElevatorGate();
    void elevatorGateCloses(s32 index);         // these four are for the GateStates
    void elevatorGateIsOpen(s32 index);
    void elevatorGateOpens(s32 index);
    void elevatorGateIsClosed(s32 index);
    void updateElevatorGate();
    void setupElevatorGate();
    void resetElevatorGate();

    void drawDoors();
    void doorCloses(s32 index);
    void doorIsOpen(s32 index);
    void doorOpens(s32 index);
    void doorIsClosed(s32 index);
    void updateDoors();
    void setupDoors();
    void openDoor(s32 index);                   // and it closes by itself
    void resetDoors();

    void drawGates();
    void gateCloses(s32 index);
    void gateIsOpen(s32 index);
    void gateOpens(s32 index);
    void gateIsClosed(s32 index);
    void updateGates();
    void setupGates();
    void resetGates();
    void openGate(s32 index);                   // for good

    void drawCount();
    void checkRooms();
    void explodeRest(s32 index);        // those that lose the game along with this one
    void animateBomb(s32 index);
    void checkRightRoom(s32 index);
    void checkWrongRoom(s32 index);
    void checkTouch(s32 index);
    void collideBomb(s32 index);        // with the edges of the screen and the rooms
    void drawBombs();

    void lineUpBombs();
    void stayAtPlace(s32 index);        // these five are for the LeaveSteps
    void walkToPlace(s32 index);
    void waitAboveElevator(s32 index);
    void walkThroughDoor(s32 index);
    void walkToDoor(s32 index);

    void updateLeaving(s32 index);      // these seven are for the BombStates
    void updateInRoom(s32 index);
    void updateExploding(s32 index);
    void updateLast(s32 index);
    void updateHeld(s32 index);
    void updateWalking(s32 index);
    void updateComing(s32 index);
    void updateBombs();
    void spawnBombs();
    void hideLeavingBombs();
    void resetBombs();

    void endCount();                    // these four are for the CountSteps
    void countBombs();
    bool areBombsLeft();                // to count
    void waitForBombs();
    void sendBombs();

    void updateEnd();                   // these five are for the Steps
    void updateCount();
    void updatePlay();
    void startPlay();
    void setupPlay();
    void reset();

private:
    static bool countDown(u16& timer)   // false: it was over before
    {
        if (timer == 0)
            return false;
        timer--;
        if ((s16)timer < 0)
            timer = 0;
        return true;
    }

    void explodeFirst(s32 index, s32 wrongRoom);
    void startCount(s32 room);
    void spawnBomb(Bomb& bomb, s32 wave, s32 number, s32 spread, s32 gate);

    static const StepFunction stepFunctions[STEP_COUNT];
    static const StepFunction countFunctions[COUNT_STEP_COUNT];
    static const IndexFunction bombFunctions[BOMB_STATE_COUNT];
    static const IndexFunction leaveFunctions[LEAVE_STEP_COUNT];
    static const IndexFunction gateFunctions[GATE_STATE_COUNT];
    static const IndexFunction doorFunctions[GATE_STATE_COUNT];
    static const IndexFunction elevatorGateFunctions[GATE_STATE_COUNT];
};
CHECK_SIZEOF(SortOrSplode, 0x41B8);

extern GameProfile sortOrSplodeProfile;

}
