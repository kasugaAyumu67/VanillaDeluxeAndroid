#pragma once

#include "Game/Stage.hpp"
#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"
#include "System/Save.hpp"

// What the lower screen shows of a stage: how far the players are, lives, score, star coins and the item to touch. In
// Mario vs. Luigi it also leads from one game to the next.
class StageHUD {
public:
    typedef void (StageHUD::*Function)();
    typedef void (StageHUD::*PlayerFunction)(s32 playerID);

    enum State {
        PLAYING,
        SLIDES_AWAY,                // a game of Mario vs. Luigi is over
        BUTTON_COMES,
        BUTTON_WAITS,
        BUTTON_GOES_DOWN,
        BUTTON_COMES_UP,
        NEXT_GAME,
        MATCH_OVER,
        STATE_COUNT
    };

    enum ItemState {
        ITEM_RESTS,
        ITEM_WOBBLES,               // three pictures
        ITEM_GOES_DOWN = 4,         // it was touched
        ITEM_COMES_UP,
        ITEM_TURNS_READY,
        ITEM_FLIES,                 // up to the player
        ITEM_APPEARS,               // a new one
        ITEM_SETTLES,
        ITEM_STATE_COUNT
    };

    enum ThemeStep {                // the picture behind it all changes behind a mosaic
        THEME_STAYS,
        THEME_BLURS,
        THEME_CHANGES,
        THEME_SHARPENS
    };

    enum FlagState {                // the checkpoint's flag on the strip
        FLAG_ABSENT,
        FLAG_FALLS,
        FLAG_STANDS
    };

    // The star that is to be taken in Mario vs. Luigi. When it appears it beats a few times.
    struct BigStar {
        Vec2 scale;
        u16 angle;
        bool shown;
        u8 beats;                   // left
    };
    CHECK_SIZEOF(BigStar, 0x10);

    enum Node {                     // of the world map, those without a number or a letter
        NODE_GHOST_HOUSE = 12,
        NODE_TOWER,
        NODE_FORTRESS,
        NODE_PIPE,
        NODE_WARP_CANNON,
        NODE_TOWER2 = 21,
        NODE_CASTLE
    };

    enum { STAR_COIN_COUNT = 3 };
    enum { STAR_COIN_ABSENT = 0, STAR_COIN_RESTS = 0xFF };      // starCoinFrames, else a frame of the beat

    fx32 flagY;                     // upward from its place it is less than 0
    s32 flagTime;                   // since it began to fall or bounced
    s32 flagPixelY;
    fx32 itemX[2];                  // where the item gets into the stage
    fx32 itemY[2];
    s32 touchHintTimer[2];
    u32 unk28[2];
    s32 itemSpin[2];                // of the one that flies
    u16 itemObjectID[2];
    u32 itemSettings[2];
    u32 livesDigits[2];             // four bits for each digit; nothing reads these
    u32 unk4C[4];
    u32 scoreDigits[2];
    u8 livesDigitCount[2];
    u8 unk66[4];
    u8 scoreDigitCount[2];
    u8 themeStep;                   // ThemeStep
    u8 themeTimer;
    u8 themeMosaic;
    u8 windowFrame;                 // of the ghost house on the strip
    u8 windowTimer;
    u8 lightStep;
    u8 lightTimer;
    u8 flagState;                   // FlagState
    u8 flagBounces;
    Vec2 slide[2];                  // how far the lower screen is from its place, x to the left
    Vec2 buttonOffset[2];           // of the button for the next game
    s16 timer[2];                   // of the state
    u8 state[2];                    // State
    u8 shownWins[2];
    bool itemShown[2];
    u8 buttonPalette[2];
    BigStar bigStar;
    Vec2 starCoinScale[STAR_COIN_COUNT];
    s32 starCoinFrames[STAR_COIN_COUNT];
    u8 starCoinBeats[STAR_COIN_COUNT];

    StageHUD();
    virtual ~StageHUD();

    void updateBigStar();
    void resetBigStar();
    bool updateFlagFall();          // true when it stands
    void updateGhostHouse();
    void loadItemPalettes();
    bool canUseItem(s32 playerID);

    void loadTheme();
    void sharpenTheme();
    void changeTheme();
    void blurTheme();
    void updateTheme();

    static s32 getFlagX();          // on the lower screen, in pixels

    void renderButton(s32 playerID);
    void renderBigStar(s32 x, s32 y);
    void renderPlayer(s32 playerID, s32 x, s32 y);
    void renderBattleProgress(s32 x, s32 y);
    void renderBattle(s32 playerID);
    void renderItem(s32 playerID);
    void renderStarCoins();
    void renderScore();
    void renderLives();
    void renderProgress();
    void renderStageNumber();
    void renderSinglePlayer(s32 playerID);

    static void giveCoinReward(s32 playerID);       // for enough coins in Mario vs. Luigi: an item from above

    // Now or in an earlier run.
    static bool hasStarCoin(s32 index)
    {
        return (Stage::starCoins & 1 << index) != 0 || Save::isStarCoinCollected(index);
    }
    void updateNumbers(s32 playerID);

    // What follows when the time of an item's state is up.
    void settleItem(s32 playerID);
    void spawnItem(s32 playerID);
    void letItemFly(s32 playerID);
    void readyItem(s32 playerID);
    void releaseItem(s32 playerID);
    void restItem(s32 playerID);
    void showTouchHint(s32 playerID);
    void advanceItem(s32 playerID);

    // What the item looks like in a state.
    void scaleSettlingItem(s32 playerID);
    void scaleAppearingItem(s32 playerID);
    void moveFlyingItem(s32 playerID);
    void scaleReadyItem(s32 playerID);
    void scaleReleasedItem(s32 playerID);
    void scalePressedItem(s32 playerID);
    void scaleRestingItem(s32 playerID);
    void updateItem(s32 playerID);

    u8 countDigits(u32 number);
    u32 toDigits(u32 number);

    void renderMatchOver(s32 playerID);
    void renderNextGame(s32 playerID);
    void renderButtonUp(s32 playerID);
    void renderButtonDown(s32 playerID);
    void renderButtonWaiting(s32 playerID);
    void renderButtonComing(s32 playerID);
    void renderSlidingAway(s32 playerID);
    void renderPlaying(s32 playerID);
    void render(s32 playerID);

    static void giveItem(s32 playerID, u8 powerup);

    void updateMatchOver(s32 playerID);
    void updateNextGame(s32 playerID);
    void updateButtonUp(s32 playerID);
    void updateButtonDown(s32 playerID);
    void updateButtonWaiting(s32 playerID);
    void updateButtonComing(s32 playerID);
    void updateSlidingAway(s32 playerID);
    void updatePlaying(s32 playerID);
    void update(s32 playerID);
    void create(s32 playerID);

    enum { THEME_CHANGED = 0x80 };
    static u8 theme;                // MainSave::bottomScreenTheme, with THEME_CHANGED when another one was chosen
    static u8 newStarCoins;         // taken in this frame, bits
    static u16 itemAngles[2];
    static s32 flagArrives;         // the checkpoint has been reached: its flag appears
    static s32 itemOffsetY[2];      // pixels
    static s32 itemStates[2];       // ItemState
    static s32 itemTimers[2];
    static fx32 lastProgress[2];    // where the players were when they were on their way for the last time

    static Vec2 itemScales[2];
    static Vec2 restingItemScales[4];       // by ItemState

    static const u16 windowTiles[4];
    static const u16 itemObjectIDs[5];      // by inventory powerup, from 1
    static const u32 itemSpawnSettings[5];
    static const u16 rewardObjectIDs[6];
    static const u32 rewardSettings[6];
    static const s32 flagBounceSpeeds[3];
    static const u32 themeFiles[5];
    static const u8 lightColors[28];        // of the backgrounds' palette
    static const fx32 starCoinBeat[20];     // the star coins' scale

    // How likely the rewards are, 16 for all of them together: each number is the sum up to its own.
    typedef s32 RewardChances[6];
    static const RewardChances evenChances;
    static const RewardChances aheadChances3[2];    // of 3 stars to win; by how many stars the player is ahead
    static const RewardChances behindChances3[2];
    static const RewardChances aheadChances5[3];
    static const RewardChances aheadChances10[3];
    static const RewardChances behindChances5[3];
    static const RewardChances behindChances10[3];

    // Pictures and where the layouts have them.
    static GXOamAttr* framePictures[2];             // the second one for Mario vs. Luigi
    static GXOamAttr* livesPictures[2];             // by luigiMode
    static s32 frameObjects[2];                     // the layouts' objects for them
    static GXOamAttr* battleHeadPictures[2];        // by Character
    static GXOamAttr* headPictures[2];              // by luigiMode
    static u32 powersOfTen[7];
    static GXOamAttr* itemPictures[12];             // by inventory powerup, and again for Mario vs. Luigi
    static s32 itemObjects[12];
    static GXOamAttr* nodePictures[24];             // by number, or by Node
};
CHECK_SIZEOF(StageHUD, 0xF8);

// The pictures of the single player's lower screen (ov054)...
namespace StagePictures {

extern GXOamAttr touch[];               // "Touch!"
extern GXOamAttr frame[];               // around the item
extern GXOamAttr challenge[];           // of a secret challenge course: only this way
extern GXOamAttr starCoin[];
extern GXOamAttr checkpointFlag[];
extern GXOamAttr world[];               // the letter and the dash
extern GXOamAttr marioHead[];
extern GXOamAttr luigiHead[];
extern GXOamAttr noItem[];
extern GXOamAttr superMushroom[];
extern GXOamAttr fireFlower[];
extern GXOamAttr blueShell[];
extern GXOamAttr miniMushroom[];
extern GXOamAttr megaMushroom[];
extern GXOamAttr one[];
extern GXOamAttr two[];
extern GXOamAttr three[];
extern GXOamAttr four[];
extern GXOamAttr five[];
extern GXOamAttr six[];
extern GXOamAttr seven[];
extern GXOamAttr eight[];
extern GXOamAttr letterA[];
extern GXOamAttr letterB[];
extern GXOamAttr letterC[];
extern GXOamAttr ghostHouse[];
extern GXOamAttr tower[];
extern GXOamAttr fortress[];
extern GXOamAttr pipe[];
extern GXOamAttr warpCannon[];
extern GXOamAttr tower2[];
extern GXOamAttr castle[];
extern GXOamAttr unknownNode[];

// These change with the numbers.
extern GXOamAttr score[];
extern GXOamAttr marioLives[];
extern GXOamAttr luigiLives[];
extern GXOamAttr* digits[10];

}

// ...and of the one in Mario vs. Luigi (ov052).
namespace BattlePictures {

extern GXOamAttr star[];
extern GXOamAttr touch[];
extern GXOamAttr frame[];
extern GXOamAttr button[];
extern GXOamAttr marioHead[];
extern GXOamAttr luigiHead[];
extern GXOamAttr noItem[];
extern GXOamAttr superMushroom[];
extern GXOamAttr fireFlower[];
extern GXOamAttr blueShell[];
extern GXOamAttr miniMushroom[];
extern GXOamAttr megaMushroom[];

}
