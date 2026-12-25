#pragma once

#include "Graphics/Particle.hpp"
#include "Minigame/Camera.hpp"
#include "Minigame/GameList.hpp"
#include "Minigame/GameScene.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/VersusEndSequence.hpp"

namespace Minigame {

#define VERSUS_PICTURE_COUNT 31
#define VERSUS_DIGIT_PICTURE_COUNT 100

// ov129: a game for several players. The common part: the video memory with the common sprites, whose turn it is first and
// what comes after a game. Every console plays the same game with everybody's input (Touch::consoles), so nothing may depend
// on Net::localAid but what gets shown and heard, and random numbers come from Net::getRandom().
//
// What a game overrides, in the order it is called:
//   onCreate()             loads its files after setupDisplay(), onDestroy() frees them
//   restart(step)          sets up a new game or the next round; step: the VersusEndSequence::Step before it, NONE at first
//   onUpdate(), onRender() every frame
//   isEndingDone(step)     true once its own end is over
//   commitFrame()          in the vertical blank: what has to go to the hardware
// A game calls startEndSequence() when a round or the whole game is over. The files' numbers from 0xCC00 on are those of the
// game's archives (GameProfile::archives), which are already there. gameLevel: how many rounds, for the games with rounds.
class VersusGame : public GameScene {
public:
    // Pictures of the common sprites (FILE_VERSUS_SPRITE_TILES), which every game has from tile 0x200 on, palettes 8 to 15.
    enum Picture {
        METERS,                         // a small m
        CROSS,                          // for a miss
        COIN,
        TIME,                           // "Time"
        POINTS,                         // "Score"
        RED_POINTS,
        HIGH_SCORE,
        STAR,
        RED_PLUS,                       // the signs: the colors of the small digits
        GREEN_PLUS,
        YELLOW_PLUS,
        BLUE_PLUS,
        ORANGE_PLUS,
        WHITE_PLUS,
        RED_MINUS,
        GREEN_MINUS,
        YELLOW_MINUS,
        BLUE_MINUS,
        ORANGE_MINUS,
        WHITE_MINUS,
        TOUCH,                          // a console with a stylus
        TOUCH_PRESSED,
        RED_ND,                         // "nd"
        YELLOW_TIMES,                   // x
        WHITE_TIMES,
        YELLOW_MINUTE,                  // '
        YELLOW_SECOND,                  // "
        WHITE_MINUTE,
        WHITE_SECOND,
        EQUALS,
        HAND
    };

    enum Digits {                       // the first of ten in digitPictures[]. The players are red, green, yellow and blue
        YELLOW_DIGITS = 0,              // 16 pixels high and as far apart
        WHITE_SMALL_DIGITS = 10,        // 8 pixels wide
        RED_DIGITS = 20,
        RED_SMALL_DIGITS = 30,
        BLUE_DIGITS = 40,
        YELLOW_SMALL_DIGITS = 50,
        WHITE_DIGITS = 60,
        BLUE_SMALL_DIGITS = 70,
        GREEN_DIGITS = 80,
        GREEN_SMALL_DIGITS = 90
    };

    enum Alignment { CENTERED, RIGHT_ALIGNED, LEFT_ALIGNED };       // what x is: the middle of the number, the last, the
                                                                    // first digit
    VersusEndSequence endSequence;
    s32 unkB4;                          // 0
    s32 unkB8;                          // 0
    u8 firstPlayer;                     // a random one, for the games with turns; not from the number of the round

    VersusGame();
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual bool preRender();
    virtual ~VersusGame();

    virtual bool endFrame();            // these four: true
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();
    virtual void leave();               // to the menu
    virtual s32 get3DMode();            // NO_3D

    virtual bool isPaused();            // false: there is no pause. The 3D pictures would stay
    virtual void showResults();         // called at the end of the end sequence: SCENE_RESULTS
    virtual void setupDisplay();        // video memory and graphics modes, loads the common sprites; called by preCreate()
    virtual void onDisplaySetup();      // empty; nobody calls it

    // The current game, NULL without one. These functions are for whatever belongs to a game.
    static VersusGame* current;

    static void startEndSequence(s32 step);     // VersusEndSequence::Step

    // The players (0 to 3) in an order that changes in every frame, so that nobody has an advantage when two touch the same
    // thing at the same time: go through 0 to 3 and handle the input of the player that this returns.
    static s32 getPlayerInOrder(s32 index);

    // ---------------------------------------------------------------- drawing
    // side: ScreenSide. digits: Digits. align: Alignment.

    void drawTouchHint(s32 x, s32 y);           // blinks

    static void drawCoin(s32 x, s32 y, s32 side, s32 priority);
    static void drawTime(s32 seconds);          // "Time" in the middle at the top of the upper screen
    static void drawPlayerName(s32 player, s32 x, s32 y, s32 side, s32 priority);       // "P1"
    static void drawRound(s32 round, s32 x, s32 y, s32 side, s32 priority);     // from 0: "Round 1/3", see gameLevel

    // Numbers of up to six digits, 8 pixels for each: the small digits of the same color for those of 16 pixels.
    static void drawSmallNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits);
    static void drawNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, s32 align, s32 digits);    // 16 pixels each
    // Of up to four digits, 32 pixels for each, in the middle of x. scale: how far their pixels are apart, FX32(0.5) for
    // twice the size.
    static void drawLargeNumber(s32 x, s32 y, s32 number, s32 side, s32 priority, fx32 scale, u16 angle, s32 digits);

    static const GXOamAttr* const pictures[VERSUS_PICTURE_COUNT];               // see Picture
    static const GXOamAttr* const digitPictures[VERSUS_DIGIT_PICTURE_COUNT];    // see Digits
    static const GXOamAttr* const roundPictures[3];     // "Round /3", "Round /5", "Round /7"
    static const GXOamAttr* const placePictures[4];     // "1st" to "4th"
    static const GXOamAttr* const bracketPictures[4];   // "[" in white and yellow, "]" in white and yellow

    static s32 playerOrder[4];
};
CHECK_SIZEOF(VersusGame, 0xC0);

// VersusGame::Digits in a player's color.
inline s32 getPlayerDigits(s32 player)
{
    switch (player) {
    case 0:
        return VersusGame::RED_DIGITS;
    case 1:
        return VersusGame::GREEN_DIGITS;
    case 2:
        return VersusGame::YELLOW_DIGITS;
    case 3:
        return VersusGame::BLUE_DIGITS;
    default:
        return VersusGame::WHITE_DIGITS;
    }
}

// 0 to count - 1, the same on all consoles.
inline u32 getSharedRandomBelow(u32 count) { return (Net::getRandom() >> 16 & 0x7FFF) * count >> 15; }

// One with a 3D picture on one screen.
class VersusGame3D : public VersusGame {
public:
    Camera camera;
    Particle::Handler particles;

    VersusGame3D() {}
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual bool preRender();
    virtual ~VersusGame3D() {}
    virtual s32 get3DMode();            // SINGLE_3D
    virtual void setupDisplay();

    // The background of the games with cards, on BG3.
    static void loadCasinoBackground();         // the lower screen's
    static void loadCasinoBackgroundAbove();
};
CHECK_SIZEOF(VersusGame3D, 0x97C);

// One with 3D pictures on both screens. The 3D engine draws one of them in each frame, by turns; the other screen shows
// what was captured a frame ago, on 12 sprites or a background. Only the main engine's sprites can be used.
class VersusGameDouble3D : public VersusGame {
public:
    s32 unkC0;
    s32 unkC4;
    Camera cameras[4][2];               // each player's, for the lower and the upper screen: only those of this console's
    Particle::Handler particles;        // player are used
    s32 unkEFC;                         // 0
    s32 pictureCaptured;                // the lower screen has had its first picture

    VersusGameDouble3D();
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual void postDestroy(BaseReturnState state);
    virtual bool preUpdate();
    virtual bool preRender();
    virtual void postRender(BaseReturnState state);
    virtual ~VersusGameDouble3D();
    virtual bool commitFrame();
    virtual bool onVBlank();
    virtual s32 get3DMode();            // DOUBLE_3D
    virtual void setupDisplay();

    static void setupCaptureSprites();
    static void showLowerPicture();     // the main engine on the lower screen, captures it for the next frame
    static void showUpperPicture();
    static void showAllSprites();       // the end of mainSpritesOnly

    // player: 0xFF for this console's.
    static Camera* getLowerCamera(u8 player)
    {
        return player == 0xFF ? lowerCamera : &((VersusGameDouble3D*)current)->cameras[player][0];
    }
    static Camera* getUpperCamera(u8 player)
    {
        return player == 0xFF ? upperCamera : &((VersusGameDouble3D*)current)->cameras[player][1];
    }

    static Camera* lowerCamera;         // of this console's player
    static Camera* upperCamera;
    static Camera* currentCamera;       // for screen3D
    static void* spriteTiles;           // the files of the common sprites
    static u16* spritePalette;
    static GXOamAttr captureSprites[SPRITE_COUNT];
};
CHECK_SIZEOF(VersusGameDouble3D, 0xF04);

// Sounds for something at x in a 3D picture, 0 in the middle. Those of the games in ov128 have other names.
namespace VersusSound {

s32 getPan3D(fx32 x);
void playSFX3D(u32 sfxID, fx32 x);
void playSFX3D(u32 sfxID, fx32 x, s32 pitch);           // pitch: 64ths of a semitone
void playVoice3D(s32 player, s32 voiceID, fx32 x);      // voiceID: VOICE_..._S0 (SoundIDs.hpp), Mario's

}
}
