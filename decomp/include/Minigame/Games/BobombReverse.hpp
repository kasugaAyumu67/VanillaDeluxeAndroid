#pragma once

#include "Minigame/GameProfile.hpp"
#include "Minigame/SpriteAnimation.hpp"
#include "Minigame/StarterRoulette.hpp"
#include "Minigame/VersusGame.hpp"
#include "Minigame/VersusScoreboard.hpp"

namespace Minigame {

// Object 380, ov129: the board game with Bob-ombs, by the rules of Reversi, for two to four players. In turn everybody puts
// a Bob-omb of their color on the board; those of the others between it and one of the player's own change their color. Who
// has none left is out, and from then on places black ones to get in the way. Most Bob-ombs win. The upper screen shows the
// Bob-ombs of the next five turns coming along to Bowser Jr.
class BobombReverse : public VersusGame {
public:
    typedef void (BobombReverse::*StateFunction)();

    enum {
        MAX_CELLS = 11,                 // of the board: up to 9 with an empty one at each end, so they count from 1
        QUEUE_LENGTH = 5
    };

    enum Color { NO_COLOR = -1, BLACK = 4, COLOR_COUNT };                   // 0 to 3 are the players'

    enum HintState { NO_HINT, HINT_WANTED, HINT_COMING, HINT_THERE, HINT_LEAVING, HINT_DONE };

    // A Bob-omb on the board.
    struct Piece {
        Vec2 position;
        Vec2 target;                    // at the end they walk to the places of their color
        s32 color;                      // Color
        s32 nextColor;                  // what it turns into
        s32 unk20;                      // 0
        s32 unk24;
        s32 turnTimer;                  // until then
        SpriteAnimation sparkles;

        Piece();
        ~Piece();

        void finishTurning();
        void turn(s32 color, s32 delay);
        void draw();                    // only the sparkles
        void update();
        void setup(const Vec2& position, s32 color);
    };
    CHECK_SIZEOF(Piece, 0x64);

    StateFunction updateFunction;
    s32 player;                         // whose turn it is
    s32 bannerPlayer;
    s32 colors[4];                      // each player's: their own number, or BLACK once they are out
    s32 boardSize;                      // cells, by the number of players
    s32 boardX;                         // pixels
    s32 boardY;
    s32 passes;                         // one after the other
    s32 turnTimer;
    s32 endTimer;
    s32 sortTimer;
    s32 unkFC;
    s32 idleTimer;                      // after a while the board shows where the player can go
    fx32 cloudX;
    s32 finalScores[4];
    s32 first;                          // of the queue
    s32 queueTimer;                     // the queue moves up by one,
    s32 jumpTimer;                      // the first one jumps down,
    s32 explosionTimer;                 // or blows up: the player has to pass
    Vec2 jumpVelocity;
    Vec2 queuePositions[QUEUE_LENGTH];
    fx32 queueX;                        // how far it still has to come at the start
    Vec2 fallPosition;                  // whole pixels: where the new Bob-omb lands
    s32 fallTimer;
    u8 unk184;
    u8 cellPressed;                     // cellTiles have to go back
    Vec2 cellPosition;                  // whole pixels
    u16 cellTiles[2][2];
    s32 board[MAX_CELLS][MAX_CELLS];    // Color
    VersusScoreboard scoreboard;
    SpriteAnimation blinking;           // Bowser Jr.; for these three only the frame's number counts, see commitFrame()
    SpriteAnimation hair;
    SpriteAnimation pointing;
    SpriteAnimation tail;
    SpriteAnimation pressing;           // the cell where the Bob-omb lands, also only a number
    SpriteAnimation pieceSprites[COLOR_COUNT];
    SpriteAnimation possibleMove;
    SpriteAnimation fallingPiece;
    SpriteAnimation queue[QUEUE_LENGTH];
    s32 queueColors[QUEUE_LENGTH];
    u8 queueOut[QUEUE_LENGTH];          // of a player who is just out: it turns black
    u8 queueShadows[QUEUE_LENGTH];      // visible
    Piece pieces[MAX_CELLS][MAX_CELLS];
    StarterRoulette roulette;
    fx32 hopSpeed;                      // of those in the queue that turn black
    s32 outTimer;
    u32 beltSound;
    s32 hintState;                      // HintState: tells who is out what to do now
    s32 hintX;
    s32 hintTimer;
    s32 outTextY;
    u8 justOut[4];

    BobombReverse() {}
    virtual s32 onCreate();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~BobombReverse();
    virtual void restart(s32 step);
    virtual bool beginFrame();
    virtual bool commitFrame();
    virtual bool onVBlank();

    static Object* create();

    // The states, from the last to the first.
    void updateNothing();
    void endGame();
    void updateExplosions();
    void explodeLosers();
    void updateSorting();
    void sortPieces();
    void updateLastTurn();
    void finish();
    void updatePlayerOut();
    void startPlayerOut();
    void updateChoosing();
    void startChoosing();
    void updateBanner();
    void nextTurn();
    void updateQueueMoving();
    void startQueueMoving();
    void startFirstTurn();
    void updateReady();
    void updateQueueArriving();
    void startQueueArriving();
    void updateRoulette();
    void startRoulette();

    static void addScore(s32 color, s32 points);
    static void playTurnSound();        // once in a frame

    Vec2 getCellPosition(Vec2 cell);    // the middle. All in whole pixels
    Vec2 getCellAt(Vec2 position);
    void showPassBanner(s32 player);
    void showTurnBanner(s32 player);
    void updateQueue();
    void explodeFirst();
    void throwFirst();

    void turnLines(s32 x, s32 y, s32 color);                // all that a new one at x, y catches
    bool canPlace(s32 x, s32 y, s32 color);
    s32 getPlayerAfter(s32 turns);

    // How far it is from x, y to the next one of the color, with only others in between; 0 if it can't catch any.
    s32 countDownRight(s32 x, s32 y, s32 color);
    s32 countDownLeft(s32 x, s32 y, s32 color);
    s32 countUpRight(s32 x, s32 y, s32 color);
    s32 countUpLeft(s32 x, s32 y, s32 color);
    s32 countDown(s32 x, s32 y, s32 color);
    s32 countUp(s32 x, s32 y, s32 color);
    s32 countRight(s32 x, s32 y, s32 color);
    s32 countLeft(s32 x, s32 y, s32 color);
    s32 countLine(s32 x, s32 y, s32 color, s32 stepX, s32 stepY);

    bool isOnBoard(s32 x, s32 y);
    s32 countPieces(s32 color);
    bool isOnePlayerLeft();
    bool isBoardFull();
    bool hasToPass(s32 player);
    void setPiece(s32 x, s32 y, s32 color, s32 delay);

    static bool turnSoundPlayed;        // in this frame

    // The queue and the explosions are drawn on the upper screen, all else of these on the lower one.
    static const SpriteAnimation::Data queueExplosionAnimation;
    static const SpriteAnimation::Data pieceExplosionAnimation;
    static const SpriteAnimation::Data sparklesAnimation;
    static const SpriteAnimation::Data walkAnimations[COLOR_COUNT];
    static const SpriteAnimation::Data pieceAnimations[COLOR_COUNT];
    static const SpriteAnimation::Data possibleMoveAnimation;
    static const SpriteAnimation::Data hairAnimation;                       // Bowser Jr.'s
    static const SpriteAnimation::Data tailAnimation;
    static const SpriteAnimation::Data blinkAnimation;
    static const SpriteAnimation::Data pointAnimation;
    static const SpriteAnimation::Data pressAnimation;
    static const GXOamAttr* const fallShadowPicture;
    static const GXOamAttr* const queueShadowPicture;
    static const GXOamAttr* const hintPicture;                              // "Block the way with a black bob-omb!"
    static const GXOamAttr* const outPicture;                               // "Destroyed!"

private:
    bool arePiecesTurning() const;
    s32 countPlayersOut();
    void turnLine(s32 x, s32 y, s32 color, s32 stepX, s32 stepY, s32 count);
    void moveUpQueue();                 // the first one goes to the end, for a later turn
};
CHECK_SIZEOF(BobombReverse, 0x37CC);

inline bool isSet(const BobombReverse::StateFunction& function) { return *(const u32*)&function != 0; }

extern GameProfile bobombReverseProfile;

}
