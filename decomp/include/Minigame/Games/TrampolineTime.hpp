#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/Trampoline.hpp"
#include "Minigame/TrampolineMario.hpp"

namespace Minigame {

#define TRAMPOLINE_MARIOS 4
#define DOOR_SCORES 5

// ov128: the number that comes in from the right when a Mario has got through the door. The older ones make room for it.
class DoorScore {
public:
    DoorScore* next;                    // an older one
    Vec2 position;
    Vec2 goal;                          // only y counts
    Vec2 velocity;
    s16 timer;
    s16 number;
    s16 active;                         // 0 or 1

    DoorScore();
    ~DoorScore();

    void draw();
    void update();
    void start(fx32 y, s32 number);
    void unlink();
    void link();                        // as the newest one
};
CHECK_SIZEOF(DoorScore, 0x30);

// All of them; the game has the objects.
namespace DoorScores {

extern DoorScore* newest;
extern s32 count;
extern DoorScore* scores;

void draw();
void update();
void removeAll();
void add(fx32 y, s32 number);
void setup(DoorScore* scores, s32 count);

}

// ov128: the arrow that blinks for a second beside the door that has just opened.
class DoorArrow {
public:
    s16 door;                           // TrampolineMarios::Floor
    s16 timer;
    s32 active;
    s32 visible;

    DoorArrow();

    void draw(s32 height);              // the floors', in pixels
    void update();
    void show(s32 door);
    void hide();
};
CHECK_SIZEOF(DoorArrow, 0xC);

// ov128, object 352: Trampoline Time. The player draws trampolines for the falling Marios on the lower screen and has to get
// them to the open one of the two doors at the right.
class TrampolineTime : public OnePlayerGameDouble3D {
public:
    typedef void (TrampolineTime::*StateFunction)();

    StateFunction updateState;
    TrampolineMario marios[TRAMPOLINE_MARIOS];
    Trampoline unusedTrampolines[DRAWN_TRAMPOLINES];
    DoorScore doorScores[DOOR_SCORES];
    DoorArrow arrow;
    s32 timer;                          // of the state; while playing: until the next Mario comes
    s32 height;                         // of the floors, in pixels
    s32 nextHeight;
    s32 shakeTimer;                     // before they rise
    s32 shake;                          // 0 or 1 pixel
    s32 doorOffsets[TrampolineMarios::FLOOR_COUNT];     // 0 closed to 32 open
    u32 drawingSound;                   // Sound::runSound()
    Vec2s lineEnd;                      // the line that is being drawn, in pixels
    Vec2s lineStart;
    s16 canDraw;
    s16 openDoor;                       // TrampolineMarios::Floor
    s16 doorTimer;                      // until the other door opens
    s16 blinkTimer;                     // the lamp's, just before that
    s16 lampOn;
    s16 picture3DHidden;
    u8 drawing;
    u8 lineDone;                        // beginFrame() makes the trampoline

    TrampolineTime() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~TrampolineTime();
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);        // only on the lower screen
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();

    void setupLines(s32 bg);            // setupDrawing() for the main engine alone
    void updateLine();

    static void releaseDoors();         // while Marios are at a door, the doors stay as they are
    static void holdDoors();
    void setOpenDoor(s32 door);
    s32 getOpenDoor();

    // The states, from the last to the first, each after the function that begins it (but updateOver).
    void updateOver();
    void updateGameOver();
    void updateLeaving();
    void startLeaving();
    void updatePlaying();
    void updateHeight();
    void startPlaying();
    void updateFloorLine();
    void startFloorLine();              // the first trampoline draws itself

    void loadBackground();

    static Object* create();

    static BOOL fading;                 // the screens: nothing happens to the lines meanwhile
    static BOOL doorsHeld;
};
CHECK_SIZEOF(TrampolineTime, 0x3E74);

extern GameProfile trampolineTimeProfile;

}
