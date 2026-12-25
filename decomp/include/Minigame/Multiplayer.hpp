#pragma once

#include "Net/Net.hpp"

// What the consoles know about the match they play: all of them have the same.
namespace Minigame {

enum PlayMode { PLAY_NONE, PLAY_SINGLE, PLAY_MULTIPLAYER };

enum MatchMode {
    MATCH_NONE,
    MATCH_SHUFFLE,                      // a number of rounds; the game for each is drawn
    MATCH_FREE_PLAY                     // one after the other, until someone has POINTS_TO_WIN
};

enum Genre { GENRE_ACTION, GENRE_PUZZLE, GENRE_TABLE, GENRE_ONE_ON_ONE, GENRE_RANDOM, GENRE_COUNT = 4 };

#define POINTS_TO_WIN 200

s32 getPlayMode();
void setPlayMode(s32 mode);
s32 getMatchMode();
void setMatchMode(s32 mode);

// The console whose player makes the choices for all.
s32 getChooser();
void setChooser(s32 aid);
bool isChooser();                       // whether that is this console

// Shuffle.
s32 getMatchGenre();
void setMatchGenre(s32 genre);
s32 getRoundCount();
void setRoundCount(s32 count);
s32 getRound();                         // how many have been played, the one that is on included
void setRound(s32 round);
s32 getShuffleCursor();                 // where it stopped the last time
void setShuffleCursor(s32 position);
#define SHUFFLE_SIZE 8
extern bool shuffledGames[SHUFFLE_SIZE];          // of the genre: drawn already

// Star points: each round has a stake, and the players get their share by their places.
extern u8 starStake;                    // 0 to 9: how many tens the winner gets, less 1
s32 getStarStake();
s32 getStarPoints(s32 place);           // of the stake

extern u16 matchPoints[NET_CONSOLE_COUNT];          // of each player so far
extern u8 roundPoints[NET_CONSOLE_COUNT];           // of each player in the last game
extern u8 playerPlaces[NET_CONSOLE_COUNT];          // of each player in the last game, 0 the first; several can share one
extern u8 playersByPlace[NET_CONSOLE_COUNT];

void resetMatch();                      // places and points
void setPlace(s32 player, u8 place);    // for the games: the last one is always 3

// Help that changes: one message after the other on the upper screen.
void setHelpMessages(u16 firstMessageID, u8 count);
void updateHelpMessages();              // every frame

}
