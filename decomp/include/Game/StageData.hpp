#pragma once

#include "Game/Stage.hpp"

// Which stages there are, how many areas each one has, and loading an area's file. Areas have a number of their own, counted
// through all stages.
namespace Stage {

enum {
    AREA_COUNT = 0xB9,
    STAGE_COUNT = 95,
    NO_AREA_FILE = 0x7A5,
    NO_AREA_MUSIC = 0x70            // from here on SND::Internal::Music has no music
};

extern const u8 groupStageCounts[GROUP_COUNT];
extern const u8 stageAreaCounts[STAGE_COUNT];
extern const u32 areaFileIDs[AREA_COUNT];           // NO_AREA_FILE for the ones that don't exist
extern const u32 areaTileFileIDs[AREA_COUNT];
extern const u8 areaChallengeModes[AREA_COUNT];     // ChallengeMode
extern const u8 areaChallengeMarks[AREA_COUNT];
extern const u16 mapItemActorIDs[2];                // by MainSave::WorldmapActor::Type: what waits in the stage for it

u8 startChallengeMode(s32 areaID);              // the area's, unless its stage is done; returns it
bool hasChallengeMark(s32 areaID);              // on the world map
u8 getAreaChallengeMode(s32 areaID);
bool loadAreaTiles(s32 areaID, void* dest);     // not used; "_bgdat" files

// By the ids that a view has; the first one when there is none.
StageScreen* getForeground(s32 id);
StageScreen* getTileset(s32 id);
StageScreen* getBackground(s32 id);
StageCameraInfo* getCameraInfo(s32 id);

void loadObjectResources();                     // of all kinds of objects in the area
bool splitAreaID(s32 areaID, s32* group, s32* stage, s32* area);        // each may be NULL
u8 getStartEntranceID(s32 playerID);            // the second one is also where the stage goes on from its checkpoint

s32 getAreaCount(s32 group, s32 stage);
s32 getStagesBefore(s32 group);
s32 getGroupLetter(s32 group);                  // in the names of files
s32 getStageCount(s32 group);

bool unloadArea(s32 areaID);
bool loadArea(s32 areaID, bool sortObjects);
bool loadAreaFile(s32 areaID);                  // sets stageBlocks
s32 prepareStage(s32 areaID);                   // looks at all areas of the stage; returns the one to start in

}
