#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusTrampoline.hpp"
#include "Minigame/VersusTrampolineMario.hpp"
#include "Net/Net.hpp"

namespace Minigame {

// ov129, object 376: Trampoline Time for 2 to 4 players. Two sides face each other: players 0 and 2, players 1 and 3. Each
// console shows its own side on the lower screen, for players 1 and 3 the picture is turned around. All draw trampolines in
// front of their end for the same Marios; the side that has missed three of them loses.
class VersusTrampolineTime : public VersusGameDouble3D {
public:
    typedef void (VersusTrampolineTime::*StateFunction)();

    enum { MARIO_COUNT = 3, MISSED_TEXT_COUNT = 8 };

    // "Missed 1" to "Missed 3" drifts away from the edge where a Mario fell down, like MissMark.
    class MissedText : public PooledPlayerSprite {
    public:
        s16 unk20;
        Vec2 unk24;
        Vec2 velocity;
        fx32 swingFactor;               // the swing gets smaller
        fx32 swing;                     // how far it goes to the side
        s16 angle;
        s16 number;                     // 0 to 2

        MissedText() {}
        ~MissedText() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 number);
    };
    CHECK_SIZEOF(MissedText, 0x48);

    StateFunction updateState;
    VersusTrampolineMario marios[MARIO_COUNT];
    VersusTrampoline trampolines[VERSUS_TRAMPOLINES];
    MissedText missedTexts[MISSED_TEXT_COUNT];
    SpritePool missedTextPool;
    s32 timer;                          // of the state; while playing: until the next Mario comes
    u32 drawingSound;                   // Sound::runSound(); one for all players
    u32 unk29E8[3];
    fx32 unk29F4;                       // 1 at first and a bit more with every trampoline; nobody reads it
    Vec2s lineEnds[NET_CONSOLE_COUNT];  // the line that each player draws, in the pixels of their own lower screen
    Vec2s lineStarts[NET_CONSOLE_COUNT];
    u8 unk2A18[0x200];
    s16 canDraw;
    s16 picture3DHidden;                // never set
    u8 drawing[NET_CONSOLE_COUNT];
    u8 lineDone[NET_CONSOLE_COUNT];     // beginFrame() makes the trampoline

    VersusTrampolineTime() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusTrampolineTime();
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);        // y < 0: on the upper screen
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();

    static void showMissed(const Vec2& position, s16 number);       // for the Marios
    static bool isOpponent(s32 player);                             // of this console's player
    static s32 getSide(s32 player);                                 // VersusTrampoline::Side

    void setupLines();                  // setupDrawing() for the main engine alone: BG3 below, BG1 above
    bool placeTrampoline(Vec2s* start, Vec2s* end, s32 player);     // changes both points
    void updateLines();

    // The states, from the last to the first, each after the function that begins it (but updateOver).
    void updateOver();
    void updateLeaving();
    void startLeaving();
    void updatePlaying();
    void startPlaying();
    void updateWaiting();
    void startWaiting();

    void loadBackground();

    static Object* create();

    static BOOL fading;                 // the screens: nothing happens to the lines meanwhile
};
CHECK_SIZEOF(VersusTrampolineTime, 0x2C24);

extern GameProfile versusTrampolineTimeProfile;

}
