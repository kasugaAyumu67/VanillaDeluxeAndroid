#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/OnePlayerGame.hpp"

namespace Minigame {

// Where the floors are, in pixels on both screens (each function of the game has a list of its own).
#define COINCENTRATION_FLOORS { -168, -108, -48, 48, 112, 176 }
#define COINCENTRATION_GRAVITY FX32(0.25)

// Object 348, ov128: Coincentration. Wario punches his bag of coins; they fall over three floors on the upper screen
// and roll into the brick blocks on the lower one, up to three into one. The player has to remember where, and touches
// the blocks: one with coins gives them, one without ends the game. The points are the coins, which start over in every
// game.
class Coincentration : public OnePlayerGame {
public:
    typedef void (Coincentration::*StateFunction)();
    typedef void (Coincentration::*IndexFunction)(s32 index);

    enum {
        COIN_COUNT = 40,
        BLOCK_COUNT = 24,
        BLOCK_ROWS = 3,
        BLOCK_COLUMNS = 8,
        MAX_BLOCK_COINS = 3,
        PIECE_COUNT = 32,
        FLOOR_COUNT = 6,                // for the coins: three without blocks on the upper screen, three with them
        END_FRAMES = 64,                // GAME_ENDS, once nothing moves
        SHOW_FRAMES = 192,              // SHOW_BLOCKS
        TOUCH_FRAMES = 128,             // how much of them is left when a touch counts; then the time stands still
        ABOVE_SCREEN = -240             // where the coins begin and the bag goes to
    };

    enum State {
        WARIO_COMES,                    // up to his punch, which goes on to the next one
        COINS_FALL,
        PLAY,
        GAME_ENDS,                      // the last coins fly to the counter
        RESULT,
        SHOW_BLOCKS,                    // how many coins were in each block, until a touch
        STATE_COUNT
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
    };
    CHECK_SIZEOF(Coin, 0x1C);

    struct Block {
        fx32 x;                         // pixels on the lower screen
        fx32 y;
        fx32 startY;                    // BLOCK_BOUNCES
        fx32 speedY;
        u16 tilesTimer;
        u8 unk12[2];
        u8 state;                       // BlockState
        u8 present;
        u8 visible;                     // as a sprite
        u8 coins;                       // that fell into it
        u8 blocked;                     // none may fall into it: two of every row
        u8 touched;
        u8 coinsOut;
        u8 tiles;                       // BlockTiles
        u8 unk1C[4];
    };
    CHECK_SIZEOF(Block, 0x20);

    struct Counter {                    // counts up to the coins that have arrived; it isn't drawn
        fx32 x;
        fx32 y;
        u16 count;
        u16 shownCount;
        u16 timer;
        u8 unkE[5];
        u8 active;
    };
    CHECK_SIZEOF(Counter, 0x14);

    struct Piece {                      // of a broken block
        fx32 x;
        fx32 y;
        fx32 speedX;
        fx32 speedY;
        u16 timer;
        u8 unk12[2];
        u8 active;
        u8 visible;
        u8 picture;                     // of brickPiecePictures[]; nothing changes it
        u8 unk17;
    };
    CHECK_SIZEOF(Piece, 0x18);

    struct Number {                     // in the place of an empty block: how many coins were in it
        fx32 x;
        fx32 y;
        s16 delay;
        u16 number;
        u8 active;
        u8 visible;
        u8 unkE[2];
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

    Coin fallingCoins[COIN_COUNT];
    Block blocks[BLOCK_COUNT];
    Counter counter;
    Piece pieces[PIECE_COUNT];
    Number numbers[BLOCK_COUNT];
    Wario wario[1];
    Bag bag[1];
    s32 state;                          // State
    s32 timer;
    s32 unk314C;
    s32 recordBefore;                   // the best result as the game began
    u8 unk3154[2];
    u16 shakeTimer;                     // Wario's blow shakes the upper screen
    u16 unk3158;
    u8 unk315A;
    u8 recordsInRow;
    u8 recordBeaten;
    u8 unk315D;                         // 2
    u8 unk315E;
    u8 warioFainted;                    // he doesn't laugh anymore
    u8 perfect;                         // no coins are left in the blocks

    Coincentration() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~Coincentration();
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
    void compareWithRecord() { recordBeaten = getCoins() > recordBefore; }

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

    static void onCoinArrival();

    // ---------------------------------------------------------------- the blocks

    void setupBlocks();
    void updateBlocks();
    void drawBlocks();                  // as sprites while they bounce; the numbers of those that weren't touched
    void drawBlockTiles(s32 index);
    void drawEmptyBlockTiles(s32 index);
    void throwCoinOut(s32 index);

    void updateBlockClosed(s32 index);
    void updateBlockBounces(s32 index);
    void updateBlockEmpty(s32 index);

    void startPieces(s32 block);
    void updatePieces();
    void drawPieces();

    void startNumber(s32 block);
    void updateNumbers();
    void drawNumbers();

    // ---------------------------------------------------------------- Wario and his bag

    void setupWario();
    void removeWario();
    void updateWario();
    void drawWario();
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

    void updateCounter();
    void updateShake();
    void drawRecordCoins();
    void drawCoinCount();
    void drawHint();

    static Object* create();

    static const StateFunction stateFunctions[STATE_COUNT];
    static const IndexFunction coinFunctions[COIN_STATE_COUNT];
    static const IndexFunction blockFunctions[BLOCK_STATE_COUNT];
    static const IndexFunction warioFunctions[WARIO_STATE_COUNT];
    static const IndexFunction bagFunctions[BAG_STATE_COUNT];
};
CHECK_SIZEOF(Coincentration, 0x3164);

extern GameProfile coincentrationProfile;

}
