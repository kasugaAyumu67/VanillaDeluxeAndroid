#pragma once

#include "Math/Vec.hpp"
#include "Minigame/ScreenPicture.hpp"

namespace Minigame {

#define MAX_BANNERS 6
#define BANNER_MAX_SPRITES 32

// ov127: the texts that come up in the games, such as "Game Over", and the two buttons after a game. A game only calls the
// functions below the class. Their graphics go into the last part of the video memory for sprites, where there is room for
// one tall text, one tall one or two others at a time, and the "Quit" button.
class Banner {
public:
    typedef void (Banner::*Function)();

    enum Kind {
        PLAY_AGAIN_BUTTON,
        QUIT_BUTTON,                    // the tiles of both "Quit" are the game's own, always there
        QUIT_BUTTON_2,
        CLEAR,
        GOAL,
        HIGH_SCORE,
        PERFECT,
        SMALL_HIGH_SCORE,
        GAME_OVER,
        YOU_WIN,
        YOU_LOSE,
        TOO_BAD,
        DRAW,
        START,
        LEVEL,                          // with GameScene::score + 1 behind it
        TIMES_UP,
        LOVES_ME,
        REALLY_LOVES_ME_NOT,
        REALLY_LOVES_ME,
        LOVES_ME_NOT,
        WHICH_CARD,                     // "Which card will you play?"
        PASS,
        OUT,
        NO_PLAYABLE_CARDS,
        FINISH,
        WHO_WILL_START,
        REMAINING_BLOCKS,               // "Remaining blocks with coins:"
        BLOW,
        TURN,                           // "It's your turn", one for each of the four players; the other consoles say whose
        ROUND = 32,                     // 1 to 7
        JUNK = 39,                      // the hands of Picture Poker, from the worst to the best
        ONE_PAIR,
        TWO_PAIRS,
        THREE_OF_A_KIND,
        FULL_HOUSE,
        FOUR_OF_A_KIND,
        FIVE_OF_A_KIND,
        WINNERS,                        // "P1 & P2 Win!": bannerWinners
        KIND_COUNT,
        NO_KIND = KIND_COUNT,           // free
        ALL_KINDS = KIND_COUNT          // for removeBanners()
    };

    enum Motion {
        STILL,
        FROM_ABOVE,                     // 4 pixels per frame
        FROM_BELOW,
        FROM_LEFT,                      // bannerSpeed pixels per frame; what a button needs to become active
        FROM_RIGHT,
        GROW_SPARKLE,                   // jumps up to its size, then a wave goes through the letters again and again. In the
                                        // one player action games it throws sparks
        GROW_LARGE_SPARKLE,             // the same, but larger
        SHRINK_ROCK,                    // comes twice as large, then rocks to and fro
        GROW,                           // GROW_SPARKLE without sparks
        GROW_SPARKLE_2,
        SHRINK_ROCK_2,
        SPREAD_SPARKLE,                 // comes from the middle of the screen, the letters move apart; then sparks and a wave
        DROP_ROCK,                      // waits, falls from the upper screen, then rocks
        LEVEL_NUMBER,                   // for LEVEL
        SLIDE_IN,                       // from the right, bannerSpeed pixels per frame, not for buttons
        BOUNCE_IN,                      // onto the lower screen from above, and hops
        USUAL_MOTION                    // the one that goes with the kind
    };

    Function updateFunction;
    Function drawFunction;              // NULL: just the picture
    Vec2s position;                     // in pixels, for the drawing functions of ScreenPicture.hpp
    Vec2s target;
    s32 priority;
    s32 side;                           // ScreenSide
    s32 kind;                           // Kind
    fx32 time;                          // in frames, for the motion
    fx32 endTime;
    s16 spriteCount;                    // of the text itself; with WINNERS more follow it:
    s16 nameSpriteCounts[4];            // of "P1" to "P4", only set for the winners
    s16 unk36[2];
    s16 andSpriteCount;                 // of the "&"
    s16 commaSprite;                    // where the comma is
    s16 motion;                         // Motion
    s16 tileSlot;                       // where the graphics are; tall ones have 0 or both 1 and 2
    u8 visible;
    u8 arrived;                         // a button: it can be touched
    u8 tall;
    GXOamAttr sprites[BANNER_MAX_SPRITES];

    Banner();                           // free
    ~Banner();

    bool isPlayerTurn() const { return kind >= TURN && kind < TURN + 4; }

    void setup(s32 kind, s32 x, s32 y, s32 side, s32 priority, s16 motion);
    void remove();
    void update();
    void draw();

    void press();                       // the button
    bool isPressDone();                 // the button has been down for a moment

    void drawPicture();
    void drawButton();
    void drawPressedButton();
    void drawTurn();
    void drawWinners();
    void updatePress();

    // The functions of the motions: start, update and draw.
    void startFromAbove();
    void updateFromAbove();
    void startFromBelow();
    void updateFromBelow();
    void startFromLeft();
    void updateFromLeft();
    void startFromRight();
    void updateFromRight();
    void startGrowSparkle();
    void updateGrow();
    void drawGrow();
    void drawGrowLarge();
    void drawGrow2();
    void startGrow();
    void startShrinkRock();
    void updateShrinkRock();
    void drawShrinkRock();
    void drawShrinkRock2();
    void startSpread();
    void updateSpread();
    void drawSpread();
    void startWave();
    void updateWave();
    void drawWave();
    void startDrop();
    void updateDrop();
    void startRock();
    void updateRock();
    void drawRock();
    void startLevel();
    void drawLevel();
    void startSlideIn();
    void updateSlideIn();
    void startBounceIn();
    void updateBounceIn();
    void drawBounceIn();

    static bool isSlotUsed(s32 side, s32 slot);
    static void useSlot(s32 side, s32 slot);
    static void freeSlot(s32 side, s32 slot);
};
CHECK_SIZEOF(Banner, 0x148);

inline bool isSet(const Banner::Function& function) { return *(const u32*)&function != 0; }

extern Banner banners[MAX_BANNERS];
extern s16 bannerSpeed;                 // of those that come from the side; initBanners() makes it 16
extern s32 buttonsEnabled;              // false from the touch of a button on; true again after "Play Again"
extern s32 quitPressed;                 // "Quit" was touched: the game doesn't have to do anything more
extern u32 bannerWinners;               // the players that WINNERS names, bits; set it before showBanner()

void initBanners();                     // as a game begins; removes all banners and sparks
void updateBanners();
void drawBanners();

// Shows a text in the middle of x and y. side: ScreenSide. Nothing happens when there are six banners or no more room for its
// graphics.
void showBanner(s32 kind, s32 x, s32 y, s32 side, s32 priority, s16 motion);
void removeBanners(s32 kind);           // all of a kind, or ALL_KINDS
void setBannerVisible(s32 kind, bool visible);
bool isButtonPressed(s32 kind);         // call it every frame: true once, after the button has gone down

// "P1" to "P4" in small letters, and a fifth picture for no player.
extern GXOamAttr* playerNamePictures[5];

// The rest is for Banner itself.
enum WinnerPicture { WINNERS_WIN, WINNER_WINS, WINNER_NAMES, WINNER_AND = 6, WINNER_COMMA, WINNER_PICTURE_COUNT };

extern GXOamAttr* bannerPictures[Banner::KIND_COUNT];
extern GXOamAttr* buttonPictures[4];                    // each button up and down
extern GXOamAttr* turnPictures[4];                      // for the player whose turn it is
extern GXOamAttr* otherTurnPictures[4];                 // for the others; a name goes to its left end
extern GXOamAttr* winnerPictures[WINNER_PICTURE_COUNT];
extern const void* bannerTiles[Banner::KIND_COUNT];     // compressed

}
