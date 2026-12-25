#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/QuadStrip.hpp"
#include "Graphics/Texture.hpp"
#include "Math/SpringFunction.hpp"
#include "Physics/Platform.hpp"

// Sand that swells into a hill, or sinks into a hollow, while an event is on: object 0xE7.
class SwellingGround : public StageEntity {
public:
    typedef void (SwellingGround::*StateFunction)();

    enum Setting {
        SETTING_DOWN_SHIFT = 24,            // Direction
        SETTING_DOWN_MASK = 0xF,
        SETTING_SMOOTH_SHIFT = 28           // slowly and without swinging
    };

    enum Direction { UP, DOWN, DIRECTION_COUNT };

    enum State { STATE_IDLE, STATE_SWELL, STATE_SWOLLEN_IDLE, STATE_UNSWELL, STATE_COUNT };

    enum {
        POINT_COUNT = 12,
        SEGMENT_COUNT = POINT_COUNT - 1,
        EDGE_COUNT = POINT_COUNT + 2,       // for drawing: a little more at both ends
        VERTEX_COUNT = EDGE_COUNT * 2
    };

    struct Point {
        fx32 offsetX;
        fx32 offsetY;
        fx32 swollenOffsetY;
    };

    SegmentPlatform segments[SEGMENT_COUNT];
    Vec2 pointPositions[POINT_COUNT];
    Vec2 swollenPointOffsets[POINT_COUNT];  // x: the height at rest, y: swollen
    SpringFunction swellFunction;           // how much of the way: 0 to 1
    Texture texture;
    u32 textureParams[2];                   // of the sand, and of its surface
    u32 paletteParams;
    StateFunction updateFunction;
    State currentState;
    s32 enteringState;                      // bool: the state's init function comes next
    fx32 bottom;                            // of the sand
    bool smooth;

    SwellingGround() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SwellingGround();
    virtual bool updateMain();

    void updateState();
    void setState(State state);
    void unswellState();
    void initUnswellState();
    void swollenIdleState();
    void initSwollenIdleState();
    void swellState();
    void initSwellState();
    void idleState();
    void initIdleState();

    static bool loadResources();
    static Object* construct();

    static const Point targetPointsUp[POINT_COUNT];
    static const Point targetPointsDown[POINT_COUNT];
    static const Point* const targetPoints[DIRECTION_COUNT];
    static const fx32 bottoms[DIRECTION_COUNT];
    static const StateFunction initStates[STATE_COUNT];
    static const StateFunction states[STATE_COUNT];
    static const ActorProfile profile;

    static u32 texCoords[VERTEX_COUNT];
    static QuadStrip::Vertex vertices[VERTEX_COUNT];

private:
    bool isEventOn() const;
    void updatePoints(fx32 amount);
    static void setEdge(u32 edge, fx32 x, fx32 top, fx32 low, fx32 textureHeight);
    void setSurfaceEdge(u32 edge, fx32 x, fx32 y);
    void setSandEdge(u32 edge, fx32 x, fx32 y);
};
CHECK_SIZEOF(SwellingGround, 0xA30);
