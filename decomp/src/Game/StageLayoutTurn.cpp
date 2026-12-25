// ov000
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Sound/SND.hpp"

// A stage that turns upside down is there twice, next to each other: upright and turned.

#define SFX_TURNING 0x6D
#define SFX_TURNED 0x8A

#define TILE_PIXELS 16
#define TO_TILE(pixels) ((pixels) & 0xFFF0)
#define TO_PIXEL(value) ((u16)((value) >> 12))
#define WHOLE_PIXELS(value) ((value) & ~(FX32(1) - 1))

#define BG2_MARGIN 128
#define BG2_REACH 368
#define BG2_CELLS 0x1000

#define TURN_SPEED 0x100
#define HALF_TURN 0x8000

#define TURN_EVENTS 35                      // the first of the five events that turn the stage

enum SwitchObject {                         // the switches (ov054): there is only one of each kind at a time
    OBJECT_SWITCH_F2 = 0xF2,
    OBJECT_SWITCH_F3,
    OBJECT_SWITCH_F4,
    OBJECT_SWITCH_F5,
    OBJECT_SWITCH_F6,
    OBJECT_SWITCH_F7
};

StageLayout::TurnFunction StageLayout::turnFunctions[TURN_READY] = {
    &StageLayout::startTurn, &StageLayout::centerCamera, &StageLayout::stopWaiting, &StageLayout::rotate,
    &StageLayout::drawTurned
};

bool StageLayout::preRender()
{
    if (!Object::preRender())
        return false;
    return renderEnabled;
}

bool StageLayout::preUpdate()
{
    if (!Object::preUpdate())
        return false;
    return updateEnabled;
}

StageLayout::StageLayout()
{
}

void StageLayout::updateTurn(s32 playerID)
{
    if (!turns(playerID))
        return;
    if (turn >= TURN_BEGINS) {
        affineLayers[playerID][0].centerX = turnCenterX >> 12;
        affineLayers[playerID][0].centerY = turnCenterY >> 12;
    }
    (this->*turnFunctions[turn])(playerID);
}

void StageLayout::drawTurned(s32 playerID)
{
    if (turnOffset != 0)
        turnOffset = 0;
    else
        turnOffset = (Stage::viewSides[playerID].right - Stage::viewSides[playerID].left) >> 12;

    // Where the picture's corner comes to.
    const AffineLayer& layer = affineLayers[playerID][0];
    fx32 x = WHOLE_PIXELS(Stage::scrollX[playerID][Stage::BG_TILES]) - (layer.centerX << 12);
    fx32 y = WHOLE_PIXELS(Stage::scrollY[playerID][Stage::BG_TILES]) - (layer.centerY << 12);
    Vec3 corner;
    corner.x = FX_Mul(layer.matrix.m[0][0], x) + FX_Mul(layer.matrix.m[0][1], y) + (layer.centerX << 12);
    turnedCameraX = Stage::viewSides[playerID].right - (corner.x - Stage::viewSides[playerID].left);
    corner.y = FX_Mul(layer.matrix.m[1][0], x) + FX_Mul(layer.matrix.m[1][1], y) + (layer.centerY << 12);
    turnedCameraY = -Stage::viewEnds[playerID].bottom - (corner.y - -Stage::viewEnds[playerID].top);

    turnedCells = new u16[BG2_CELLS];
    u16 top = TO_TILE(TO_PIXEL(turnedCameraY));
    u16 left = turnOffset + TO_PIXEL(turnedCameraX);
    s16 bottom = top + BG2_REACH;
    for (u16 row = top - BG2_MARGIN; (s16)row < bottom; row += TILE_PIXELS)
        drawTileRow(TO_TILE(left) - BG2_MARGIN, row);
    turn = TURN_READY;

    Vec3 center(turnCenterX, -turnCenterY, 0);
    SND::playSFX(SFX_TURNED, &center);
}

void StageLayout::rotate(s32 playerID)
{
    Vec3 center(turnCenterX, -turnCenterY, 0);
    SND::playSFXContinuous(SFX_TURNING, &center);
    u16 angle = turnAngle + TURN_SPEED;
    if (angle & HALF_TURN) {
        turn = TURN_DRAWS;
        angle = HALF_TURN;
    }
    turnAngle = angle;
}

void StageLayout::stopWaiting(s32 playerID)
{
    turn = TURN_TURNS;
}

// Where the player would be without what moves the camera away.
void StageLayout::centerCamera(s32 playerID)
{
    lookAhead[playerID] = approachZero(lookAhead[playerID], FX32(1));
    if (lookAhead[playerID] != 0)
        return;
    slopeLift[playerID] = approachZero(slopeLift[playerID], FX32(1));
    if (slopeLift[playerID] != 0)
        return;
    lookOffset[playerID] = approachZero(lookOffset[playerID], FX32(1));
    if (lookOffset[playerID] == 0)
        turn = TURN_WAITS;
}

void StageLayout::startTurn(s32 playerID)
{
    u8 events = Stage::events >> TURN_EVENTS & 0x1F;
    if (events == turnEvents)
        return;
    turnEvents = events;

    fx32 left = Stage::viewSides[playerID].left;
    fx32 width = Stage::viewSides[playerID].right - left;
    Stage::requests |= Stage::REQUEST_LOCK_ALL;
    turn = TURN_BEGINS;
    turnCenterX = left + (width >> 1);
    fx32 top = Stage::viewEnds[playerID].top;
    turnCenterY = ((top - Stage::viewEnds[playerID].bottom) >> 1) - top;
    turningCameraX = Stage::scrollX[playerID][Stage::BG_TILES];
    turningCameraY = Stage::scrollY[playerID][Stage::BG_TILES];

    destroyObjects(OBJECT_SWITCH_F4);
    destroyObjects(OBJECT_SWITCH_F6);
    destroyObjects(OBJECT_SWITCH_F2);
    destroyObjects(OBJECT_SWITCH_F3);
    destroyObjects(OBJECT_SWITCH_F5);
    destroyObjects(OBJECT_SWITCH_F7);
}
