// ov128
// The faces of Wanted!: how they move, and drawing them.
#include "Minigame/Games/Wanted.hpp"
#include "Math/Math.hpp"
#include "Minigame/GamePictures.hpp"

namespace Minigame {

const Wanted::ItemFunction Wanted::motionFunctions[MOTION_COUNT] = {
    &Wanted::updatePlaced, &Wanted::updateStand, &Wanted::updateFlyDiagonally, &Wanted::updateFlyByKind,
    &Wanted::updateMoveInColumns, &Wanted::updateMoveInRows, &Wanted::updateFlyAnywhere, &Wanted::updateSwing,
    &Wanted::updateBounce, &Wanted::updateBlink
};

void Wanted::drawFaces()
{
    if (state == START)
        return;
    for (s32 i = 0; i < MAX_FACES; i++) {
        if (faceVisible[i] == true)
            drawPictureOnLower(wantedHeadPictures[faceKinds[i]], faceX[i] >> 12, faceY[i] >> 12, OWN_PALETTE, 0);
    }
}

void Wanted::drawFoundFace()
{
    if (foundVisible)
        drawSpriteOnLower(wantedHeadPictures[wantedKind], foundX, foundY, NULL);
}

inline void Wanted::moveFace(s32 face, const fx32* speeds)
{
    faceX[face] += FX_Mul(FX_CosIdx(faceAngles[face]), speeds[faceKinds[face]]);
    faceY[face] += FX_Mul(FX_SinIdx(faceAngles[face]), speeds[faceKinds[face]]);
}

void Wanted::updateBlink(s32 face)
{
    faceTimers[face]--;
    if ((s16)faceTimers[face] < 0)
        faceTimers[face] = 0;
    faceVisible[face] = (faceTimers[face] >> 2 & 1) == 0;
    if (faceTimers[face] == 0) {
        faceMotions[face] = PLACED;             // which goes on with the pattern's
        faceVisible[face] = true;
    }
}

void Wanted::updateBounce(s32 face)
{
    if (!faceStarted[face]) {
        faceAngles[face] = getRandomAngle();
        faceStarted[face]++;
        return;
    }
    moveFace(face, bounceSpeeds);
    s32 x = faceX[face] >> 12;
    s32 y = faceY[face] >> 12;
    if (x > 248) {
        faceAngles[face] = 0x8000 - faceAngles[face];
        faceX[face] = FX32(248);
    } else if (x < 8) {
        faceAngles[face] = 0x8000 - faceAngles[face];
        faceX[face] = FX32(8);
    }
    if (y > 184) {
        faceAngles[face] = -faceAngles[face];
        faceY[face] = FX32(184);
    } else if (y < 8) {
        faceAngles[face] = -faceAngles[face];
        faceY[face] = FX32(8);
    }
}

void Wanted::updateSwing(s32 face)
{
    static const fx32 speeds[KIND_COUNT] = { FX32(1), FX32(0.75), FX32(0.5), FX32(0.875) };
    static const fx32 fallSpeeds[KIND_COUNT] = { -FX32(0.875), FX32(0.625), FX32(0.5), FX32(0.75) };
    static const fx32 accelerations[KIND_COUNT] = {
        FX32(0.046875), FX32(0.03125), FX32(0.015625), FX32(0.0390625)
    };
    enum Swing { SLOW_DOWN, TO_THE_RIGHT, TO_THE_LEFT };        // faceAngles[]

    if (!faceStarted[face]) {
        faceAngles[face] = SLOW_DOWN;
        faceStarted[face]++;
        if (faceKinds[face] == MARIO)
            faceSpeedX[face] = speeds[faceKinds[face]];
        else
            faceSpeedX[face] = -speeds[faceKinds[face]];
        faceSpeedY[face] = fallSpeeds[faceKinds[face]];
        return;
    }
    faceX[face] += faceSpeedX[face];
    faceY[face] += faceSpeedY[face];
    switch (faceAngles[face]) {
    case SLOW_DOWN:
        if (faceSpeedX[face] > 0) {
            faceSpeedX[face] -= accelerations[faceKinds[face]];
            if (faceSpeedX[face] <= 0) {
                faceSpeedX[face] = 0;
                faceAngles[face] = TO_THE_LEFT;
            }
        } else if (faceSpeedX[face] < 0) {
            faceSpeedX[face] += accelerations[faceKinds[face]];
            if (faceSpeedX[face] >= 0) {
                faceSpeedX[face] = 0;
                faceAngles[face] = TO_THE_RIGHT;
            }
        }
        break;
    case TO_THE_RIGHT:
        faceSpeedX[face] += accelerations[faceKinds[face]];
        if (faceSpeedX[face] >= speeds[faceKinds[face]])
            faceAngles[face] = SLOW_DOWN;
        break;
    default:
        faceSpeedX[face] -= accelerations[faceKinds[face]];
        if (faceSpeedX[face] <= -speeds[faceKinds[face]])
            faceAngles[face] = SLOW_DOWN;
        break;
    }
    wrapAround(face);
}

void Wanted::updateFlyAnywhere(s32 face)
{
    if (!faceStarted[face]) {
        faceAngles[face] = getRandomAngle();
        faceStarted[face]++;
        return;
    }
    moveFace(face, anyDirectionSpeeds);
    wrapAround(face);
}

void Wanted::updateMoveInRows(s32 face)
{
    if (!faceStarted[face]) {
        faceStarted[face]++;
        s32 row = 0;
        for (s32 i = face; i >= FACE_COLUMNS; i -= FACE_COLUMNS)
            row++;
        faceAngles[face] = rowDirections[row] ? 0x8000 : 0;
        return;
    }
    moveFace(face, rowSpeeds);
    wrapAround(face);
}

void Wanted::updateMoveInColumns(s32 face)
{
    if (!faceStarted[face]) {
        faceStarted[face]++;
        faceAngles[face] = columnDirections[face & (FACE_COLUMNS - 1)] ? 0x4000 : 0xC000;
        return;
    }
    moveFace(face, columnSpeeds);
    wrapAround(face);
}

void Wanted::updateFlyByKind(s32 face)
{
    if (!faceStarted[face]) {
        faceAngles[face] = kindDirections[faceKinds[face]];
        faceStarted[face]++;
        return;
    }
    moveFace(face, ownDirectionSpeeds);
    wrapAround(face);
}

void Wanted::updateFlyDiagonally(s32 face)
{
    if (!faceStarted[face]) {
        faceAngles[face] = 0x6000;
        faceStarted[face]++;
        return;
    }
    moveFace(face, diagonalSpeeds);
    wrapAround(face);
}

void Wanted::wrapAround(s32 face)
{
    s32 x = faceX[face] >> 12;
    s32 y = faceY[face] >> 12;
    if (x > 272)
        faceX[face] = -FX32(16);
    if (x < -16)
        faceX[face] = FX32(272);
    if (y > 208)
        faceY[face] = -FX32(16);
    if (y < -16)
        faceY[face] = FX32(208);
}

void Wanted::updateStand(s32 face)
{
    faceSpeedX[face] = 0;
    faceSpeedY[face] = 0;
}

void Wanted::updateFaces()
{
    for (s32 i = 0; i < MAX_FACES; i++) {
        if (faceActive[i])
            (this->*motionFunctions[faceMotions[i]])(i);
    }
}

}
