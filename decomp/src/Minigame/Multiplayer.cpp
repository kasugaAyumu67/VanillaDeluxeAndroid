// ov130
#include "Minigame/Multiplayer.hpp"

namespace Minigame {

static s32 playMode;
static s32 matchMode;
static s32 chooser;
static s32 matchGenre;
static s32 roundCount = 5;
static s32 currentRound;
static s32 shuffleCursor;

s32 getShuffleCursor()
{
    return shuffleCursor;
}

void setShuffleCursor(s32 position)
{
    shuffleCursor = position;
}

s32 getRound()
{
    return currentRound;
}

void setRound(s32 round)
{
    currentRound = round;
}

s32 getRoundCount()
{
    return roundCount;
}

void setRoundCount(s32 count)
{
    roundCount = count;
}

s32 getMatchGenre()
{
    return matchGenre;
}

void setMatchGenre(s32 genre)
{
    matchGenre = genre;
}

bool isChooser()
{
    return chooser == Net::localAid;
}

s32 getChooser()
{
    return chooser;
}

void setChooser(s32 aid)
{
    chooser = aid;
}

s32 getMatchMode()
{
    return matchMode;
}

void setMatchMode(s32 mode)
{
    matchMode = mode;
}

s32 getPlayMode()
{
    return playMode;
}

void setPlayMode(s32 mode)
{
    playMode = mode;
}

}
