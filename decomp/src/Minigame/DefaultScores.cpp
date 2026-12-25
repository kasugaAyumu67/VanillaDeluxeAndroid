// ov130
#include "Minigame/GameList.hpp"
#include "System/Save.hpp"

namespace Minigame {

void writeDefaultScores()
{
    for (s32 i = 0; i < GAME_COUNT; i++) {
        for (s32 rank = 0; rank < SCORE_COUNT; rank++) {
            s32 recordID = getRecordID(i);
            if (recordID != NO_RECORD)
                Save::writeMGScore(recordID, rank, singleGames[i].defaultScores[rank]);
        }
    }
}

s32 getRecordID(s32 index)
{
    return singleGames[index].recordID;
}

}
