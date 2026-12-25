// ov128
#include "Graphics/SpriteList.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Games/SortOrSplode.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define ELEVATOR_WAY 192                        // pixels
#define ELEVATOR_WAIT 192                       // frames
#define ELEVATOR_SPEED FX32(3)

#define GATE_LAST_FRAME 4                       // it is open
#define DOOR_OPEN_TIME 32
#define LIGHT_X 256                             // of the light on background 0, next to the dark

static const s32 doorY[SortOrSplode::DOOR_COUNT] = { 80, 80 };
static const s32 doorX[SortOrSplode::DOOR_COUNT] = { 0, 256 };
static const s32 gateY[SortOrSplode::GATE_COUNT] = { 8, 184 };
static const s32 gateX[SortOrSplode::GATE_COUNT] = { 128, 128 };
static const s32 rollerY[SortOrSplode::GATE_COUNT] = { 16, 180 };

const SortOrSplode::IndexFunction SortOrSplode::gateFunctions[GATE_STATE_COUNT] = {
    &SortOrSplode::gateIsClosed, &SortOrSplode::gateOpens, &SortOrSplode::gateIsOpen, &SortOrSplode::gateCloses
};
const SortOrSplode::IndexFunction SortOrSplode::elevatorGateFunctions[GATE_STATE_COUNT] = {
    &SortOrSplode::elevatorGateIsClosed, &SortOrSplode::elevatorGateOpens, &SortOrSplode::elevatorGateIsOpen,
    &SortOrSplode::elevatorGateCloses
};
const SortOrSplode::IndexFunction SortOrSplode::doorFunctions[GATE_STATE_COUNT] = {
    &SortOrSplode::doorIsClosed, &SortOrSplode::doorOpens, &SortOrSplode::doorIsOpen, &SortOrSplode::doorCloses
};

static GXOamAttr leftDoor3[] = {
    SPRITE(0, 15, SPRITE_16X32, 23, 3),
    SPRITE(16, 15, SPRITE_8X32, 25, 3),
    SPRITE(0, -25, SPRITE_16X32, 151, 3),
    LAST_SPRITE(16, -25, SPRITE_8X32, 153, 3)
};

static GXOamAttr rightDoor3[] = {
    SPRITE(-16, -25, SPRITE_16X32 | SPRITE_FLIP_H, 151, 3),
    SPRITE(-24, -25, SPRITE_8X32 | SPRITE_FLIP_H, 153, 3),
    SPRITE(-16, 15, SPRITE_16X32 | SPRITE_FLIP_H, 23, 3),
    LAST_SPRITE(-24, 15, SPRITE_8X32 | SPRITE_FLIP_H, 25, 3)
};

static GXOamAttr leftDoor0[] = {
    SPRITE(-3, 0, SPRITE_8X16, 26, 3),
    SPRITE(-3, -16, SPRITE_8X16, 26, 3),
    SPRITE(-3, 16, SPRITE_8X8, 90, 3),
    SPRITE(-3, 24, SPRITE_8X8, 90, 3),
    LAST_SPRITE(-3, 32, SPRITE_8X8, 27, 3)
};

static GXOamAttr rightDoor0[] = {
    SPRITE(-5, 0, SPRITE_8X16, 26, 3),
    SPRITE(-5, 16, SPRITE_8X8, 90, 3),
    SPRITE(-5, 24, SPRITE_8X8, 90, 3),
    SPRITE(-5, 32, SPRITE_8X8, 27, 3),
    LAST_SPRITE(-5, -16, SPRITE_8X16, 26, 3)
};

static GXOamAttr rightDoor1[] = {
    SPRITE(-16, -17, SPRITE_16X32 | SPRITE_FLIP_H, 148, 3),
    SPRITE(-24, -17, SPRITE_8X32 | SPRITE_FLIP_H, 150, 3),
    SPRITE(-16, 15, SPRITE_16X16 | SPRITE_FLIP_H, 183, 3),
    SPRITE(-24, 15, SPRITE_8X16 | SPRITE_FLIP_H, 185, 3),
    SPRITE(-16, 31, SPRITE_16X8 | SPRITE_FLIP_H, 247, 3),
    LAST_SPRITE(-24, 31, SPRITE_8X8 | SPRITE_FLIP_H, 249, 3)
};

static GXOamAttr rightDoor2[] = {
    SPRITE(-16, 15, SPRITE_16X16 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-24, 15, SPRITE_8X16 | SPRITE_FLIP_H, 22, 3),
    SPRITE(-16, 31, SPRITE_16X8 | SPRITE_FLIP_H, 84, 3),
    SPRITE(-24, 31, SPRITE_8X8 | SPRITE_FLIP_H, 86, 3),
    SPRITE(-16, -17, SPRITE_16X16 | SPRITE_FLIP_H, 20, 3),
    SPRITE(-24, -17, SPRITE_8X16 | SPRITE_FLIP_H, 22, 3),
    SPRITE(-16, -1, SPRITE_16X8 | SPRITE_FLIP_H, 84, 3),
    LAST_SPRITE(-24, -1, SPRITE_8X8 | SPRITE_FLIP_H, 86, 3)
};

static GXOamAttr leftDoor2[] = {
    SPRITE(0, 15, SPRITE_16X16, 20, 3),
    SPRITE(16, 15, SPRITE_8X16, 22, 3),
    SPRITE(0, 31, SPRITE_16X8, 84, 3),
    SPRITE(16, 31, SPRITE_8X8, 86, 3),
    SPRITE(0, -17, SPRITE_16X16, 20, 3),
    SPRITE(16, -17, SPRITE_8X16, 22, 3),
    SPRITE(0, -1, SPRITE_16X8, 84, 3),
    LAST_SPRITE(16, -1, SPRITE_8X8, 86, 3)
};

static GXOamAttr leftDoor4[] = {
    SPRITE(-3, 16, SPRITE_8X16, 26, 3),
    SPRITE(-3, -32, SPRITE_8X16, 26, 3),
    SPRITE(-3, 0, SPRITE_8X8, 27, 3),
    SPRITE(-3, 48, SPRITE_8X8, 27, 3),
    SPRITE(-3, -16, SPRITE_8X8, 90, 3),
    SPRITE(-3, -8, SPRITE_8X8, 90, 3),
    SPRITE(-3, 32, SPRITE_8X8, 90, 3),
    LAST_SPRITE(-3, 40, SPRITE_8X8, 90, 3)
};

static GXOamAttr rightDoor4[] = {
    SPRITE(-5, 16, SPRITE_8X16, 26, 3),
    SPRITE(-5, 32, SPRITE_8X8, 90, 3),
    SPRITE(-5, 40, SPRITE_8X8, 90, 3),
    SPRITE(-5, 48, SPRITE_8X8, 27, 3),
    SPRITE(-5, -32, SPRITE_8X16, 26, 3),
    SPRITE(-5, -16, SPRITE_8X8, 90, 3),
    SPRITE(-5, -8, SPRITE_8X8, 90, 3),
    LAST_SPRITE(-5, 0, SPRITE_8X8, 27, 3)
};

static GXOamAttr leftDoor1[] = {
    SPRITE(0, -17, SPRITE_16X16, 148, 3),
    SPRITE(16, -17, SPRITE_8X16, 150, 3),
    SPRITE(0, -1, SPRITE_16X8, 212, 3),
    SPRITE(16, -1, SPRITE_8X8, 214, 3),
    SPRITE(0, 23, SPRITE_16X16, 215, 3),
    SPRITE(16, 23, SPRITE_8X16, 217, 3),
    SPRITE(0, 7, SPRITE_16X8, 244, 3),
    SPRITE(16, 7, SPRITE_8X8, 246, 3),
    SPRITE(0, 15, SPRITE_16X8, 183, 3),
    LAST_SPRITE(16, 15, SPRITE_8X8, 185, 3)
};

// From closed to open: the left one, then the right one.
static GXOamAttr* doorPictures[SortOrSplode::DOOR_COUNT * 5] = {
    leftDoor0, leftDoor1, leftDoor2, leftDoor3, leftDoor4,
    rightDoor0, rightDoor1, rightDoor2, rightDoor3, rightDoor4
};

static GXOamAttr elevatorEdge[] = {
    SPRITE(48, -8, SPRITE_32X8, 490, 3),
    SPRITE(16, -8, SPRITE_32X8, 490, 3),
    SPRITE(-16, -8, SPRITE_32X8, 490, 3),
    SPRITE(-48, -8, SPRITE_32X8, 490, 3),
    LAST_SPRITE(-80, -8, SPRITE_32X8, 490, 3)
};

static GXOamAttr* elevatorEdgePicture = elevatorEdge;

// ---------------------------------------------------------------- the elevator on the upper screen

void SortOrSplode::drawElevatorEdge()
{
    if (elevatorEdgeVisible)
        drawPictureOnUpper(elevatorEdgePicture, 128, 192, -1, 1);
}

void SortOrSplode::showElevatorEdge()
{
    elevatorEdgeVisible = true;
}

void SortOrSplode::updateElevator()
{
    s32 y;
    if (elevatorState == ELEVATOR_LEAVING) {
        elevatorY += ELEVATOR_SPEED;
        y = elevatorY >> 12;
        if (y >= ELEVATOR_WAY) {
            y = ELEVATOR_WAY;
            elevatorY = FX32(ELEVATOR_WAY);
            elevatorState = ELEVATOR_COMING;
            elevatorTimer = ELEVATOR_WAIT;
            Sound::playGameSFX(Sound::SFX_MGS_ELEVAT1);
            hideLeavingBombs();
        }
        setBG2Offset(0, y);
    } else if (elevatorState == ELEVATOR_COMING) {
        if (elevatorTimer != 0) {
            elevatorTimer--;
            if (elevatorTimer == 0)
                Sound::playGameSFX(Sound::SFX_MGS_ELEVAT2);
            return;
        }
        elevatorY -= ELEVATOR_SPEED;
        y = elevatorY >> 12;
        if (y <= 0) {
            y = 0;
            elevatorY = 0;
            elevatorState = ELEVATOR_STILL;
            Sound::playGameSFX(Sound::SFX_MGS_ELEVAT1);
        }
        setBG2Offset(0, y);
    }
}

void SortOrSplode::resetElevator()
{
    elevatorY = 0;
    elevatorState = ELEVATOR_STILL;
    elevatorTimer = 0;
    setBG2Offset(0, 0);
}

// ---------------------------------------------------------------- the rollers

void SortOrSplode::drawRollers()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        const Roller& roller = rollers[i];
        if (roller.visible) {
            const GXOamAttr* picture = largeRollerPictures[roller.frame];
            if (i == LOWER_GATE)
                picture = smallRollerPictures[roller.frame];
            drawPictureOnLower(picture, roller.x >> 12, roller.y >> 12, -1, 1);
        }
    }
}

void SortOrSplode::updateRollers()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        Roller& roller = rollers[i];
        if (roller.active) {
            roller.timer++;
            if (roller.timer >= 4) {
                roller.timer = 0;
                roller.frame++;
                roller.frame &= 3;
            }
        }
    }
}

void SortOrSplode::showRoller(s32 index)
{
    Roller& roller = rollers[index];
    roller.active = true;
    roller.visible = true;
    roller.x = FX32(128);
    roller.y = FX32(rollerY[index]);
    roller.timer = 0;
    roller.frame = 0;
}

void SortOrSplode::resetRollers()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        rollers[i].active = false;
        rollers[i].visible = false;
    }
}

void SortOrSplode::drawScore()
{
    drawPoints(getPoints(), 4);
}

// ---------------------------------------------------------------- the gate above the elevator

void SortOrSplode::closeElevatorGate()
{
    elevatorGates[0].state = GATE_CLOSING;
    Sound::playGameSFX(Sound::SFX_MGS_DOORCLS);
}

void SortOrSplode::openElevatorGate()
{
    elevatorGates[0].state = GATE_OPENING;
    Sound::playGameSFX(Sound::SFX_MGS_DOOROPN);
}

void SortOrSplode::drawElevatorGate()
{
    const ElevatorGate& gate = elevatorGates[0];
    if (gate.visible)
        drawPictureOnUpper(gatePictures[gate.frame], gate.x >> 12, gate.y >> 12, -1, 2);
}

void SortOrSplode::elevatorGateCloses(s32 index)
{
    ElevatorGate& gate = elevatorGates[index];
    if (gate.frame != 0) {
        gate.timer++;
        if (gate.timer >= 3) {
            gate.timer = 0;
            gate.frame--;
        }
    } else {
        gate.state = GATE_CLOSED;
    }
}

void SortOrSplode::elevatorGateIsOpen(s32 index)
{
}

void SortOrSplode::elevatorGateOpens(s32 index)
{
    ElevatorGate& gate = elevatorGates[index];
    if (gate.frame < GATE_LAST_FRAME) {
        gate.timer++;
        if (gate.timer < 3)
            return;
        gate.timer = 0;
        gate.frame++;
    }
    if (gate.frame >= GATE_LAST_FRAME) {
        gate.frame = GATE_LAST_FRAME;
        gate.state = GATE_OPEN;
    }
}

void SortOrSplode::elevatorGateIsClosed(s32 index)
{
    elevatorGates[index].timer = 0;
}

void SortOrSplode::updateElevatorGate()
{
    if (elevatorGates[0].active)
        (this->*elevatorGateFunctions[elevatorGates[0].state])(0);
}

void SortOrSplode::setupElevatorGate()
{
    ElevatorGate& gate = elevatorGates[0];
    gate.active = true;
    gate.state = GATE_CLOSED;
    gate.frame = 0;
    gate.visible = true;
    gate.timer = 0;
    gate.x = FX32(128);
    gate.y = FX32(8);
}

void SortOrSplode::resetElevatorGate()
{
    elevatorGates[0].active = false;
    elevatorGates[0].visible = false;
}

// ---------------------------------------------------------------- the doors at the sides

void SortOrSplode::drawDoors()
{
    for (s32 i = 0; i < DOOR_COUNT; i++) {
        s32 picture = i == LEFT_DOOR ? doors[i].frame : doors[i].frame + 5;
        drawPictureOnLower(doorPictures[picture], doors[i].x >> 12, doors[i].y >> 12, -1, -1);
    }
}

void SortOrSplode::doorCloses(s32 index)
{
    Gate& door = doors[index];
    if (door.frame != 0) {
        door.timer++;
        if (door.timer >= 4) {
            door.timer = 0;
            door.frame--;
        }
    } else {
        door.state = GATE_CLOSED;
    }
}

void SortOrSplode::doorIsOpen(s32 index)
{
    if (!countDown(doors[index].timer))
        doors[index].state = GATE_CLOSING;
}

void SortOrSplode::doorOpens(s32 index)
{
    Gate& door = doors[index];
    door.timer++;
    if (door.timer < 5)
        return;
    door.timer = 0;
    door.frame++;
    if (door.frame >= GATE_LAST_FRAME) {
        door.state = GATE_OPEN;
        door.timer = DOOR_OPEN_TIME;
    }
}

void SortOrSplode::doorIsClosed(s32 index)
{
    doors[index].timer = 0;
}

void SortOrSplode::updateDoors()
{
    for (s32 i = 0; i < DOOR_COUNT; i++) {
        if (doors[i].active)
            (this->*doorFunctions[doors[i].state])(i);
    }
}

void SortOrSplode::setupDoors()
{
    for (s32 i = 0; i < DOOR_COUNT; i++) {
        Gate& door = doors[i];
        door.active = true;
        door.state = GATE_CLOSED;
        door.visible = true;
        door.x = FX32(doorX[i]);
        door.y = FX32(doorY[i]);
        door.frame = 0;
        door.timer = 0;
    }
}

void SortOrSplode::openDoor(s32 index)
{
    Gate& door = doors[index];
    if (door.state == GATE_CLOSED) {
        door.state = GATE_OPENING;
        setBG0Offset(LIGHT_X, 0);
    } else if (door.state == GATE_OPEN) {
        door.timer = DOOR_OPEN_TIME;
    } else {
        door.state = GATE_OPENING;
    }
}

void SortOrSplode::resetDoors()
{
    for (s32 i = 0; i < DOOR_COUNT; i++) {
        doors[i].active = false;
        doors[i].visible = false;
    }
}

// ---------------------------------------------------------------- the gates. Once open they stay so.

void SortOrSplode::drawGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        const Gate& gate = gates[i];
        if (gate.visible) {
            const GXOamAttr* picture = i == UPPER_GATE ? gatePictures[gate.frame] : gateTopPictures[gate.frame];
            drawPictureOnLower(picture, gate.x >> 12, gate.y >> 12, -1, 2);
        }
    }
}

void SortOrSplode::gateCloses(s32 index)
{
    Gate& gate = gates[index];
    if (gate.frame != 0) {
        gate.timer++;
        if (gate.timer >= 3) {
            gate.timer = 0;
            gate.frame--;
        }
    } else {
        gate.state = GATE_CLOSED;
    }
}

void SortOrSplode::gateIsOpen(s32 index)
{
}

void SortOrSplode::gateOpens(s32 index)
{
    Gate& gate = gates[index];
    gate.timer++;
    if (gate.timer < 5)
        return;
    gate.timer = 0;
    gate.frame++;
    if (index == UPPER_GATE && (gate.frame == 2 || gate.frame == 4))
        rollers[UPPER_GATE].y += FX32(8);
    if (gate.frame == 3 && index == LOWER_GATE)
        showRoller(index);
    if (gate.frame >= GATE_LAST_FRAME)
        gate.state = GATE_OPEN;
}

void SortOrSplode::gateIsClosed(s32 index)
{
    gates[index].timer = 0;
}

void SortOrSplode::updateGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        if (gates[i].active)
            (this->*gateFunctions[gates[i].state])(i);
    }
}

void SortOrSplode::setupGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        Gate& gate = gates[i];
        gate.active = true;
        gate.state = GATE_CLOSED;
        gate.x = FX32(gateX[i]);
        gate.y = FX32(gateY[i]);
        gate.frame = 0;
        gate.timer = 0;
        gate.visible = true;
    }
}

void SortOrSplode::resetGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        gates[i].active = false;
        gates[i].visible = false;
    }
}

void SortOrSplode::openGate(s32 index)
{
    if (gates[index].state != GATE_CLOSED)
        return;
    gates[index].state = GATE_OPENING;
    Sound::playGameSFX(Sound::SFX_MGS_DOOROPN);
    if (index == UPPER_GATE)
        showRoller(index);
}

}
