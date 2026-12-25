// ov129
#include "Minigame/Games/BobombSuddenDeath.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_FIELD_SCREEN 0xCC05        // the same background as in Sort or Splode
#define FILE_FIELD_TILES 0xCC06
#define FILE_FIELD_PALETTE 0xCC07
#define FILE_BOMB_TILES 0xCC0D
#define FILE_BOMB_PALETTE 0xCC0E

#define BOMB_RADIUS 12                  // pixels, like all that follow
#define FIELD_WIDTH 256
#define FIELD_TOP 8
#define FIELD_BOTTOM 184
#define FIELD_MIDDLE_Y 96
#define ROOM_WIDTH 56
#define RIGHT_ROOM_X (FIELD_WIDTH - ROOM_WIDTH)
#define UPPER_ROOM_BOTTOM 72
#define LOWER_ROOM_TOP 136

#define BOMB_SPEED FX32(0.6)
#define THROW_SPEED FX32(4)             // up; it comes down again more slowly
#define FALL_SPEED FX32(2)
#define THROW_ACCELERATION FX32(0.0625)

#define FUSE_TIME 512                   // frames
#define FLASH_TIME 128                  // the last ones, when it flashes
#define DROP_FUSE_TIME 64               // added when a player lets go of it
#define SPAWN_PAUSE 420                 // after a large room's Bob-ombs

#define UPPER_ROOM_SIZE 5               // Bob-ombs until it is full
#define LOWER_ROOM_SIZE 10

// A room's picture in the background. It is taller than the room, whose floor swings up and down after it has been emptied.
#define ROOM_TILE_COLUMNS 6
#define ROOM_TILE_ROWS 9
#define ROOM_FLOOR_TILES (3 * ROOM_TILE_COLUMNS)        // where the part that moves begins
#define ROOM_FRAME_COUNT 8

static const u8 roomFloorRows[ROOM_FRAME_COUNT + 1] = { 7, 9, 8, 9, 8, 9, 8, 7, 6 };       // that can be seen
static const s32 suddenDeathGateX[] = { 128, 128, 128, 128 };
static const s32 suddenDeathGateY[] = { 8, 184, 8, 184 };
static const u16 roomFrameTimes[ROOM_FRAME_COUNT] = { 2, 4, 1, 2, 1, 120, 2, 1 };
static const s32 suddenDeathRollerY[] = { 16, 180, 16, 180 };
static const s32 roomColumns[] = { 1, 1, 25, 25, 1, 1, 25, 25 };
static const s32 roomRows[] = { 0, 14, 0, 14, 0, 14, 0, 14 };

extern const u16 lowerLeftRoomTiles[72];
extern const u16 upperRightRoomTiles[72];
extern const u16 lowerRightRoomTiles[72];
extern const u16 upperLeftRoomTiles[72];

const BobombSuddenDeath::IndexFunction BobombSuddenDeath::roomFunctions[ROOM_STATE_COUNT] = {
    &BobombSuddenDeath::waitRoom, &BobombSuddenDeath::rockRoom, &BobombSuddenDeath::resetRoom
};
const BobombSuddenDeath::StepFunction BobombSuddenDeath::stepFunctions[STEP_COUNT] = {
    &BobombSuddenDeath::setupPlay, &BobombSuddenDeath::updatePlay, &BobombSuddenDeath::updateEnd
};
const BobombSuddenDeath::IndexFunction BobombSuddenDeath::throwFunctions[THROW_STEP_COUNT] = {
    &BobombSuddenDeath::startThrow, &BobombSuddenDeath::throwUp, &BobombSuddenDeath::throwDown, &BobombSuddenDeath::endThrow
};
const BobombSuddenDeath::IndexFunction BobombSuddenDeath::gateFunctions[GATE_STATE_COUNT] = {
    &BobombSuddenDeath::waitGateClosed, &BobombSuddenDeath::openGate, &BobombSuddenDeath::waitGateOpen,
    &BobombSuddenDeath::closeGate
};
const BobombSuddenDeath::IndexFunction BobombSuddenDeath::bombFunctions[BOMB_STATE_COUNT] = {
    &BobombSuddenDeath::updateComing, &BobombSuddenDeath::updateWalking, &BobombSuddenDeath::updateHeld,
    &BobombSuddenDeath::updateLast, &BobombSuddenDeath::updateExploding, &BobombSuddenDeath::updateInRoom,
    &BobombSuddenDeath::updateThrown
};

// The frames of a Bob-omb's animations, by Animation: numbers of suddenDeathBombPictures[], and how long each one stays.
static const u8 suddenDeathPinkStanding[] = { 0, 1 };
static const u8 suddenDeathBlackStanding[] = { 2, 3 };
static const u8 suddenDeathStandingTimes[] = { 8, 8 };
static const u8 suddenDeathPinkWalking[] = { 4, 5, 4, 5 };
static const u8 suddenDeathWalkingTimes[] = { 5, 5, 5, 5 };
static const u8 suddenDeathBlackWalking[] = { 6, 7, 6, 7 };
static const u8 suddenDeathBlackFlashing[] = { 12, 13, 14, 15 };
static const u8 suddenDeathFlashingTimes[] = { 3, 3, 3, 3 };
static const u8 suddenDeathAnimationLengths[BobombSuddenDeath::ANIMATION_COUNT] = { 2, 4, 4, 6 };
static const u8 suddenDeathPinkFlashing[] = { 10, 11, 14, 15 };
static const u8 suddenDeathExplodingTimes[] = { 12, 6, 6, 6, 6, 6 };
static const u8 suddenDeathBlackExploding[] = { 17, 19, 20, 21, 22, 23 };
static const u8 suddenDeathPinkExploding[] = { 16, 19, 20, 21, 22, 23 };

static const u8* const suddenDeathPinkFrames[] = {
    suddenDeathPinkStanding, suddenDeathPinkWalking, suddenDeathPinkFlashing, suddenDeathPinkExploding
};
static const u8* const suddenDeathBlackFrames[] = {
    suddenDeathBlackStanding, suddenDeathBlackWalking, suddenDeathBlackFlashing, suddenDeathBlackExploding
};
static const u8* const suddenDeathFrameTimes[] = {
    suddenDeathStandingTimes, suddenDeathWalkingTimes, suddenDeathFlashingTimes, suddenDeathExplodingTimes
};

static const u16* const roomTiles[] = { upperLeftRoomTiles, lowerLeftRoomTiles, upperRightRoomTiles, lowerRightRoomTiles };

static const u32 bobombSuddenDeathArchives[] = { 0xC, 0x2F };
GameProfile bobombSuddenDeathProfile = {
    createBobombSuddenDeath, SCENE_VS_BOB_OMB_SUDDEN_DEATH, SCENE_VS_BOB_OMB_SUDDEN_DEATH, GameScene::MUSIC_STARTS_OVER,
    Sound::BGM_BOMB, bobombSuddenDeathArchives
};

static const GXOamAttr* const suddenDeathBombPictures[] = {
    pinkBobombPicture0, pinkBobombPicture1, blackBobombPicture0, blackBobombPicture1,
    litPinkBobombPicture0, litPinkBobombPicture1, litBlackBobombPicture0, litBlackBobombPicture1,
    litGoldBobombPicture0, litGoldBobombPicture1, flashingPinkBobombPicture0, flashingPinkBobombPicture1,
    flashingBlackBobombPicture0, flashingBlackBobombPicture1, flashingGoldBobombPicture0, flashingGoldBobombPicture1,
    swollenPinkBobombPicture, swollenBlackBobombPicture, swollenGoldBobombPicture,
    bobombBlastPicture0, bobombBlastPicture1, bobombBlastPicture2, bobombBlastPicture3, bobombBlastPicture4
};

BobombSuddenDeath::~BobombSuddenDeath()
{
}

// ---------------------------------------------------------------- the rooms

void BobombSuddenDeath::drawRoom(s32 index)
{
    const Room& room = rooms[index];
    const u16* tiles = roomTiles[index & (LOWER | RIGHT_ROOM)];
    u8 floorRow = ROOM_TILE_ROWS - roomFloorRows[room.frame];
    u16 tile = 0;
    for (s32 row = 0; row < ROOM_TILE_ROWS; row++) {
        if (row == floorRow)
            tile = ROOM_FLOOR_TILES;
        bool above = teams[Net::localAid] == 0 ? (index & OTHER_TEAM_ROOM) != 0 : (index & OTHER_TEAM_ROOM) == 0;
        u16* screen = (u16*)(above ? G2_GetBG3ScrPtr() : G2S_GetBG3ScrPtr());
        screen += (room.row + row) * 32 + room.column;
        for (s32 column = 0; column < ROOM_TILE_COLUMNS; column++)
            MIi_CpuClear16(tiles[tile++], screen++, sizeof(u16));
    }
}

void BobombSuddenDeath::resetRoom(s32 index)
{
    rooms[index].state = ROOM_STILL;
    drawRoom(index);
}

void BobombSuddenDeath::rockRoom(s32 index)
{
    Room& room = rooms[index];
    room.timer++;
    if (room.timer < roomFrameTimes[room.frame])
        return;
    room.timer = 0;
    room.frame++;
    drawRoom(index);
    if (room.frame >= ROOM_FRAME_COUNT) {
        room.timer = 0;
        room.state = ROOM_STILL;
    }
}

void BobombSuddenDeath::waitRoom(s32 index)
{
}

void BobombSuddenDeath::emptyRoom(s32 index)
{
    Room& room = rooms[index];
    if (room.state != ROOM_STILL)
        return;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        s32 team = (index & OTHER_TEAM_ROOM) ? 1 : 0;
        s32 black = (index & RIGHT_ROOM) ? 1 : 0;
        if (!bomb.active || bomb.state != BOMB_IN_ROOM || bomb.team != team || bomb.black != black)
            continue;
        if ((index & LOWER) ? bomb.y >= FX32(FIELD_MIDDLE_Y) : bomb.y <= FX32(FIELD_MIDDLE_Y)) {
            bomb.state = BOMB_THROWN;
            bomb.throwStep = THROW_START;
        }
    }
    Sound::playGameSFX(Sound::SFX_MGT_CUR_KORA_CLASH);
    room.state = ROOM_ROCKING;
    room.timer = 0;
    room.frame = 0;
}

void BobombSuddenDeath::updateRooms()
{
    for (s32 i = 0; i < ROOM_COUNT; i++)
        (this->*roomFunctions[rooms[i].state])(i);
}

void BobombSuddenDeath::setupRooms()
{
    for (s32 i = 0; i < ROOM_COUNT; i++) {
        rooms[i].column = roomColumns[i];
        rooms[i].row = roomRows[i];
        rooms[i].timer = 0;
        rooms[i].state = ROOM_STILL;
    }
}

// ---------------------------------------------------------------- the rollers

void BobombSuddenDeath::drawRollers()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        const Roller& roller = rollers[i];
        if (roller.visible) {
            const GXOamAttr* picture = (i & LOWER) ? smallRollerPictures[roller.frame] : largeRollerPictures[roller.frame];
            drawPictureOn(picture, roller.x >> 12, roller.y >> 12, getSide(roller.team), 2);
        }
    }
}

void BobombSuddenDeath::updateRollers()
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

void BobombSuddenDeath::showRoller(s32 index, s32 team)
{
    Roller& roller = rollers[index];
    roller.active = true;
    roller.visible = true;
    roller.x = FX32(FIELD_WIDTH / 2);
    roller.y = FX32(suddenDeathRollerY[index]);
    roller.timer = 0;
    roller.frame = 0;
    roller.team = team;
}

void BobombSuddenDeath::resetRollers()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        rollers[i].active = false;
        rollers[i].visible = false;
    }
}

// ---------------------------------------------------------------- the gates. Once open they stay so.

void BobombSuddenDeath::openTeamGate(s32 index, s32 team)
{
    if (team != 0)
        index += OTHER_TEAM_GATE;
    Gate& gate = gates[index];
    if (gate.state != GATE_CLOSED)
        return;
    gate.state = GATE_OPENING;
    Sound::playGameSFX(Sound::SFX_MGS_DOOROPN);
    if (!(index & LOWER))
        showRoller(index, gate.team);
}

void BobombSuddenDeath::drawGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        const Gate& gate = gates[i];
        if (gate.visible) {
            const GXOamAttr* picture = (i & LOWER) ? gateTopPictures[gate.frame] : gatePictures[gate.frame];
            drawPictureOn(picture, gate.x >> 12, gate.y >> 12, getSide(gate.team), 2);
        }
    }
}

void BobombSuddenDeath::closeGate(s32 index)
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

void BobombSuddenDeath::waitGateOpen(s32 index)
{
}

void BobombSuddenDeath::openGate(s32 index)
{
    Gate& gate = gates[index];
    gate.timer++;
    if (gate.timer < 5)
        return;
    gate.timer = 0;
    gate.frame++;
    if (!(index & LOWER) && (gate.frame == 2 || gate.frame == 4))
        rollers[index & OTHER_TEAM_GATE].y += FX32(8);
    if (gate.frame == 3 && (index & LOWER))
        showRoller(index, gate.team);
    if (gate.frame >= 4)
        gate.state = GATE_OPEN;
}

void BobombSuddenDeath::waitGateClosed(s32 index)
{
    gates[index].timer = 0;
}

void BobombSuddenDeath::updateGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        if (gates[i].active)
            (this->*gateFunctions[gates[i].state])(i);
    }
}

void BobombSuddenDeath::setupGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        Gate& gate = gates[i];
        gate.active = true;
        gate.visible = true;
        gate.state = GATE_CLOSED;
        gate.x = FX32(suddenDeathGateX[i]);
        gate.y = FX32(suddenDeathGateY[i]);
        gate.frame = 0;
        gate.timer = 0;
        gate.team = (i & OTHER_TEAM_GATE) ? 1 : 0;
    }
}

void BobombSuddenDeath::resetGates()
{
    for (s32 i = 0; i < GATE_COUNT; i++) {
        gates[i].active = false;
        gates[i].visible = false;
    }
}

// ---------------------------------------------------------------- the Bob-ombs

static inline void setState(BobombSuddenDeath::Bomb& bomb, s32 state, s32 animation)
{
    bomb.state = state;
    bomb.animation = animation;
    bomb.frame = 0;
    bomb.animationTimer = 0;
}

static inline void move(BobombSuddenDeath::Bomb& bomb)
{
    bomb.x += FX_Mul(FX_CosIdx(bomb.angle), bomb.speed);
    bomb.y += FX_Mul(FX_SinIdx(bomb.angle), bomb.speed);
}

static inline void turnAroundX(BobombSuddenDeath::Bomb& bomb, s32 x)
{
    bomb.angle = 0x8000 - bomb.angle;
    bomb.x = FX32(x);
}

static inline void turnAroundY(BobombSuddenDeath::Bomb& bomb, s32 y)
{
    bomb.angle = -bomb.angle;
    bomb.y = FX32(y);
}

static inline bool isInRoom(const BobombSuddenDeath::Bomb& bomb, bool right)
{
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    return (right ? x > RIGHT_ROOM_X : x < ROOM_WIDTH) && (y < UPPER_ROOM_BOTTOM || y > LOWER_ROOM_TOP);
}

void BobombSuddenDeath::dropBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    holding[bomb.holder] = false;
    bomb.state = BOMB_WALKING;
    bomb.fuse += DROP_FUSE_TIME;
    bomb.holder = NO_PLAYER;
    checkRightRoom(index);
    checkWrongRoom(index);
}

void BobombSuddenDeath::explodeRest(s32 index)
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active && i != index && bombs[i].team == bombs[index].team) {
            bombs[i].state = BOMB_LAST;
            bombs[i].timer = 32;
        }
    }
}

inline void BobombSuddenDeath::lose(s32 index)
{
    Bomb& bomb = bombs[index];
    if (!lost)
        losingTeam = bomb.team;
    lost = true;
    bomb.fuse = 0;
    setState(bomb, BOMB_EXPLODING, EXPLODING);
    explodeRest(index);
}

void BobombSuddenDeath::checkWrongRoom(s32 index)
{
    if (isInRoom(bombs[index], !bombs[index].black))
        lose(index);
}

void BobombSuddenDeath::checkRightRoom(s32 index)
{
    Bomb& bomb = bombs[index];
    if (isInRoom(bomb, bomb.black)) {
        setState(bomb, BOMB_IN_ROOM, STANDING);
        bomb.speed = BOMB_SPEED;
        Sound::playSFXAt(Sound::SFX_MGS_BSMKDWN, bomb.x);
    }
}

void BobombSuddenDeath::checkTouch(s32 index)
{
    if (lost)
        return;
    Bomb& bomb = bombs[index];
    for (s32 player = 0; player < Touch::CONSOLE_COUNT; player++) {
        const Touch::State& touch = Touch::consoles[player];
        if (!Touch::isPressed(touch) || !(Net::consoleStates[player] & Net::CONSOLE_PAIRED))
            continue;
        // The game looks at one of the first four Bob-ombs here, not at this one.
        if (bombs[player].holder != NO_PLAYER || teams[player] != bomb.team || holding[player])
            continue;
        s32 x = touch.x - (bomb.x >> 12);
        s32 y = touch.y - (bomb.y >> 12);
        if (x <= 12 && x >= -12 && y <= 15 && y >= -15) {
            holding[player] = true;
            bomb.holder = player;
            bomb.animation = WALKING;
            bomb.state = BOMB_HELD;
            bomb.grabX = FX32(x);
            bomb.grabY = FX32(y);
            Sound::playSFXAt(Sound::SFX_MGS_TUKAMU, bomb.x);
            return;
        }
    }
}

// Out of a room's corner on the side where it is in less far.
static inline void pushOut(BobombSuddenDeath::Bomb& bomb, s32 x, s32 y, s32 depthX, s32 depthY)
{
    if (depthX < depthY) {
        turnAroundX(bomb, x);
    } else if (depthX > depthY) {
        turnAroundY(bomb, y);
    } else {
        bomb.x = FX32(x);
        bomb.y = FX32(y);
        bomb.angle += 0x8000;
    }
}

void BobombSuddenDeath::collideBomb(s32 index)
{
    enum {
        LEFT_X = ROOM_WIDTH + BOMB_RADIUS,
        RIGHT_X = RIGHT_ROOM_X - BOMB_RADIUS,
        UPPER_Y = UPPER_ROOM_BOTTOM + BOMB_RADIUS,
        LOWER_Y = LOWER_ROOM_TOP - BOMB_RADIUS
    };

    Bomb& bomb = bombs[index];
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    if (x + BOMB_RADIUS > FIELD_WIDTH)
        turnAroundX(bomb, FIELD_WIDTH - BOMB_RADIUS);
    else if (x - BOMB_RADIUS < 0)
        turnAroundX(bomb, BOMB_RADIUS);
    if (y + BOMB_RADIUS > FIELD_BOTTOM)
        turnAroundY(bomb, FIELD_BOTTOM - BOMB_RADIUS);
    else if (y - BOMB_RADIUS < FIELD_TOP)
        turnAroundY(bomb, FIELD_TOP + BOMB_RADIUS);

    s32 room = -1;
    x = bomb.x >> 12;
    y = bomb.y >> 12;
    if (x < LEFT_X && y < UPPER_Y) {
        pushOut(bomb, LEFT_X, UPPER_Y, LEFT_X - x, UPPER_Y - y);
        room = 0;
    }
    if (x < LEFT_X && y > LOWER_Y) {
        pushOut(bomb, LEFT_X, LOWER_Y, LEFT_X - x, y - LOWER_Y);
        room = LOWER;
    }
    if (x > RIGHT_X && y < UPPER_Y) {
        pushOut(bomb, RIGHT_X, UPPER_Y, x - RIGHT_X, UPPER_Y - y);
        room = RIGHT_ROOM;
    }
    if (x > RIGHT_X && y > LOWER_Y) {
        pushOut(bomb, RIGHT_X, LOWER_Y, x - RIGHT_X, y - LOWER_Y);
        room = RIGHT_ROOM | LOWER;
    }

    // Into a room that is just being emptied it can't be dragged.
    if (room < 0 || bomb.state != BOMB_HELD)
        return;
    if (bomb.holder != 0)
        room += OTHER_TEAM_ROOM;
    if (rooms[room].state != ROOM_STILL)
        dropBomb(index);
}

void BobombSuddenDeath::animateBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.animationTimer++;
    s32 frame = bomb.frame;
    if (bomb.animation != EXPLODING && bomb.animation != STANDING && !lost) {
        bomb.soundID = Sound::runSound(bomb.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_BSMOKE, Sound::SET_PAN, 0, 0,
                                       Sound::getPan(bomb.x), 0);
    }
    if (bomb.animationTimer >= suddenDeathFrameTimes[bomb.animation][frame]) {
        bomb.animationTimer = 0;
        frame++;
        if (bomb.animation != EXPLODING && bomb.state != BOMB_HELD
            && !(bomb.animation == STANDING && bomb.state == BOMB_IN_ROOM) && !lost && bomb.active == true)
            Sound::playSFXAt(bomb.black ? Sound::SFX_MGS_BSTEP_B : Sound::SFX_MGS_BSTPE_R, bomb.x);
        if (bomb.animation == EXPLODING && frame == 1)
            Sound::playSFXAt(Sound::SFX_MGS_BOMBOM, bomb.x);
    }
    if (frame >= suddenDeathAnimationLengths[bomb.animation]) {
        if (bomb.animation == EXPLODING) {
            bomb.active = false;
            bomb.visible = false;
        }
        frame = 0;
    }
    bomb.frame = frame;
}

void BobombSuddenDeath::endThrow(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.state = BOMB_COMING;
    bomb.throwStep = THROW_START;
    bomb.holder = NO_PLAYER;
    bomb.fuse = FUSE_TIME;
    bomb.angle = getSharedRandomBelow(32) << 11;
}

void BobombSuddenDeath::throwDown(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.y += bomb.speed;
    bomb.speed += THROW_ACCELERATION;
    if (bomb.y >= bomb.landingY) {
        bomb.y = bomb.landingY;
        bomb.throwStep++;
    }
}

void BobombSuddenDeath::throwUp(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.y -= bomb.speed;
    bomb.speed += THROW_ACCELERATION;
    if (bomb.y >> 12 >= -24)
        return;
    if (lost) {
        bomb.active = false;
        bomb.visible = false;
        return;
    }

    // To the other team, anywhere but into a room.
    bomb.throwStep++;
    s32 x = (getSharedRandomBelow(15) + 1) * 16;
    s32 y = (getSharedRandomBelow(11) + 1) * 16;
    if (y <= 80 || y >= 128) {
        if (x <= 64)
            x += 64;
        if (x >= 192)
            x -= 64;
    }
    bomb.x = FX32(x);
    bomb.y = FX32(y - 208);
    bomb.landingY = FX32(y);
    bomb.speed = FALL_SPEED;
    bomb.team ^= 1;
}

void BobombSuddenDeath::startThrow(s32 index)
{
    bombs[index].speed = THROW_SPEED;
    bombs[index].throwStep++;
}

void BobombSuddenDeath::updateThrown(s32 index)
{
    (this->*throwFunctions[bombs[index].throwStep])(index);
}

void BobombSuddenDeath::updateInRoom(s32 index)
{
    Bomb& bomb = bombs[index];
    move(bomb);
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    s32 left = bomb.black ? RIGHT_ROOM_X : 0;
    s32 right = left + ROOM_WIDTH;
    if (x - BOMB_RADIUS < left)
        turnAroundX(bomb, left + BOMB_RADIUS);
    if (x + BOMB_RADIUS > right)
        turnAroundX(bomb, right - BOMB_RADIUS);

    if (y - BOMB_RADIUS < FIELD_TOP)
        turnAroundY(bomb, FIELD_TOP + BOMB_RADIUS);
    else if (y + BOMB_RADIUS > FIELD_BOTTOM)
        turnAroundY(bomb, FIELD_BOTTOM - BOMB_RADIUS);
    else if (y < FIELD_MIDDLE_Y && y + BOMB_RADIUS > UPPER_ROOM_BOTTOM)
        turnAroundY(bomb, UPPER_ROOM_BOTTOM - BOMB_RADIUS);
    else if (y > FIELD_MIDDLE_Y && y - BOMB_RADIUS < LOWER_ROOM_TOP)
        turnAroundY(bomb, LOWER_ROOM_TOP + BOMB_RADIUS);
}

void BobombSuddenDeath::updateExploding(s32 index)
{
}

void BobombSuddenDeath::updateLast(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        if (bomb.timer < 0)
            bomb.timer = 0;
    } else {
        setState(bomb, BOMB_EXPLODING, EXPLODING);
    }
}

void BobombSuddenDeath::updateHeld(s32 index)
{
    Bomb& bomb = bombs[index];
    const Touch::State& touch = Touch::consoles[bomb.holder];
    if (!touch.down) {
        dropBomb(index);
        return;
    }
    bomb.x = FX32(touch.x) - bomb.grabX;
    bomb.y = FX32(touch.y) - bomb.grabY;
    collideBomb(index);
    if (bomb.state == BOMB_WALKING)
        return;
    bomb.x = FX32(touch.x) - bomb.grabX;
    bomb.y = FX32(touch.y) - bomb.grabY;
    bomb.lastX = bomb.x;
    bomb.lastY = bomb.y;
}

void BobombSuddenDeath::updateWalking(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.fuse == 0) {
        lose(index);
        return;
    }
    if (!lost)
        bomb.fuse--;
    if (bomb.fuse < 0)
        bomb.fuse = 0;
    if (bomb.fuse <= FLASH_TIME && bomb.animation != FLASHING)
        bomb.animation = FLASHING;

    move(bomb);
    collideBomb(index);
    checkTouch(index);
    bomb.lastX = bomb.x;
    bomb.lastY = bomb.y;
}

void BobombSuddenDeath::updateComing(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        return;
    }
    bomb.visible = true;
    bomb.speed = BOMB_SPEED;
    bomb.animation = WALKING;
    bomb.frame = 0;
    bomb.state = BOMB_WALKING;
}

void BobombSuddenDeath::checkLost()
{
    if (!lost)
        return;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active && bombs[i].team == losingTeam)
            return;
    }
    s32 winners[Touch::CONSOLE_COUNT];
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++)
        winners[i] = false;
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        if (teams[i] != losingTeam)
            winners[i] = true;
    }
    if (winners[Net::localAid])
        startEndSequence(VersusEndSequence::WIN);
    else
        startEndSequence(VersusEndSequence::LOSE_2);
    step = END;
    Sound::lowerMusic();
}

void BobombSuddenDeath::checkRooms()
{
    s32 counts[ROOM_COUNT] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        const Bomb& bomb = bombs[i];
        if (bomb.active && bomb.state == BOMB_IN_ROOM) {
            s32 room = bomb.y < FX32(FIELD_MIDDLE_Y) ? 0 : LOWER;
            if (bomb.black)
                room |= RIGHT_ROOM;
            if (bomb.team != 0)
                room |= OTHER_TEAM_ROOM;
            counts[room]++;
        }
    }
    for (s32 i = 0; i < ROOM_COUNT; i++) {
        if (i & LOWER) {
            if (counts[i] >= LOWER_ROOM_SIZE) {
                spawnPauses[(i & OTHER_TEAM_ROOM) ? 0 : 1] = SPAWN_PAUSE;
                emptyRoom(i);
            }
        } else if (counts[i] >= UPPER_ROOM_SIZE) {
            emptyRoom(i);
        }
    }
}

void BobombSuddenDeath::drawBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        const Bomb& bomb = bombs[i];
        if (bomb.visible) {
            const u8* frames = bomb.black ? suddenDeathBlackFrames[bomb.animation] : suddenDeathPinkFrames[bomb.animation];
            drawPictureOn(suddenDeathBombPictures[frames[bomb.frame]], bomb.x >> 12, bomb.y >> 12, getSide(bomb.team), 1);
        }
    }
}

void BobombSuddenDeath::updateBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active) {
            (this->*bombFunctions[bombs[i].state])(i);
            animateBomb(i);
        }
    }
    checkRooms();
}

void BobombSuddenDeath::spawnBombs()
{
    if (lost)
        return;
    for (s32 i = 0; i < 2; i++) {
        if (spawnPauses[i] != 0)
            spawnPauses[i]--;
    }
    if (spawnedCount >= MAX_SPAWNED_BOMBS)
        return;
    if (spawnTimer != 0) {
        spawnTimer--;
        if (spawnTimer < 0)
            spawnTimer = 0;
        return;
    }

    for (s32 team = 0; team < 2; team++) {
        for (s32 i = 0; i < MAX_BOMBS; i++) {
            Bomb& bomb = bombs[i];
            if (bomb.active || spawnPauses[team] != 0)
                continue;
            bomb.active = true;
            bomb.state = BOMB_COMING;
            bomb.throwStep = THROW_START;
            bomb.timer = 4;
            bomb.fuse = FUSE_TIME;
            bomb.x = FX32(FIELD_WIDTH / 2);
            bomb.holder = NO_PLAYER;
            bomb.team = team;
            if (getSharedRandomBelow(8) & 1) {
                bomb.y = FX32(FIELD_TOP);
                bomb.angle = (getSharedRandomBelow(9) << 11) + 0x2000;
                openTeamGate(0, team);
            } else {
                bomb.y = FX32(FIELD_BOTTOM);
                bomb.angle = (getSharedRandomBelow(9) << 11) + 0xA000;
                openTeamGate(LOWER, team);
            }
            bomb.black = (getSharedRandomBelow(8) & 1) ? true : false;
            spawnedCount++;
            break;
        }
    }
    spawnTimer = 96;
    if (spawnedCount >= 40)
        spawnTimer = 288;
    else if (spawnedCount >= 26)
        spawnTimer = 192;
}

void BobombSuddenDeath::resetBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        bombs[i].active = false;
        bombs[i].visible = false;
        bombs[i].holder = 0;
        bombs[i].team = 0;
    }
}

// ---------------------------------------------------------------- the game

void BobombSuddenDeath::updateEnd()
{
    updateBombs();
    updateGates();
}

void BobombSuddenDeath::updatePlay()
{
    spawnBombs();
    updateBombs();
    updateGates();
    checkLost();
}

void BobombSuddenDeath::setupPlay()
{
    setupTeams();
    setupGates();
    step = PLAY;
}

void BobombSuddenDeath::setupTeams()
{
    teams[0] = 0;
    teams[1] = 1;
    teams[2] = 0;
    teams[3] = 1;
}

void BobombSuddenDeath::reset()
{
    for (s32 i = 0; i < Touch::CONSOLE_COUNT; i++) {
        holding[i] = false;
        teams[i] = 0;
    }
    lost = false;
    losingTeam = 0;
    resetBombs();
    resetGates();
    resetRollers();
    setupRooms();
    spawnPauses[0] = spawnPauses[1] = 0;
}

void BobombSuddenDeath::restart(s32 step)
{
    reset();
    this->step = SETUP;
}

s32 BobombSuddenDeath::onRender()
{
    drawGates();
    drawBombs();
    drawRollers();
    return 1;
}

s32 BobombSuddenDeath::onUpdate()
{
    (this->*stepFunctions[step])();
    updateRollers();
    updateRooms();
    return 1;
}

s32 BobombSuddenDeath::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_FIELD_TILES, G2_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_FIELD_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_FIELD_SCREEN, G2_GetBG3ScrPtr);
    void* tiles = FS::loadExtFile(FILE_BOMB_TILES);
    void* palette = FS::loadExtFile(FILE_BOMB_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 4, 0));
    loadGraphics(FILE_FIELD_TILES, G2S_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_FIELD_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_FIELD_SCREEN, G2S_GetBG3ScrPtr);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    setupGates();
    return 1;
}

Object* createBobombSuddenDeath()
{
    return new BobombSuddenDeath;
}

}
