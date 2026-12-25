#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Platform.hpp"

// A floor whose surface can have any height every 8 pixels, for a class derived from it to set.
class HeightFloor : public StageEntity {
public:
    enum { SEGMENT_COUNT = 32 };

    fx32 heights[SEGMENT_COUNT + 1];
    SegmentPlatform platforms[SEGMENT_COUNT];

    virtual s32 onCreate();
    virtual s32 onRender();
    virtual ~HeightFloor() {}
    virtual bool updateMain();

    void updatePlatforms();
    void setPlatforms();
    void createPlatforms();
};
CHECK_SIZEOF(HeightFloor, 0x1278);

// Unfinished: a green floor that moves in waves, with its ends at rest. Object 0xCF.
class WavyFloor : public HeightFloor {
public:
    enum { CALM_POINTS = 4 };               // at each end: the waves get lower towards it

    u16 angle;

    virtual s32 onCreate();
    virtual ~WavyFloor() {}
    virtual bool updateMain();

    void updateHeights();

    static Object* construct();
    static const ActorProfile profile;
};
CHECK_SIZEOF(WavyFloor, 0x127C);
