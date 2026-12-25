#pragma once

#include "Minigame/Display.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

#define MAX_GAME_SCORE 9998             // GameScene::score: the players see one more

// ov127: a game. ov128 has a class above it for the games for one player, ov129 another for those of several players; both
// add the frame's own functions, the pause and what comes after a game.
class GameScene : public Scene {
public:
    enum Mode3D {                       // get3DMode()
        NO_3D,                          // both screens for backgrounds and sprites
        SINGLE_3D,                      // a 3D picture on one screen
        DOUBLE_3D                       // on both, in turns: each gets a new one every second frame. The sprites are then
    };                                  // the main screen's only, which is once this and once that screen

    enum MusicUse {                     // GameProfile::musicUse
        NO_MUSIC,
        MUSIC_STARTS_OVER,              // with every game
        MUSIC_GOES_ON                   // also from one game to the next
    };

    enum Jingle {                       // playJingle(): Sound::MusicID of the one player games
        HIGH_SCORE_JINGLE = 1,
        GAME_OVER_JINGLE = 2,
        CLEAR_JINGLE = 3
    };

    u32 score;                          // or the level, from 0
    s32 unk68;                          // set in Coincentration
    u8 drawsOnBoth;                     // setupDrawing(): also on the upper screen
    s32 drawingBG;                      // 0..3
    s32 musicID;                        // Sound::MusicID, from the GameProfile
    s32 musicUse;                       // MusicUse, from the GameProfile
    s32 frame;                          // the class above counts it

    GameScene();
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual ~GameScene();

    // A dot of size x size pixels around x and y on the background of setupDrawing(). y is -192 - screenGap to -screenGap - 1
    // on the upper screen, 0 to 191 on the lower one; the rest is not drawn. A game that also has to know where there are
    // lines notes them here.
    virtual void drawDot(s32 x, s32 y, s32 color, s32 size);
    virtual void restart(s32 step);     // another game or the next level begins; step: where the end sequence is
    virtual bool isEndingDone(s32 step);        // false: the end sequence waits for the game's own end
    virtual void onShuffle();           // called once while CasinoLuigi shuffles the cards

    // For the frame hook; only commitFrame's answer counts.
    virtual bool endFrame() = 0;
    virtual bool beginFrame() = 0;
    virtual bool commitFrame() = 0;     // false: nothing gets shown yet
    virtual bool onVBlank() = 0;

    virtual void leave() = 0;           // to the menu that the game was chosen in
    virtual s32 get3DMode() = 0;        // Mode3D

    void setScore(u32 number)
    {
        score = number;
        if (score > MAX_GAME_SCORE)
            score = MAX_GAME_SCORE;
    }

    void startOver(s32 step);           // restart(), in the end sequence

    // Lines and dots on a background with 16 colors: gives each screen's background drawingBG a tile of its own for every
    // place and the palette below. The background must have room for 0x300 tiles.
    void setupDrawing(bool bothScreens, s32 bg, s32 palette);
    void drawLine(s32 x1, s32 y1, s32 x2, s32 y2, s32 color, s32 size);     // calls drawDot() for every pixel

    static s32 getMusicUse();           // of the current game; NO_MUSIC without one
    static s32 getMusicID();
    static void startMusic();           // as the game begins
    static void startMusicAgain();      // for the next game: only if it has to start over
    static void stopJingle();           // and back to the game's music
    static void playJingle(s32 musicID);        // Sound::MusicID; the game's music goes on quietly or not at all

    static void leaveGame();            // the current one, if there is one
    static s32 getScore();              // of the current game, or 0
};
CHECK_SIZEOF(GameScene, 0x80);

extern GameScene* currentGame;          // NULL in the menus
extern const u16 drawingColors[16];      // for lines: 0 nothing, 2 white, the others black

// The pixels that are missing between the two screens. A place on the upper screen is y - 192 - screenGap in the lower
// screen's pixels; 32 in most games, 0 as each one starts.
extern s32 screenGap;
s32 getScreenGap();
void setScreenGap(s32 pixels);

extern u16 screen3D;                    // with DOUBLE_3D: the one that gets this frame's picture, 0 the lower, 1 the upper

// Passes the frame's functions on to the current game.
class GameFrameHook : public FrameHook {
public:
    GameScene* game;

    GameFrameHook();
    virtual bool beginFrame();
    virtual bool endFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();
};
CHECK_SIZEOF(GameFrameHook, 8);

extern GameFrameHook gameFrameHook;

void resetBackgroundOffsets();          // of all eight
void disableVRAMBanks();                // Scene::disableVRAMBanks()

}
