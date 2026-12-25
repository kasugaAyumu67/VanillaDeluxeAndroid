#pragma once

#include "Types.hpp"

namespace Minigame {

// ov129: the list of all players after a game or a round, from the last place to the first, one after the other. The scores
// are those of the VersusScoreboard, unless the game sets others. A member of the game.
class VersusRanking {
public:
    typedef void (VersusRanking::*Function)();

    enum { NO_TIME = -1 };

    struct Line {                       // of a player
        s32 score;                      // or the time in frames, NO_TIME
        s32 unk4;
        s32 unk8;
        s32 meters;                     // instead of the time
        u16 x;                          // the middle, in pixels
        u16 y;
        u8 unk14;
        bool visible;
        u8 unk16;
        u8 place;                       // 0 to 3, or 4 without a player
        s8 side;                        // ScreenSide
        s8 digits;                      // VersusGame::Digits
        s8 priority;
        s8 align;                       // VersusGame::Alignment
        bool showsMeters;
    };
    CHECK_SIZEOF(Line, 0x20);

    Function updateFunction;
    Line lines[4];
    u16 timer;
    u16 blinkTimer;
    u8 unk8C;
    u8 byTime;                          // the shortest time is the best
    u8 shownCount;
    u8 done;                            // all are there
    u8 isDraw;                          // all share a place: the list doesn't say which
    u8 placesGiven;                     // by the game: setPlace()

    void init();                        // once
    void reset();                       // before each time
    void setupTimes();                  // byTime, with small digits
    void start();
    void update();
    void draw();

    void setScore(s32 player, s32 score);
    void setPlace(s32 place, s32 player);
    void setDigits(s32 digits, s32 player);     // player: 0 to 3 or ALL_PLAYERS
    void setAlignment(s32 align, s32 player);

    // Update functions.
    void updateStart();                 // finds the places
    void updateLast();
    void updateThird();
    void updateSecond();
    void updateFirst();
    void updateBlink();                 // the line of this console's player
};
CHECK_SIZEOF(VersusRanking, 0x94);

inline bool isSet(const VersusRanking::Function& function) { return *(const u32*)&function != 0; }

}
