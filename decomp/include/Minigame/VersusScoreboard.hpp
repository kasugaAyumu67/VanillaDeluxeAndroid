#pragma once

#include "Math/Vec.hpp"
#include "Minigame/PlayerCursors.hpp"

namespace Minigame {

// ov129: the players' names in a row, each with a score below it, and brackets around this console's player. At the top of
// the upper screen at first. A member of the game; there is only one.
class VersusScoreboard {
public:
    enum { MAX_SCORE = 9999, LOWEST_SCORE = -99 };

    struct Name {
        fx32 x;                         // in pixels, from the scoreboard's position
        fx32 y;
        u16 blinkTimer;
        u16 unkA;
        bool visible;
        s8 side;                        // ScreenSide
        u8 unkE;
        bool blinking;
        bool shown;                     // while it blinks
        u8 blinkCount;                  // how often; 0: for good
    };
    CHECK_SIZEOF(Name, 0x14);

    struct Score {
        fx32 x;
        fx32 y;
        s16 value;
        u16 blinkTimer;
        bool visible;
        s8 side;
        u8 unkE;
        bool blinking;
        bool shown;
        u8 blinkCount;
        u8 align;                       // VersusGame::Alignment
        u8 limit;                       // 0: MAX_SCORE; 1, 2: 99999, but the value has only 16 bits
        u8 digits;                      // VersusGame::Digits
    };
    CHECK_SIZEOF(Score, 0x18);

    Vec2 position;
    fx32 fallSpeed;
    fx32 fallEnd;
    Name names[4];
    Score scores[4];
    fx32 ownNameX;                      // the name of this console's player once more; the game sets these four itself
    fx32 ownNameY;
    bool ownNameVisible;
    s8 ownNameSide;
    fx32 leftBracketX;                  // like the player's name
    fx32 leftBracketY;                  // not used
    fx32 rightBracketX;                 // like the player's score
    fx32 rightBracketY;                 // not used
    s32 bracketAlign;                   // the score's
    u16 bracketTimer;
    u16 unkEA;
    bool bracketsVisible;
    u8 bracketLook;                     // white or yellow, by turns
    bool scoreOnly;                     // the brackets are around the score, not the name
    s32 smallDigits;
    s32 unkF4;
    bool falling;
    bool hasFallen;                     // the positions are the lower screen's, with the upper one above it
    bool negativeScores;                // are possible

    VersusScoreboard();
    virtual ~VersusScoreboard();

    void setup();                       // everything at its usual place, all scores 0
    void resetScores();
    void resetVisibility();             // nothing is visible
    void setupRow();                    // on the upper screen, the names above the scores
    void moveToBottom();                // of the screen
    void update();
    void draw();

    s32 getScore(s32 player);
    void addScore(s32 player, s32 points);
    void subtractScore(s32 player, s32 points);
    s32 getPlace(s32 player);           // 0 to 3; those with the same score have the same place, and the next one is free
    bool isFirst(s32 player);           // also with others
    bool isDraw();                      // all have the same score

    void startFall(fx32 y);             // from the upper screen to y on the lower one
    void updateFall();
    void updateBlinking();
    void blink(s32 player, s32 count);
    void startNameBlinking(s32 player);

    // player: 0 to 3 or ALL_PLAYERS.
    void stopNameBlinking(s32 player);
    void hideScore(s32 player);
    void setAlignment(s32 align, s32 player);
    void setNameX(fx32 x, s32 side, s32 player);
    void setNameY(fx32 y, s32 side, s32 player);
    void setScoreX(fx32 x, s32 side, s32 player);
    void setScoreY(fx32 y, s32 side, s32 player);
    void setLimit(s32 limit);
    void useSmallDigits();              // in the players' colors
    fx32 getScoreY(s32 player);         // from the top of the screen it is on

    // The same for the current scoreboard, if there is one.
    static VersusScoreboard* current;
    static void blinkPlayer(s32 player, s32 count);
    static s32 getPlayerPlace(s32 player);      // 3 without one
    static s32 getPlayerScore(s32 player);
    static void hidePlayerScore(s32 player);
    static void subtractPlayerScore(s32 player, s32 points);
    static void addPlayerScore(s32 player, s32 points);
};
CHECK_SIZEOF(VersusScoreboard, 0xFC);

}
