#pragma once

#include "Game/StageLayout.hpp"

class StageActor;

// Something shown on the bar with the way through the level: a place on the areas' progress paths, one after the other
// by their numbers. 0 is the beginning, 1 the end.
class ProgressBarObject {
public:
    enum {
        PATH_COUNT = 16,
        LOST_STAR_COUNT = 19,
        NO_VIEW = 0xFF
    };

    struct Path {
        fx32 length;
        fx32 start;                         // the length of all before it
    };

    StageActor* owner;
    const StagePath* path;                  // the one of the view it is in; NULL without one
    fx32 pathStart;
    fx32 nodeStart;
    fx32 nodeLength;                        // from the node to the next one
    fx32 progress;                          // -1 where nothing leads on
    s16 angle;                              // of the path at the node
    u8 viewID;
    u8 node;
    u8 nodeCount;

    void init(StageActor* owner);
    void update();                          // a player, every frame
    void updateCheckpoint();                // where Game::progressBarPosition is
    void updateStar(bool moved);            // the star to take
    void addLostStar(bool moved);
    static void removeStar();

    static void resetPaths();
    static void measurePaths();             // the ones of the loaded area
    static void joinPaths();                // once all areas are measured

    static bool hasStar;
    static fx32 totalLength;
    static fx32 starProgress;
    static s32 lostStarCount;
    static fx32 playerProgress[2];
    static fx32 lostStarProgress[LOST_STAR_COUNT];
    static Path paths[PATH_COUNT];

private:
    void updateNode();
    fx32 getProgress(u8 viewID);
};
CHECK_SIZEOF(ProgressBarObject, 0x20);
