#pragma once

#include "Math/Vec.hpp"
#include "Graphics/Particle.hpp"
#include "Minigame/Camera.hpp"
#include "Minigame/EndSequence.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/ScreenPicture.hpp"

namespace Minigame {

#define MAX_COINS 9999
#define MAX_STARS 9999
#define COMMON_PICTURE_COUNT 22
#define DIGIT_PICTURE_COUNT 60

// The files of the common sprites, for all games; uncompressed 0x2000 bytes and 128 colors.
#define FILE_GAME_SPRITE_PALETTE 0xD403
#define FILE_GAME_SPRITE_TILES 0xD404
#define FILE_PAUSE_SIGNAL_TILES 0xD405              // the signal strength icon in the pause

// ov128: a game for one player. The common part: the video memory with the common sprites, the pause and its screen,
// the points and the list of the best results (GameInfo::singleGame says what they are), stars and coins, and what
// comes after a game. A game calls startEndSequence() when it is over and gets restart() when the next one
// begins.
//
// What a game overrides, in the order it is called:
//   onCreate()             loads its files after setupDisplay(), onDestroy() frees them
//   restart(step)          sets up a new game or the next level; step: the EndSequence::Step before it, NONE at first
//   onUpdate(), onRender() every frame, except in the pause
//   isEndingDone(step)     true once its own end is over
//   commitFrame()          in the vertical blank, when the base's has returned true: what has to go to the hardware
// The files' numbers from 0xCC00 on are those of the game's archives (GameProfile::archives), which are already there.
class OnePlayerGame : public GameScene {
public:
    // Pictures of the common sprites (FILE_GAME_SPRITE_TILES). Every game has them from tile 0x200 on, palettes 8-15.
    enum Picture {
        HEART,
        TIMES,                          // a small x
        COIN,
        TIME,                           // "Time"
        POINTS,                         // "Score"
        RED_POINTS,
        MINUTE,                         // '
        SECOND,                         // "
        RECORD,                         // "High Score"
        STAR,
        RED_PLUS,
        BLUE_MINUS,
        PLUS,
        MINUS,
        TOUCH,                          // a console with a stylus
        TOUCH_PRESSED,
        PAUSE_HINT,                     // "A Pause"
        YELLOW_TIMES,
        WHITE_TIMES,
        PLATE,                          // a green one, 81 x 16
        BIG_STAR,
        GRAY_STAR
    };

    enum Digits {                       // the first of ten in digitPictures[]
        YELLOW_DIGITS = 0,              // 16 pixels high and as far apart
        WHITE_SMALL_DIGITS = 10,        // 8 pixels wide
        RED_DIGITS = 20,
        RED_SMALL_DIGITS = 30,
        BLUE_DIGITS = 40,
        YELLOW_SMALL_DIGITS = 50
    };

    enum Alignment { CENTERED, RIGHT_ALIGNED, LEFT_ALIGNED };       // what x is

    enum PauseButton { NO_PAUSE_BUTTON = -1, CONTINUE_BUTTON, QUIT_PAUSE_BUTTON };

    s32 shownStars;                     // what drawStars() has drawn last
    s32 starTimer;                      // since there is a new star; 0: they are still
    s32 starFrames;                     // how long a new one blinks
    s32 listTimer;                      // drawResults(): the lines come one after the other
    s32 rank;                           // of the last result in the list, -1: it isn't there
    s32 subBGBanks;                     // the banks of the lower screen before the pause
    s32 subOBJBanks;
    s32 coins;                          // 0 to MAX_COINS
    s32 shownCoins;                     // follows it, one for each vertical blank
    s32 unkA4;
    s32 stars;                          // games won, or the level
    s32 mostStars;
    u16 pauseHintTimer;
    u8 pauseHintVisible;
    u8 pauseHintBlinks;                 // up to 4, then it stays
    EndSequence endSequence;
    s32 planes;                         // what was visible before the pause
    s32 planesSub;
    s32 mainScreen;                     // where the main engine's picture went, 1: on the upper screen
    u8 tiles[0x2000];                   // what the pause takes the place of, the first half
    u16 palette[0x180];                 // the sprites', without the first 16 colors: 15 palettes
    u16 paletteSub[0x80];               // the first two
    s32 pauseCount;                     // != 0: paused
    s32 pauseShown;                     // whether the screens show it
    s32 unk24F0;
    Vec2s pauseButtons[3];              // they come from the sides. The third is something that isn't drawn
    fx32 pauseCloseTime;                // from the touch of a button on
    s16 pauseCloseDelay;
    s16 pauseButton;                    // PauseButton: the touched one
    s32 leaving;
    u32 points;                         // what gets saved: points, or a time in frames
    u32 record;                         // the best so far, that of the save included
    u32 bestPoints;                     // the best since the last list
    u32 listPoints;                     // the last result
    u8 newRecord;
    u8 unk251D;
    s16 unk251E;

    OnePlayerGame();
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();             // 1
    virtual bool preUpdate();           // false in the pause and, with unk68 0, until the screens have faded in
    virtual s32 onRender();             // 1
    virtual bool preRender();
    virtual void onCleanupResources();  // empty
    virtual ~OnePlayerGame();

    virtual bool endFrame();            // true
    virtual bool beginFrame();          // true
    virtual bool commitFrame();         // opens and closes the pause screen
    virtual bool onVBlank();
    virtual void leave();
    virtual s32 get3DMode();            // NO_3D

    virtual s32 isPaused();             // how often
    virtual void onHighScore();         // empty; called when "High Score" comes in the list of the best results
    virtual void pause();               // also when it is paused already
    virtual void resume();
    virtual void openPauseScreen();     // in the vertical blank; keeps what it takes the place of
    virtual void closePauseScreen();
    virtual void onDisplaySetup();      // empty; called at the end of preCreate()
    virtual void loadPauseText();       // what the pause screen needs besides, before the game is shown
    virtual void setupDisplay();        // video memory and graphics modes, loads the common sprites
    virtual bool isUnk2Set();           // SingleGame::unk2; nobody calls it

    // The current game, NULL without one. These functions are for whatever belongs to a game.
    static OnePlayerGame* current;

    static void startEndSequence(s32 step);     // EndSequence::Step

    // ---------------------------------------------------------------- points
    // How good something is depends on the kind of record: of times the smaller one is better, 0 is none.

    static void setPoints(u32 points);          // and the best ones if they are better
    static u32 getPoints();
    static void setBestPoints(u32 points);      // and the record if they are better
    static u32 getBestPoints();
    static void setRecord(u32 points);
    static u32 getRecord();
    static u8 isNewRecord();
    static void clearNewRecord();
    static void saveResult();                   // puts it into the save's list, unless the game does that itself
    static s32 getRecordKind();                 // RecordKind, -1 without a game

    void saveResultInList();
    s32 findRank(s32 points);                   // where it would be in the list, or -1
    s32 getRank();
    u32 getRecordID();                          // for Save::readMGScore

    // ---------------------------------------------------------------- stars and coins

    static void saveCoins(s32 coins, s32 mostStars);    // the coins left and the most stars; 0: those of a new save
    static s32 getSavedCoins();
    static s32 getSavedStars();
    static void takeCoins(s32 count);
    static void giveCoins(s32 count);

    void removeCoins(s32 count);
    void addCoins(s32 count);

    static s32 getCoins() { return current != NULL ? current->coins : 0; }
    static s32 getShownCoins() { return current != NULL ? current->shownCoins : 0; }
    static s32 getStars() { return current != NULL ? current->stars : 0; }

    static void setStars(s32 count)
    {
        if (current != NULL)
            current->stars = count;
    }

    static void addStar()
    {
        if (current != NULL)
            current->addOwnStar();
    }

    static void removeStar()
    {
        if (current != NULL && current->stars > 0)
            current->stars--;
    }

    void addOwnStar()
    {
        if (stars < MAX_STARS)
            stars++;
        if (stars > mostStars)
            mostStars = stars;
    }

    // ---------------------------------------------------------------- the hint "A Pause" on the upper screen

    void showPauseHint()                        // blinks a few times when it is new
    {
        if (pauseHintBlinks == 0) {
            pauseHintVisible = true;
            pauseHintBlinks = 1;
            pauseHintTimer = 0;
        }
    }

    void hidePauseHint() { pauseHintVisible = false; }
    void drawPauseHint();                       // preRender() calls it

    // ---------------------------------------------------------------- drawing
    // side: ScreenSide. digits: Digits. align: Alignment.

    void updatePause();
    void drawPause();
    void drawStars();                           // at the right of the upper screen, a big one for five
    void drawStars(s32 count);
    void drawResults();                         // the list of the best results, on the lower screen
    void drawResult(s32 x, s32 y, s32 points);  // a line of it; < 0: without the number
    void drawCoins(s32 x, s32 y, s32 side);     // the coins left
    void drawTouchHint(s32 x, s32 y);           // blinks

    static void drawRecord(s32 points);         // "High Score" at the top left of the upper screen
    static void drawPoints(s32 points, s32 digitCount);         // "Score" at the top right
    static void drawTime(s32 seconds);          // "Time" in the middle at the top
    static void drawCoin(s32 x, s32 y, s32 side, s32 priority);

    // Numbers of up to six digits, 8 pixels for each: the small digits of the same color for those of 16 pixels.
    static void drawSmallNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits);
    // The same with 16 pixels for each.
    static void drawNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits);
    // Up to four large digits, in the middle of x. scale: how far their pixels are apart, FX32(0.5) for twice the size.
    static void drawLargeNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, fx32 scale, u16 angle);

    static const GXOamAttr* const pictures[COMMON_PICTURE_COUNT];           // see Picture
    static const GXOamAttr* const digitPictures[DIGIT_PICTURE_COUNT];       // see Digits
};
CHECK_SIZEOF(OnePlayerGame, 0x2520);

// One with a 3D picture on one screen.
class OnePlayerGame3D : public OnePlayerGame {
public:
    Camera camera;
    Particle::Handler particles;

    OnePlayerGame3D() {}
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual bool preRender();
    virtual ~OnePlayerGame3D();
    virtual s32 get3DMode();            // SINGLE_3D
    virtual void setupDisplay();

    static void loadCasinoBackground();         // the lower screen's of the games with coins
};
CHECK_SIZEOF(OnePlayerGame3D, 0x2DDC);

// One with 3D pictures on both screens. The 3D engine draws one of them in each frame, by turns; the other screen shows
// what was captured a frame ago, on 12 sprites or a background.
class OnePlayerGameDouble3D : public OnePlayerGame {
public:
    s32 unk2520;
    Camera cameras[2];                  // for the lower and the upper screen
    Particle::Handler particles;
    s32 unk2EA8;

    OnePlayerGameDouble3D() {}
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual bool preRender();
    virtual void postRender(BaseReturnState state);
    virtual ~OnePlayerGameDouble3D();
    virtual bool commitFrame();
    virtual bool onVBlank();
    virtual s32 get3DMode();            // DOUBLE_3D
    virtual void pause();
    virtual void resume();
    virtual void openPauseScreen();
    virtual void closePauseScreen();
    virtual void onDisplaySetup();
    virtual void setupDisplay();

    static void resetSubScreen();       // its own backgrounds and sprites again, for the pause
    static void setupCaptureSprites();
    static void loadCaptureSprites();
    static void showLowerPicture();     // the main engine on the lower screen, captures it for the next frame
    static void showUpperPicture();
    static void showAllSprites();       // the end of mainSpritesOnly

    static Camera* lowerCamera;
    static Camera* upperCamera;
    static Camera* currentCamera;       // for screen3D
    static void* spriteTiles;           // the files of the common sprites
    static u16* spritePalette;
    static GXOamAttr captureSprites[SPRITE_COUNT];
};
CHECK_SIZEOF(OnePlayerGameDouble3D, 0x2EAC);

// Voices for something at x in a 3D picture, 0 in the middle. player: 0 Mario, 1 Luigi...; voiceID: Sound::VoiceID,
// Mario's.
s32 getPan3D(fx32 x);
void playVoice3D(s32 player, s32 voiceID, fx32 x);

}
