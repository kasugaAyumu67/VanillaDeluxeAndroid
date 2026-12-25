#pragma once

#include "Entity/Process.hpp"
#include "Minigame/PlayerIcon.hpp"
#include "Minigame/Scene.hpp"

namespace Minigame {

// Before each round of Shuffle: draws the genre if it is to be random, the game, and what the round is worth.
class ShuffleScene : public Scene {
public:
    enum Step {
        SYNCHRONIZE,                    // all consoles must draw the same
        WAIT_FOR_FADER,
        DRAW_GENRE,
        SHOW_GENRE,
        SCROLL_GENRE_OUT,
        DRAW_GAME,
        SHOW_GAME,
        DRAW_STAR_POINTS,
        LEAVE
    };

    ScorePlate plates[4];
    u32 soundID;                        // while the star points are drawn
    s32 frames;
    s32 frameCount;                     // then it stops
    s32 timer;
    s32 moveTimer;
    s32 moveFrames;                     // from one to the next; more and more
    s32 cursorTimer;
    s32 cursorFrame;
    u8 turns;
    u8 step;                            // Step
    u8 cursor;                          // on the games of the genre
    u8 unk1C7;
    u8 round;                           // from 1
    u8 genreCursor;
    u8 lastGenreCursor;
    u8 blinkFrame;                      // for updateGenreColors
    u8 blinkTimer;
    u8 genre;                           // Genre

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~ShuffleScene();

    void drawRound(bool fixed);         // otherwise it moves with the box for the genre
    void drawStarPoints();
    void drawCursor();
    void drawGenre();
    void updateGenreColors();           // empty
    void loadIconPalette(bool normal);  // of the game at the cursor
    void loadIconPalettes();
    void showGenre();                   // its icons

    void drawRandomGenre(u32 count);
    void blinkGenre();
};
CHECK_SIZEOF(ShuffleScene, 0x1D0);

Object* createShuffleScene();
extern ObjectProfile shuffleSceneProfile;

}
