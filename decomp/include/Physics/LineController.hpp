#pragma once

#include "Physics/CollisionMgr.hpp"

// The tiles with dotted lines: the whole TileType. Positive speeds go to the right, up and counterclockwise. The names
// of large curves' quarters are those of a circle, the first one at the top right.
enum LineTile {
    LINE_ASC_SLOPE = 1,             // 1 up for 1 to the right
    LINE_DESC_SLOPE = 2,
    LINE_CORNER = 4,                // from the bottom left to the bottom right, then up
    LINE_HORIZONTAL = 5,            // at the bottom of the tile
    LINE_VERTICAL = 6,              // at the right side of the tile
    LINE_ASC_FLAT_SLOPE_LEFT = 8,   // 1 up for 2 to the right; its left half
    LINE_ASC_FLAT_SLOPE_RIGHT = 9,
    LINE_DESC_FLAT_SLOPE_LEFT = 0xA,
    LINE_DESC_FLAT_SLOPE_RIGHT = 0xB,
    LINE_ASC_STEEP_SLOPE_TOP = 0xC, // 2 up for 1 to the right
    LINE_ASC_STEEP_SLOPE_BOTTOM = 0xD,
    LINE_DESC_STEEP_SLOPE_BOTTOM = 0xE,
    LINE_DESC_STEEP_SLOPE_TOP = 0xF,
    LINE_SMALL_CIRCLE = 0x10,
    LINE_MEDIUM_2ND_ARC = 0x11,     // a tile each
    LINE_MEDIUM_1ST_ARC = 0x12,
    LINE_MEDIUM_3RD_ARC = 0x13,
    LINE_MEDIUM_4TH_ARC = 0x14,
    LINE_BIG_2ND_ARC_TOP_LEFT = 0x15,   // three of four tiles each
    LINE_BIG_2ND_ARC_TOP_RIGHT = 0x16,
    LINE_BIG_1ST_ARC_TOP_LEFT = 0x17,
    LINE_BIG_1ST_ARC_TOP_RIGHT = 0x18,
    LINE_BIG_2ND_ARC_BOTTOM_LEFT = 0x19,
    LINE_BIG_1ST_ARC_BOTTOM_RIGHT = 0x1A,
    LINE_BIG_3RD_ARC_TOP_LEFT = 0x1B,
    LINE_BIG_4TH_ARC_TOP_RIGHT = 0x1C,
    LINE_BIG_3RD_ARC_BOTTOM_LEFT = 0x1D,
    LINE_BIG_3RD_ARC_BOTTOM_RIGHT = 0x1E,
    LINE_BIG_4TH_ARC_BOTTOM_LEFT = 0x1F,
    LINE_BIG_4TH_ARC_BOTTOM_RIGHT = 0x20,
    LINE_END = 0x22                 // turn back or stop
};

#define SMALL_CIRCLE_RADIUS FX32(8)
#define MEDIUM_ARC_RADIUS FX32(16)
#define BIG_ARC_RADIUS FX32(32)

// Moves something along the dotted lines of a stage. It falls when there is no line, until it meets one.
class LineController {
public:
    enum State {
        IDLE,
        FALL,
        ASC_SLOPE,
        DESC_SLOPE,
        VERTICAL_CORNER,
        HORIZONTAL_CORNER,
        HORIZONTAL,
        VERTICAL,
        ASC_FLAT_SLOPE_LEFT,
        ASC_FLAT_SLOPE_RIGHT,
        DESC_FLAT_SLOPE_LEFT,
        DESC_FLAT_SLOPE_RIGHT,
        ASC_STEEP_SLOPE_TOP,
        ASC_STEEP_SLOPE_BOTTOM,
        DESC_STEEP_SLOPE_BOTTOM,
        DESC_STEEP_SLOPE_TOP,
        SMALL_CIRCLE,
        MEDIUM_2ND_ARC,
        MEDIUM_1ST_ARC,
        MEDIUM_3RD_ARC,
        MEDIUM_4TH_ARC,
        BIG_1ST_ARC,
        BIG_2ND_ARC,
        BIG_3RD_ARC,
        BIG_4TH_ARC
    };

    typedef void (LineController::*StateFunction)();

    enum { OFFSET_COUNT = 3 };

    Vec2 offsets[OFFSET_COUNT];     // where it looks for a LINE_END, from its position
    StateFunction updateFunction;
    Vec2 velocity;
    Vec2 position;
    Vec2 lastPosition;
    Vec2 curveSource;               // the bottom left of the tiles a curve is in
    Vec2 curveOrigin;               // its middle
    fx32 speed;                     // along the line
    u16 curveAngle;                 // from the middle to the position
    u8 stateID;                     // State
    u8 reachedEnd;                  // bool: was at a LINE_END
    bool stopped;
    u8 direction;                   // bool: turned around, so its speed is the opposite of the one it was given
    bool stopOnEnd;                 // instead of turning around: the user does something else then

    void create(const Vec2& position, fx32 speed, bool stopOnEnd);
    void update();
    Vec2 getPosition() const;
    void setPosition(const Vec2& position);
    void setSpeed(fx32 speed);
    void setOffset(const Vec2& offset, u32 index);
    void start();

    void big4thArcState();
    void big3rdArcState();
    void big2ndArcState();
    void big1stArcState();
    void medium4thArcState();
    void medium3rdArcState();
    void medium1stArcState();
    void medium2ndArcState();
    void smallCircleState();
    void descSteepSlopeTopState();
    void descSteepSlopeBottomState();
    void ascSteepSlopeBottomState();
    void ascSteepSlopeTopState();
    void descFlatSlopeRightState();
    void descFlatSlopeLeftState();
    void ascFlatSlopeRightState();
    void ascFlatSlopeLeftState();
    void verticalState();
    void horizontalState();
    void horizontalCornerState();
    void verticalCornerState();
    void descSlopeState();
    void ascSlopeState();
    void fallState();
    void idleState();

    void beginBig4thArc();
    void beginBig3rdArc();
    void beginBig2ndArc();
    void beginBig1stArc();
    void beginMedium4thArc();
    void beginMedium3rdArc();
    void beginMedium1stArc();
    void beginMedium2ndArc();
    void beginSmallCircle();
    void beginDescSteepSlopeTop();
    void beginDescSteepSlopeBottom();
    void beginAscSteepSlopeBottom();
    void beginAscSteepSlopeTop();
    void beginDescFlatSlopeRight();
    void beginDescFlatSlopeLeft();
    void beginAscFlatSlopeRight();
    void beginAscFlatSlopeLeft();
    void beginVertical();
    void beginHorizontal();
    void beginHorizontalCorner();
    void beginVerticalCorner();
    void beginDescSlope();
    void beginAscSlope();
    void beginFall();
    void beginIdle();

    // Past the end of a line: to one that goes on from there, else it falls.
    void crossHorizontalLeft();
    void crossHorizontalRight();
    void crossVerticalBottom();
    void crossDescendingSlope();
    void crossAscendingSlope();
    void update1stArc(fx32 radius, fx32 step);          // step: the angle for each pixel
    void update2ndArc(fx32 radius, fx32 step);
    void update3rdArc(fx32 radius, fx32 step);
    void update4thArc(fx32 radius, fx32 step);

    // To a line that begins at the left side of the tile it is in, at the top or the bottom. True when there is none.
    bool checkDescendingLine();
    bool checkAscendingLine();

    // When it falls: whether it met the line of a tile between two places. tile is the tile's top left.
    void attachToLine();
    bool attachToBig4thArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToBig3rdArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToBig2ndArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToBig1stArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToMedium4thArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToMedium3rdArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToMedium1stArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToMedium2ndArc(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToSmallCircle(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToDescSteepSlopeTop(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToDescSteepSlopeBottom(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToAscSteepSlopeBottom(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToAscSteepSlopeTop(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToDescFlatSlopeRight(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToDescFlatSlopeLeft(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToAscFlatSlopeRight(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToAscFlatSlopeLeft(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToVertical(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToHorizontal(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToVerticalCorner(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToHorizontalCorner(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToDescSlope(Vec2 tile, Vec2 from, Vec2 to);
    bool attachToAscSlope(Vec2 tile, Vec2 from, Vec2 to);

    // The same for a circle around 0, 0 and for lines that begin there.
    bool calculateCurveStep(fx32 radiusSquared, Vec2 from, Vec2 to) const;
    bool calculateVerticalStep(fx32 length, Vec2 from, Vec2 to, fx32& metY) const;
    bool calculateHorizontalStep(fx32 slope, fx32 length, Vec2 from, Vec2 to, Vec2& met) const;

    bool checkEndTile();
    void clearOffsets();
    void switchDirection();
};
CHECK_SIZEOF(LineController, 0x74);
