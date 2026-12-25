#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"
#include "System/Touch.hpp"

namespace Minigame {

// Where the floors are, in pixels on both screens (each function of the game has a list of its own).
#define COINCENTRATION_FLOORS { -168, -108, -48, 48, 112, 176 }
#define COINCENTRATION_GRAVITY FX32(0.25)

// Object 365, ov129: Coincentration for several players. Wario punches his bag, and 16, 28 or 40 coins fall over the floors
// of the upper screen and roll into the brick blocks on the lower one. Then the players take turns: each one touches a block
// and gets a point for every coin in it, or loses two if there is none, or passes. It ends once no coins are left. The same
// game for one player is Coincentration in ov128.
class VersusCoincentration : public VersusGame {
public:
    typedef void (VersusCoincentration::*StateFunction)();
    typedef void (VersusCoincentration::*IndexFunction)(s32 index);

    enum {
        COIN_COUNT = 40,
        BLOCK_COUNT = 24,
        BLOCK_ROWS = 3,
        BLOCK_COLUMNS = 8,
        PIECE_COUNT = 32,
        MINUS_POINTS_COUNT = 16,
        FLOOR_COUNT = 6,                // for the coins: three without blocks on the upper screen, three with them
        LOST_POINTS = 2,                // for a block without coins
        ABOVE_SCREEN = -240             // where the coins begin and the bag goes to
    };

    enum State {
        WARIO_COMES,                    // up to his punch, which goes on to the next one
        COINS_FALL,
        PLAY,
        GAME_ENDS,                      // the last coins fly to the player's score
        RESULT,
        SHOW_BLOCKS,                    // no blocks anymore; the end sequence
        STATE_COUNT
    };

    enum TurnState {
        PLAYER_CHOOSES,
        PLAYER_HAS_CHOSEN,
        TURN_OVER                       // a moment later it's the next player's turn
    };

    enum CoinState {
        COIN_WAITS,
        COIN_BOUNCES,                   // from floor to floor
        COIN_ROLLS,                     // on its last floor, until there is a block with room
        COIN_DROPS,                     // into the block
        COIN_INSIDE,                    // or gone
        COIN_JUMPS_OUT,                 // of a touched block
        COIN_STATE_COUNT
    };

    enum BlockState {
        BLOCK_CLOSED,
        BLOCK_BOUNCES,                  // once for each coin
        BLOCK_IS_EMPTIED,
        BLOCK_WITHOUT_COINS,            // broken
        BLOCK_EMPTY,
        BLOCK_STATE_COUNT
    };

    enum BlockTiles {                   // how the background shows a block
        WHOLE_BLOCK,                    // 1 to 5: a gleam goes over it; nothing starts that
        BLOCK_GLEAM_END = 6,
        NO_BLOCK = 9                    // drawn as a sprite, or gone
    };

    enum WarioState { WARIO_WAITS, WARIO_PUNCHES, WARIO_LAUGHS, WARIO_STANDS, WARIO_FAINTS, WARIO_STATE_COUNT };

    enum BagState {
        BAG_LIES,
        BAG_FLIES,                      // up, out of the screen
        BAG_AWAY,
        BAG_FALLS,                      // like the coins, and out of the screen at the bottom
        BAG_STATE_COUNT
    };

    enum CoinAmount { FEW_COINS, MORE_COINS, ALL_COINS, COIN_AMOUNT_COUNT };    // up to 3, 4 or 6 in a block

    struct Coin {
        fx32 x;                         // pixels, on both screens
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 timer;                      // COIN_WAITS
        u16 pictureTimer;
        u8 floor;                       // the last one, 3 to 5
        u8 state;                       // CoinState
        u8 visible;
        u8 active;
        u8 picture;                     // of coinPictures[]
        u8 bounces;                     // that are left on this floor
        u8 bounceFloor;
        u8 block;
        u8 player;                      // who has got it
        u8 unk1D[3];
    };
    CHECK_SIZEOF(Coin, 0x20);

    struct Block {
        fx32 x;                         // pixels on the lower screen
        fx32 y;
        fx32 startY;                    // BLOCK_BOUNCES
        fx32 speedY;
        u16 timer;                      // BLOCK_IS_EMPTIED, BLOCK_WITHOUT_COINS
        u16 tilesTimer;
        u8 state;                       // BlockState
        u8 present;
        u8 visible;                     // as a sprite
        u8 coins;                       // that fell into it
        u8 blocked;                     // none may fall into it: two of every row
        u8 touched;                     // never set
        u8 coinsOut;
        u8 player;                      // who touched it
        u8 tiles;                       // BlockTiles
        u8 unk1D;                       // 0
        u8 unk1E[2];
    };
    CHECK_SIZEOF(Block, 0x20);

    struct Piece {                      // a burst instead of a broken block
        fx32 x;
        fx32 y;
        u8 unk8[8];
        u16 timer;
        u16 picture;                    // of brickPiecePictures[]
        u8 active;
        u8 visible;
        u8 unk16[2];
    };
    CHECK_SIZEOF(Piece, 0x18);

    struct Number {                     // in the place of an empty block: how many coins were in it
        fx32 x;
        fx32 y;
        s16 delay;
        u16 number;
        u8 active;
        u8 visible;
        u8 player;                      // whose coins; not used
        u8 unkF;
    };
    CHECK_SIZEOF(Number, 0x10);

    struct Wario {
        fx32 x;                         // pixels on the upper screen
        fx32 y;
        u16 timer;
        u16 stepTimer;
        u8 active;
        u8 state;                       // WarioState
        u8 visible;
        u8 picture;                     // of warioPictures[]
        u8 step;                        // of the state's animation
        u8 unk11[3];
    };
    CHECK_SIZEOF(Wario, 0x14);

    struct Bag {
        fx32 x;                         // pixels on both screens
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 angle;
        u16 timer;
        u8 active;
        u8 visible;
        u8 picture;                     // of bagPictures[]
        u8 state;                       // BagState
        u8 bounces;                     // like a coin's
        u8 bounceFloor;
        u8 unk1A[2];
    };
    CHECK_SIZEOF(Bag, 0x1C);

    struct MinusPoints {                // "-2" at a block without coins
        fx32 x;
        fx32 y;
        fx32 speedY;                    // not used
        s16 timer;
        u8 unkE[2];
        u8 active;
        u8 visible;
        u8 step;                        // 0, 1: it waits; 2: the points go away
        u8 player;
        u8 left;                        // points that the player hasn't lost yet
        u8 stepTimer;
        u8 unk16[2];
    };
    CHECK_SIZEOF(MinusPoints, 0x18);

    struct PassButton {                 // each console's; its picture is the background BG0
        u16 x;
        u16 y;
        u8 active;
        u8 unk5;                        // like active
        u8 pressed;
        u8 timer;                       // since it was pressed
    };
    CHECK_SIZEOF(PassButton, 8);

    struct TouchMark {                  // the name of the player who has touched a block, for the others
        u16 x;
        u16 y;
        u8 active;                      // the player is there
        u8 visible;
        u8 unk6[2];
    };
    CHECK_SIZEOF(TouchMark, 8);

    u8 unkC0[0x40];
    VersusScoreboard scoreboard;
    StarterRoulette starterRoulette;
    Coin fallingCoins[COIN_COUNT];
    Block blocks[BLOCK_COUNT];
    Piece pieces[PIECE_COUNT];
    Number numbers[BLOCK_COUNT];
    Wario wario[1];
    Bag bag[1];
    MinusPoints minusPoints[MINUS_POINTS_COUNT];
    PassButton passButtons[Touch::CONSOLE_COUNT];
    TouchMark touchMarks[Touch::CONSOLE_COUNT];
    s32 state;                          // State
    s32 timer;
    s32 blocksLeft;                     // with coins
    s32 endTimer;                       // GAME_ENDS
    u16 shakeTimer;                     // Wario's blow shakes the upper screen
    u16 unk1092;
    u8 showsBlocksLeft;
    u8 unk1095;
    u8 warioFainted;                    // he doesn't laugh anymore
    u8 player;                          // whose turn it is
    u8 turnState;                       // TurnState
    u8 turnTimer;
    u8 passCount;                       // one after the other
    u8 coinAmount;                      // CoinAmount
    u8 coinsReleased;

    VersusCoincentration() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~VersusCoincentration();
    virtual void restart(s32 step);

    void reset();

    // ---------------------------------------------------------------- the states

    void updateNothing();               // WARIO_COMES
    void updateCoinsFall();
    void updatePlay();
    void updateGameEnds();
    void updateResult();
    void updateShowBlocks();

    void updateFallingCoins();          // goes on to PLAY when all are in the blocks

    // ---------------------------------------------------------------- the turns

    void resetTurn();
    void updateTurn();
    bool isInterrupted();               // false

    void showPassButtons();
    void hidePassButtons();
    void updatePassButtons();
    void drawPassButton();

    void setupTouchMarks();
    void resetTouchMarks();
    void showTouchMark(s32 player);
    void hideTouchMark(s32 player);
    void drawTouchMarks();

    void startMinusPoints(fx32 x, fx32 y, s32 player);
    void resetMinusPoints();
    void updateMinusPoints();
    void drawMinusPoints();

    // ---------------------------------------------------------------- the coins

    void releaseCoins();
    void animateCoin(s32 index);
    void keepCoinInside(s32 index);     // turns it around at the edges of the screen
    void drawFallingCoins();

    void updateCoinWaits(s32 index);
    void updateCoinBounces(s32 index);
    void updateCoinRolls(s32 index);
    void updateCoinDrops(s32 index);
    void updateCoinInside(s32 index);
    void updateCoinJumpsOut(s32 index);

    // ---------------------------------------------------------------- the blocks

    void setupBlocks();
    void updateBlocks();
    void drawBlocks();                  // as sprites while they bounce
    void drawBlockTiles(s32 index);
    void drawEmptyBlockTiles(s32 index);        // in the player's color
    void throwCoinOut(s32 index);

    void updateBlockClosed(s32 index);
    void updateBlockBounces(s32 index);
    void updateBlockIsEmptied(s32 index);
    void updateBlockWithoutCoins(s32 index);
    void updateBlockEmpty(s32 index);

    void startPiece(s32 block);
    void updatePieces();
    void drawPieces();

    void startNumber(s32 block);
    void updateNumbers();
    void drawNumbers();

    // ---------------------------------------------------------------- Wario and his bag

    void setupWario();
    void removeWario();
    void updateWario();
    void drawWario();                   // and the number of blocks that are left
    void makeWarioLaugh();
    void makeWarioFaint();

    void updateWarioWaits(s32 index);
    void updateWarioPunches(s32 index);
    void updateWarioLaughs(s32 index);
    void updateWarioStands(s32 index);
    void updateWarioFaints(s32 index);

    void setupBag();
    void removeBag();
    void updateBag();
    void drawBag();
    void punchBag();

    void updateBagLies(s32 index);
    void updateBagFlies(s32 index);
    void updateBagAway(s32 index);
    void updateBagFalls(s32 index);

    // ---------------------------------------------------------------- the rest

    void updateShake();
    void drawHint();

    static Object* create();

    static const u32 archives[];
    static const StateFunction stateFunctions[STATE_COUNT];
    static const IndexFunction coinFunctions[COIN_STATE_COUNT];
    static const IndexFunction blockFunctions[BLOCK_STATE_COUNT];
    static const IndexFunction warioFunctions[WARIO_STATE_COUNT];
    static const IndexFunction bagFunctions[BAG_STATE_COUNT];
};
CHECK_SIZEOF(VersusCoincentration, 0x10A0);

extern GameProfile versusCoincentrationProfile;

}
