// ov128
#include "Minigame/Games/SortOrSplode.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/GameFiles.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/Program.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define FILE_ELEVATOR_SCREEN 0xCC00
#define FILE_LIGHT_SCREEN 0xCC01                // a circle of light around the elevator,
#define FILE_LOWER_SCREEN 0xCC02
#define FILE_UPPER_SCREEN 0xCC03
#define FILE_SHADOW_SCREEN 0xCC04               // and the dark while nothing happens there
#define FILE_BG_TILES 0xCC06
#define FILE_BG_PALETTE 0xCC07
#define FILE_SPRITE_TILES 0xCC0D
#define FILE_SPRITE_PALETTE 0xCC0E

#define NO_TILE 0xB100                          // an empty one of the background's

#define BOMB_RADIUS 12                          // pixels, like all that follow
#define CORNER_RADIUS 15                        // of a room's corners
#define FIELD_WIDTH 256
#define FIELD_BOTTOM 184
#define LEFT_ROOM_EDGE 64
#define RIGHT_ROOM_EDGE 192
#define ROOM_TOP 64
#define ROOM_BOTTOM 128
#define ROOM_MIDDLE_Y 96

#define BOMB_SPEED FX32(0.6)
#define LEAVE_SPEED FX32(4)

#define FUSE_TIME 512                           // frames
#define FLASH_TIME 64                           // the last ones, when it flashes
#define DROP_FUSE_TIME 64                       // added when the player lets go of it
#define LAST_TIME 32                            // until the others blow up
#define LOSS_TIME 96

static const u16 wavePauses[SortOrSplode::WAVE_COUNT] = { 96, 96, 96, 72, 48, 96, 72, 72, 96, 32, 96, 72, 96 };

const SortOrSplode::StepFunction SortOrSplode::countFunctions[COUNT_STEP_COUNT] = {
    &SortOrSplode::sendBombs, &SortOrSplode::waitForBombs, &SortOrSplode::countBombs, &SortOrSplode::endCount
};
const SortOrSplode::IndexFunction SortOrSplode::leaveFunctions[LEAVE_STEP_COUNT] = {
    &SortOrSplode::walkToDoor, &SortOrSplode::walkThroughDoor, &SortOrSplode::waitAboveElevator,
    &SortOrSplode::walkToPlace, &SortOrSplode::stayAtPlace
};
const SortOrSplode::StepFunction SortOrSplode::stepFunctions[STEP_COUNT] = {
    &SortOrSplode::setupPlay, &SortOrSplode::startPlay, &SortOrSplode::updatePlay, &SortOrSplode::updateCount,
    &SortOrSplode::updateEnd
};
const SortOrSplode::IndexFunction SortOrSplode::bombFunctions[BOMB_STATE_COUNT] = {
    &SortOrSplode::updateComing, &SortOrSplode::updateWalking, &SortOrSplode::updateHeld, &SortOrSplode::updateLast,
    &SortOrSplode::updateExploding, &SortOrSplode::updateInRoom, &SortOrSplode::updateLeaving
};

// The frames of a Bob-omb's animations, by Animation: numbers of bombPictures[], and how long each one stays.
static const u8 pinkStanding[] = { 0, 1 };
static const u8 standingTimes[] = { 8, 8 };
static const u8 blackStanding[] = { 2, 3 };
static const u8 walkingTimes[] = { 5, 5, 5, 5 };
static const u8 blackWalking[] = { 6, 7, 6, 7 };
static const u8 animationLengths[SortOrSplode::ANIMATION_COUNT] = { 2, 4, 4, 6 };
static const u8 flashingTimes[] = { 3, 3, 3, 3 };
static const u8 pinkWalking[] = { 4, 5, 4, 5 };
static const u8 blackFlashing[] = { 12, 13, 14, 15 };
static const u8 pinkFlashing[] = { 10, 11, 14, 15 };
static const u8 blackExploding[] = { 17, 19, 20, 21, 22, 23 };
static const u8 explodingTimes[] = { 12, 6, 6, 6, 6, 6 };
static const u8 pinkExploding[] = { 16, 19, 20, 21, 22, 23 };

static const u8* const pinkFrames[] = { pinkStanding, pinkWalking, pinkFlashing, pinkExploding };
static const u8* const blackFrames[] = { blackStanding, blackWalking, blackFlashing, blackExploding };
static const u8* const frameTimes[] = { standingTimes, walkingTimes, flashingTimes, explodingTimes };

static u32 sortOrSplodeArchives[] = { FS::Archive::ARCHIVE_BOMTHROW, FS::Archive::ARCHIVE_END };

GameProfile sortOrSplodeProfile = {
    SortOrSplode::create, SCENE_SORT_OR_SPLODE, SCENE_SORT_OR_SPLODE, GameScene::MUSIC_STARTS_OVER, Sound::BGM_BOMB,
    sortOrSplodeArchives
};

static const GXOamAttr* const bombPictures[] = {
    pinkBobombPicture0, pinkBobombPicture1, blackBobombPicture0, blackBobombPicture1,
    litPinkBobombPicture0, litPinkBobombPicture1, litBlackBobombPicture0, litBlackBobombPicture1,
    litGoldBobombPicture0, litGoldBobombPicture1, flashingPinkBobombPicture0, flashingPinkBobombPicture1,
    flashingBlackBobombPicture0, flashingBlackBobombPicture1, flashingGoldBobombPicture0, flashingGoldBobombPicture1,
    swollenPinkBobombPicture, swollenBlackBobombPicture, swollenGoldBobombPicture,
    bobombBlastPicture0, bobombBlastPicture1, bobombBlastPicture2, bobombBlastPicture3, bobombBlastPicture4
};

void SortOrSplode::drawCount()
{
    if (countVisible)
        drawNumber(128, 12, count, 1, -1, 0, 0);
}

// ---------------------------------------------------------------- the Bob-ombs

static inline void setState(SortOrSplode::Bomb& bomb, s32 state, s32 animation)
{
    bomb.state = state;
    bomb.animation = animation;
    bomb.frame = 0;
    bomb.animationTimer = 0;
}

static inline void move(SortOrSplode::Bomb& bomb)
{
    bomb.x += FX_Mul(FX_CosIdx(bomb.angle), bomb.speed);
    bomb.y += FX_Mul(FX_SinIdx(bomb.angle), bomb.speed);
}

static inline void turnAroundX(SortOrSplode::Bomb& bomb, s32 x)
{
    bomb.angle = 0x8000 - bomb.angle;
    bomb.x = FX32(x);
}

static inline void turnAroundY(SortOrSplode::Bomb& bomb, s32 y)
{
    bomb.angle = -bomb.angle;
    bomb.y = FX32(y);
}

static inline bool isInRoom(s32 x, s32 y, bool right)
{
    return (right ? x > RIGHT_ROOM_EDGE : x < LEFT_ROOM_EDGE) && y > ROOM_TOP && y < ROOM_BOTTOM;
}

inline void SortOrSplode::startCount(s32 room)
{
    step = COUNT;
    countStep = SEND_BOMBS;
    loss = NOT_LOST;
    clearedRoom = room;
    setScore(score + 1);
    stopped = true;
    Sound::playGameSFX(Sound::SFX_MGS_BWHIST);
}

void SortOrSplode::checkRooms()
{
    s32 blackCount = 0;
    s32 pinkCount = 0;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active && bombs[i].state == BOMB_IN_ROOM) {
            if (bombs[i].black)
                blackCount++;
            else
                pinkCount++;
        }
    }
    if (pinkCount >= ROOM_SIZE)
        startCount(LEFT_DOOR);
    else if (blackCount >= ROOM_SIZE)
        startCount(RIGHT_DOOR);
}

void SortOrSplode::explodeRest(s32 index)
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        if (!bomb.active || i == index)
            continue;
        s32 wrongRoom = bombs[index].wrongRoom;
        if (wrongRoom == 0) {
            if (bomb.state != BOMB_IN_ROOM) {
                bomb.state = BOMB_LAST;
                bomb.timer = LAST_TIME;
            }
        } else {
            // All in that room and those that are still outside.
            if (bomb.state == BOMB_IN_ROOM && bomb.black + 1 == wrongRoom) {
                bomb.state = BOMB_LAST;
                bomb.timer = LAST_TIME;
            }
            if (bomb.state <= BOMB_WALKING) {
                bomb.state = BOMB_LAST;
                bomb.timer = LAST_TIME;
            }
        }
    }
    if (loss == NOT_LOST) {
        loss = bombs[index].wrongRoom + 1;
        timer = LOSS_TIME;
        step = COUNT;
        countStep = SEND_BOMBS;
    }
}

inline void SortOrSplode::explodeFirst(s32 index, s32 wrongRoom)
{
    Bomb& bomb = bombs[index];
    bomb.fuse = 0;
    setState(bomb, BOMB_EXPLODING, EXPLODING);
    bomb.wrongRoom = wrongRoom;
    bomb.isFirst = true;
    explodeRest(index);
}

void SortOrSplode::animateBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    bomb.animationTimer++;
    s32 frame = bomb.frame;
    if (bomb.animation != EXPLODING && bomb.animation != STANDING && step != COUNT) {
        bomb.soundID = Sound::runSound(bomb.soundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_BSMOKE, Sound::SET_PAN, 0, 0,
                                       Sound::getPan(bomb.x), 0);
    }
    if (bomb.animationTimer >= frameTimes[bomb.animation][frame]) {
        bomb.animationTimer = 0;
        frame++;
        if (bomb.animation != EXPLODING && bomb.state != BOMB_HELD
            && !(bomb.animation == STANDING && bomb.state == BOMB_IN_ROOM) && bomb.active == ACTIVE && step != COUNT)
            Sound::playSFXAt(bomb.black ? Sound::SFX_MGS_BSTEP_B : Sound::SFX_MGS_BSTPE_R, bomb.x);
        if (bomb.animation == EXPLODING && frame == 1)
            Sound::playSFXAt(Sound::SFX_MGS_BOMBOM, bomb.x);
    }
    if (frame >= animationLengths[bomb.animation]) {
        if (bomb.animation == EXPLODING) {
            bomb.active = NOT_ACTIVE;
            bomb.visible = false;
            frame = animationLengths[EXPLODING];
        } else {
            frame = 0;
        }
    }
    bomb.frame = frame;
}

void SortOrSplode::checkRightRoom(s32 index)
{
    Bomb& bomb = bombs[index];
    if (isInRoom(bomb.x >> 12, bomb.y >> 12, bomb.black)) {
        setState(bomb, BOMB_IN_ROOM, STANDING);
        bomb.speed = BOMB_SPEED;
        Sound::playSFXAt(Sound::SFX_MGS_BSMKDWN, bomb.x);
    }
}

void SortOrSplode::checkWrongRoom(s32 index)
{
    const Bomb& bomb = bombs[index];
    if (isInRoom(bomb.x >> 12, bomb.y >> 12, !bomb.black))
        explodeFirst(index, bomb.black ? 1 : 2);
}

void SortOrSplode::checkTouch(s32 index)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    if (!Touch::isPressed(touch) || heldColor != NO_BOMB)
        return;
    Bomb& bomb = bombs[index];
    s32 x = touch.x - (bomb.x >> 12);
    s32 y = touch.y - (bomb.y >> 12);
    if (x <= 12 && x >= -12 && y <= 15 && y >= -15) {
        heldColor = bomb.black;
        bomb.animation = WALKING;
        bomb.state = BOMB_HELD;
        bomb.grabX = FX32(x);
        bomb.grabY = FX32(y);
        bomb.overRoom = false;
        Sound::playSFXAt(Sound::SFX_MGS_TUKAMU, bomb.x);
    }
}

// From a room that it touches from outside or, if it was held, is even in.
static inline void pushOffRoom(SortOrSplode::Bomb& bomb, s32 x, s32 y, bool right)
{
    s32 edgeX = right ? RIGHT_ROOM_EDGE : LEFT_ROOM_EDGE;
    s32 outsideX = right ? RIGHT_ROOM_EDGE - BOMB_RADIUS : LEFT_ROOM_EDGE + BOMB_RADIUS;
    s32 depthX = right ? x - edgeX : edgeX - x;
    s32 depthTop = y - ROOM_TOP;
    s32 depthBottom = ROOM_BOTTOM - y;
    if (depthX <= 0 && y >= ROOM_TOP && y <= ROOM_BOTTOM) {
        turnAroundX(bomb, outsideX);
    } else if (depthX > 0 && y < ROOM_TOP) {
        turnAroundY(bomb, ROOM_TOP - BOMB_RADIUS);
    } else if (depthX > 0 && y > ROOM_BOTTOM) {
        turnAroundY(bomb, ROOM_BOTTOM + BOMB_RADIUS);
    } else if (depthX > 0 && y > ROOM_TOP && y < ROOM_BOTTOM) {
        if (depthTop < depthBottom) {
            if (depthX < depthTop)
                turnAroundX(bomb, outsideX);
            else
                turnAroundY(bomb, ROOM_TOP - BOMB_RADIUS);
        } else {
            if (depthX < depthBottom)
                turnAroundX(bomb, outsideX);
            else
                turnAroundY(bomb, ROOM_BOTTOM + BOMB_RADIUS);
        }
    } else {
        s32 cornerY = y >= ROOM_MIDDLE_Y ? ROOM_BOTTOM : ROOM_TOP;
        x = edgeX - x;
        y = cornerY - y;
        Math::sqrt64(x * x + y * y);        // the distance, which isn't used
        s16 angle = Math::atan2(y, x);
        bomb.x = FX32(edgeX - FX_Mul(FX_Cos(angle), CORNER_RADIUS));
        bomb.y = FX32(cornerY - FX_Mul(FX_Sin(angle), CORNER_RADIUS));
        s32 direction = FX_CosIdx(bomb.angle);
        if (right ? direction > 0 : direction < 0)
            bomb.angle = 0x8000 - bomb.angle;
        else
            bomb.angle = -bomb.angle;
    }
}

void SortOrSplode::collideBomb(s32 index)
{
    Bomb& bomb = bombs[index];
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    if (x + BOMB_RADIUS > FIELD_WIDTH)
        turnAroundX(bomb, FIELD_WIDTH - BOMB_RADIUS);
    else if (x - BOMB_RADIUS < 0)
        turnAroundX(bomb, BOMB_RADIUS);
    if (y + BOMB_RADIUS > FIELD_BOTTOM)
        turnAroundY(bomb, FIELD_BOTTOM - BOMB_RADIUS);
    else if (y - BOMB_RADIUS < 0)
        turnAroundY(bomb, BOMB_RADIUS);

    x = bomb.x >> 12;
    y = bomb.y >> 12;
    if (x + BOMB_RADIUS > RIGHT_ROOM_EDGE && y + BOMB_RADIUS > ROOM_TOP && y - BOMB_RADIUS < ROOM_BOTTOM)
        pushOffRoom(bomb, x, y, true);
    if (x - BOMB_RADIUS < LEFT_ROOM_EDGE && y + BOMB_RADIUS > ROOM_TOP && y - BOMB_RADIUS < ROOM_BOTTOM)
        pushOffRoom(bomb, x, y, false);
}

void SortOrSplode::drawBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        const Bomb& bomb = bombs[i];
        if (bomb.visible) {
            s32 priority = bomb.animation == EXPLODING ? 0 : 1;
            s32 picture = bomb.black ? blackFrames[bomb.animation][bomb.frame] : pinkFrames[bomb.animation][bomb.frame];
            s32 y = bomb.y >> 12;
            if (bomb.state == BOMB_LEAVING && bomb.leaveStep == AT_PLACE)
                y = (bomb.y - elevatorY) >> 12;
            drawPictureOnBoth(bombPictures[picture], bomb.x >> 12, y, -1, priority);
        }
    }
}

// ---------------------------------------------------------------- from a room to the elevator

void SortOrSplode::lineUpBombs()
{
    s32 blackCount = 0;
    s32 pinkCount = 0;
    s32 number = 0;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        if (!bomb.active)
            continue;
        if (loss == FUSE_BURNED) {
            // Those of both colors, five of each in a row.
            if (bomb.black) {
                bomb.place = blackCount / 5 * 10 + blackCount % 5;
                blackCount++;
            } else {
                bomb.place = pinkCount / 5 * 10 + pinkCount % 5 + 5;
                pinkCount++;
            }
        } else if (loss != NOT_LOST || (clearedRoom == bomb.black && bomb.state == BOMB_LEAVING)) {
            bomb.place = number;
        } else {
            continue;
        }
        bomb.leaveStep = TO_PLACE;
        bomb.timer = number * 8;
        number++;
    }
    openElevatorGate();
}

void SortOrSplode::stayAtPlace(s32 index)
{
}

void SortOrSplode::walkToPlace(s32 index)
{
    Bomb& bomb = bombs[index];
    if (countDown(bomb.timer))
        return;
    s32 placeX = bomb.place % 10 * 16 + 56;
    s32 placeY = bomb.place / 10 * 20 - 192;
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    if (placeX == x && placeY == y) {
        bomb.leaveStep = AT_PLACE;
        Sound::playSFXAt(bomb.black ? Sound::SFX_MGS_BSTEP_B : Sound::SFX_MGS_BSTPE_R, bomb.x);
    } else if (placeY != y) {
        bomb.y += bomb.speed;
        if (bomb.y >> 12 >= placeY)
            bomb.y = FX32(placeY);
    } else if (placeX > x) {
        bomb.x += bomb.speed;
        if (bomb.x >> 12 >= placeX)
            bomb.x = FX32(placeX);
    } else if (placeX < x) {
        bomb.x -= bomb.speed;
        // This looks at where it was before, so it is there at once.
        if (placeX >= x)
            bomb.x = FX32(placeX);
    }
}

void SortOrSplode::waitAboveElevator(s32 index)
{
}

void SortOrSplode::walkThroughDoor(s32 index)
{
    Bomb& bomb = bombs[index];
    move(bomb);
    s32 x = bomb.x >> 12;
    if (bomb.black ? x >= FIELD_WIDTH + 16 : x <= -16) {
        bomb.leaveStep = ABOVE_ELEVATOR;
        bomb.x = FX32(128);
        bomb.y = FX32(-240);
    }
    openDoor(bomb.black);
}

void SortOrSplode::walkToDoor(s32 index)
{
    Bomb& bomb = bombs[index];
    s32 doorX = bomb.black ? FIELD_WIDTH : 0;
    bomb.angle = Math::atan2(ROOM_MIDDLE_Y - (bomb.y >> 12), doorX - (bomb.x >> 12));
    move(bomb);
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    if (x <= doorX + 2 && x >= doorX - 2 && y <= ROOM_MIDDLE_Y + 2 && y >= ROOM_MIDDLE_Y - 2) {
        bomb.leaveStep = THROUGH_DOOR;
        bomb.angle = bomb.black ? 0 : 0x8000;
    }
    openDoor(bomb.black);
}

// ---------------------------------------------------------------- the states of the Bob-ombs

void SortOrSplode::updateLeaving(s32 index)
{
    (this->*leaveFunctions[bombs[index].leaveStep])(index);
}

void SortOrSplode::updateInRoom(s32 index)
{
    Bomb& bomb = bombs[index];
    move(bomb);
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    s32 left = bomb.black ? RIGHT_ROOM_EDGE : 0;
    s32 right = bomb.black ? FIELD_WIDTH : LEFT_ROOM_EDGE;
    if (x + BOMB_RADIUS > right)
        turnAroundX(bomb, right - BOMB_RADIUS);
    else if (x - BOMB_RADIUS < left)
        turnAroundX(bomb, left + BOMB_RADIUS);
    if (y + BOMB_RADIUS > ROOM_BOTTOM)
        turnAroundY(bomb, ROOM_BOTTOM - BOMB_RADIUS);
    else if (y - BOMB_RADIUS < ROOM_TOP)
        turnAroundY(bomb, ROOM_TOP + BOMB_RADIUS);
}

void SortOrSplode::updateExploding(s32 index)
{
    const Bomb& bomb = bombs[index];
    if (bomb.isFirst && bomb.frame == 0 && bomb.animationTimer == 1) {
        Sound::playGameSFX(Sound::SFX_MGS_BYOYOMI);
        freezeTimer = 96;
    }
}

void SortOrSplode::updateLast(s32 index)
{
    if (!countDown(bombs[index].timer))
        setState(bombs[index], BOMB_EXPLODING, EXPLODING);
}

void SortOrSplode::updateHeld(s32 index)
{
    Bomb& bomb = bombs[index];
    if (heldColor == NO_BOMB) {
        bomb.state = BOMB_WALKING;
        bomb.fuse += DROP_FUSE_TIME;
        checkRightRoom(index);
        checkWrongRoom(index);
        return;
    }

    // collideBomb() has no effect here but on its angle.
    s32 x = bomb.x >> 12;
    s32 y = bomb.y >> 12;
    bomb.x = FX32(Touch::consoles[Touch::localConsoleID].x) - bomb.grabX;
    bomb.y = FX32(Touch::consoles[Touch::localConsoleID].y) - bomb.grabY;
    collideBomb(index);
    bomb.x = FX32(Touch::consoles[Touch::localConsoleID].x) - bomb.grabX;
    bomb.y = FX32(Touch::consoles[Touch::localConsoleID].y) - bomb.grabY;

    u8 wasOverRoom = bomb.overRoom;
    bomb.overRoom = isInRoom(x, y, bomb.black);
    if (!wasOverRoom && bomb.overRoom)
        Sound::playSFXAt(Sound::SFX_MGS_BOMEREA, bomb.x);
    bomb.dragSoundID = Sound::runSound(bomb.dragSoundID, Sound::SFX_ARCHIVE, Sound::SFX_MGS_BOMDRAG, Sound::SET_PAN, 0, 0,
                                       Sound::getPan(bomb.x), 0);
    bomb.lastX = bomb.x;
    bomb.lastY = bomb.y;
}

void SortOrSplode::updateWalking(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.fuse == 0) {
        explodeFirst(index, 0);
        return;
    }
    if (!stopped)
        bomb.fuse--;
    if ((s16)bomb.fuse < 0)
        bomb.fuse = 0;
    if (bomb.fuse <= FLASH_TIME)
        bomb.animation = FLASHING;
    if (stopped)
        return;

    move(bomb);
    collideBomb(index);
    checkTouch(index);
    bomb.lastX = bomb.x;
    bomb.lastY = bomb.y;
}

void SortOrSplode::updateComing(s32 index)
{
    Bomb& bomb = bombs[index];
    if (bomb.timer != 0) {
        bomb.timer--;
        return;
    }
    bomb.visible = true;
    bomb.animation = WALKING;
    bomb.state = BOMB_WALKING;
}

void SortOrSplode::updateBombs()
{
    if (!Touch::consoles[Touch::localConsoleID].down)
        heldColor = NO_BOMB;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active) {
            (this->*bombFunctions[bombs[i].state])(i);
            animateBomb(i);
        }
    }
}

// spread: the angle between those of one wave, or 0 for angles by chance. gate: or -1 for both in turn.
inline void SortOrSplode::spawnBomb(Bomb& bomb, s32 wave, s32 number, s32 spread, s32 gate)
{
    bomb.active = ACTIVE;
    bomb.state = BOMB_COMING;
    bomb.leaveStep = TO_DOOR;
    bomb.place = 0;
    bomb.isFirst = false;
    bomb.x = FX32(FIELD_WIDTH / 2);
    bomb.timer = 4;
    bomb.fuse = FUSE_TIME;
    bomb.black = getRandomBelow(2);
    bomb.speed = BOMB_SPEED;
    bomb.dragSoundID = 0;
    if (wave == 0) {
        bomb.black = true;
        openGate(UPPER_GATE);
    }

    if (wave <= 1) {
        bomb.angle = getRandomBelow(4) * 0x1000 + 0x2000;
        bomb.y = 0;
    } else if (gate == UPPER_GATE) {
        bomb.angle = number * spread + 0x2000;
        bomb.y = 0;
        openGate(UPPER_GATE);
    } else if (gate == LOWER_GATE) {
        bomb.angle = number * spread + 0xA000;
        bomb.y = FX32(FIELD_BOTTOM);
        openGate(LOWER_GATE);
    } else if (spawnedCount & 1) {
        if (spread != 0)
            bomb.angle = (number >> 1) * spread + 0x2800;
        else
            bomb.angle = getRandomBelow(4) * 0x1000 + 0x2000;
        bomb.y = 0;
        openGate(UPPER_GATE);
    } else {
        if (spread != 0)
            bomb.angle = (number >> 1) * spread + 0xA800;
        else
            bomb.angle = getRandomBelow(4) * 0x1000 + 0xA000;
        bomb.y = FX32(FIELD_BOTTOM);
        openGate(LOWER_GATE);
    }
    spawnedCount++;
}

void SortOrSplode::spawnBombs()
{
    if (countDown(spawnTimer))
        return;

    s32 wave = 0;
    if (spawnedCount >= 300)
        wave = 12;
    else if (spawnedCount >= 198)
        wave = 11;
    else if (spawnedCount >= 159)
        wave = 10;
    else if (spawnedCount >= 132)
        wave = 9;
    else if (spawnedCount >= 92)
        wave = 8;
    else if (spawnedCount >= 57)
        wave = 7;
    else if (spawnedCount >= 33)
        wave = 6;
    else if (spawnedCount >= 27)
        wave = 5;
    else if (spawnedCount >= 21)
        wave = 4;
    else if (spawnedCount >= 15)
        wave = 3;
    else if (spawnedCount >= 9)
        wave = 2;
    else if (spawnedCount >= 3)
        wave = 1;

    s32 bombCount = 1;
    if (wave >= 5)
        bombCount = 2;
    if (wave == 9)
        bombCount = 1;
    s32 spread = 0;
    s32 gate = -1;
    if (wave == 7) {
        bombCount = 2;
        spread = 0x3000;
        gate = otherGate & 1;
        otherGate ^= 1;
    }
    if (wave == 8) {
        gate = otherGate & 1;
        bombCount = gate == UPPER_GATE ? 2 : 3;
        spread = bombCount == 2 ? 0x3000 : 0x1800;
        otherGate ^= 1;
    }
    if (wave == 10) {
        bombCount = 4;
        spread = 0x3000;
    }
    if (wave == 11) {
        bombCount = 3;
        spread = 0x1800;
        gate = otherGate & 1;
        otherGate ^= 1;
    }
    if (wave >= 12) {
        bombCount = 6;
        spread = 0x1800;
    }

    for (s32 number = 0; number < bombCount; number++) {
        for (s32 i = 0; i < MAX_BOMBS; i++) {
            if (!bombs[i].active) {
                spawnBomb(bombs[i], wave, number, spread, gate);
                break;
            }
        }
    }
    spawnTimer = wavePauses[wave];
}

void SortOrSplode::hideLeavingBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active && bombs[i].state == BOMB_LEAVING)
            bombs[i].visible = false;
    }
}

void SortOrSplode::resetBombs()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        bomb.x = 0;
        bomb.y = 0;
        bomb.grabX = 0;
        bomb.grabY = 0;
        bomb.speed = 0;
        bomb.unk14 = 0;
        bomb.unk18 = 0;
        bomb.lastX = 0;
        bomb.lastY = 0;
        bomb.soundID = 0;
        bomb.dragSoundID = 0;
        bomb.angle = 0;
        bomb.animationTimer = 0;
        bomb.timer = 0;
        bomb.fuse = 0;
        bomb.animation = STANDING;
        bomb.frame = 0;
        bomb.black = false;
        bomb.state = BOMB_COMING;
        bomb.active = NOT_ACTIVE;
        bomb.leaveStep = TO_DOOR;
        bomb.visible = false;
        bomb.wrongRoom = 0;
        bomb.place = 0;
        bomb.isFirst = false;
    }
}

// ---------------------------------------------------------------- a room is cleared, or the game is lost

void SortOrSplode::endCount()
{
    updateBombs();
    if (countDown(timer))
        return;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        Bomb& bomb = bombs[i];
        if (bomb.active == COUNTED && bomb.state == BOMB_LEAVING && bomb.leaveStep == AT_PLACE) {
            bomb.active = NOT_ACTIVE;
            bomb.visible = false;
        }
    }
    if (loss != NOT_LOST) {
        timer = LOSS_TIME;
        step = END;
        countStep = SEND_BOMBS;
        setPoints(getPoints() + count);
    } else {
        setPoints(getPoints() + count);
        step = PLAY;
        countStep = SEND_BOMBS;
        loss = NOT_LOST;
        stopped = false;
    }
    countVisible = false;
    count = 0;
    setBG0Offset(0, 0);
}

void SortOrSplode::countBombs()
{
    updateBombs();
    if (timer != 0) {
        timer--;
        if ((s16)timer > 0)
            return;
        timer = 0;
        countPause = 16;
        if (areBombsLeft()) {
            elevatorState = ELEVATOR_LEAVING;
            Sound::playGameSFX(Sound::SFX_MGS_ELEVAT0);
        }
        return;
    }
    if (countPause != 0) {
        countPause--;
        return;
    }

    s32 last = 0;                           // its number + 1
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active == ACTIVE && bombs[i].state == BOMB_LEAVING && bombs[i].leaveStep == AT_PLACE)
            last = i + 1;
    }
    countTimer++;
    if (countTimer < 4)
        return;
    countTimer = 0;
    if (last != 0) {
        bombs[last - 1].active = COUNTED;
        count++;
        Sound::playGameSFX(Sound::SFX_MGS_TOUCH2);
    } else {
        timer = 64;
        countStep = END_COUNT;
    }
}

bool SortOrSplode::areBombsLeft()
{
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active == ACTIVE && bombs[i].state == BOMB_LEAVING)
            return true;
    }
    return false;
}

void SortOrSplode::waitForBombs()
{
    updateBombs();
    s32 notInPlace = 0;
    s32 notAbove = 0;
    for (s32 i = 0; i < MAX_BOMBS; i++) {
        if (bombs[i].active && bombs[i].state == BOMB_LEAVING) {
            if (bombs[i].leaveStep != ABOVE_ELEVATOR)
                notAbove++;
            if (bombs[i].leaveStep != AT_PLACE)
                notInPlace++;
        }
    }
    if (notAbove == 0 && elevatorState == ELEVATOR_STILL)
        lineUpBombs();
    if (notInPlace == 0) {
        closeElevatorGate();
        timer = 16;
        countStep = COUNT_BOMBS;
        countVisible = true;
    }
}

static inline void sendBomb(SortOrSplode::Bomb& bomb)
{
    bomb.state = SortOrSplode::BOMB_LEAVING;
    bomb.leaveStep = SortOrSplode::TO_DOOR;
    bomb.speed = LEAVE_SPEED;
}

void SortOrSplode::sendBombs()
{
    updateBombs();
    if (countDown(timer))
        return;
    if (loss != NOT_LOST) {
        s32 door = LEFT_DOOR;
        s32 sentCount = 0;
        for (s32 i = 0; i < MAX_BOMBS; i++) {
            if (bombs[i].active && bombs[i].state != BOMB_LEAVING) {
                sendBomb(bombs[i]);
                sentCount++;
                if (bombs[i].black)
                    door = RIGHT_DOOR;
            }
        }
        if (sentCount != 0) {
            Sound::playGameSFX(Sound::SFX_MGS_BWHIST);
            if (loss == FUSE_BURNED) {
                openDoor(LEFT_DOOR);
                openDoor(RIGHT_DOOR);
            } else {
                openDoor(door);
            }
        }
    } else {
        for (s32 i = 0; i < MAX_BOMBS; i++) {
            if (bombs[i].active && bombs[i].state == BOMB_IN_ROOM && bombs[i].black == clearedRoom)
                sendBomb(bombs[i]);
        }
        Sound::playGameSFX(Sound::SFX_MGS_BWHIST);
        openDoor(clearedRoom);
    }
    countStep = WAIT_FOR_BOMBS;
}

// ---------------------------------------------------------------- the game

void SortOrSplode::updateEnd()
{
    if (timer == 0)
        return;
    timer--;
    if ((s16)timer > 0)
        return;
    timer = 0;
    startEndSequence(EndSequence::SCORES);
    hidePauseHint();
}

void SortOrSplode::updateCount()
{
    (this->*countFunctions[countStep])();
    updateGates();
    updateDoors();
    updateElevatorGate();
}

void SortOrSplode::updatePlay()
{
    updateGates();
    spawnBombs();
    updateBombs();
    checkRooms();
}

void SortOrSplode::startPlay()
{
    showPauseHint();
    step = PLAY;
}

void SortOrSplode::setupPlay()
{
    setupGates();
    setupDoors();
    setupElevatorGate();
    step = START;
}

void SortOrSplode::reset()
{
    resetBombs();
    spawnTimer = 0;
    heldColor = NO_BOMB;
    countTimer = 0;
    loss = NOT_LOST;
    spawnedCount = 0;
    freezeTimer = 0;
    countVisible = false;
    stopped = false;
    otherGate = false;
    setPoints(0);
    resetGates();
    resetDoors();
    resetElevatorGate();
    resetRollers();
    resetElevator();
    showElevatorEdge();
}

void SortOrSplode::restart(s32 endStep)
{
    reset();
    count = 0;
    step = SETUP;
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ, 4, 3);
    setBG0Offset(0, 0);
}

s32 SortOrSplode::onRender()
{
    drawScore();
    drawDoors();
    drawElevatorGate();
    drawCount();
    drawGates();
    drawBombs();
    drawRollers();
    drawElevatorEdge();
    return 1;
}

s32 SortOrSplode::onUpdate()
{
    if (freezeTimer != 0) {
        freezeTimer--;
        if ((s16)freezeTimer <= 0)
            freezeTimer = 0;
    } else {
        (this->*stepFunctions[step])();
        updateRollers();
        updateElevator();
    }
    return 1;
}

s32 SortOrSplode::onCreate()
{
    visiblePlanes |= GX_PLANE_BG3;
    G2_SetBG3Priority(2);
    G2_SetBG3Control(GX_BGCNT(0, 0, 0x12, 4, 0));
    loadGraphics(FILE_BG_TILES, G2_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_BG_PALETTE, GX_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_UPPER_SCREEN, G2_GetBG3ScrPtr);

    // The elevator, with nothing below it where it goes away.
    visiblePlanes |= GX_PLANE_BG2;
    G2_SetBG2Priority(1);
    G2_SetBG2Control(GX_BGCNT(2, 0, 0x14, 4, 0));
    void* elevator = FS::loadExtFile(FILE_ELEVATOR_SCREEN);
    MIi_CpuClear16(NO_TILE, G2_GetBG2ScrPtr(), 0x1000);
    MI_UncompressLZ16(elevator, G2_GetBG2ScrPtr());
    FS::unloadFile(elevator);

    visiblePlanes |= GX_PLANE_BG0;
    G2_SetBG0Priority(0);
    G2_SetBG0Control(GX_BGCNT(1, 0, 0x16, 4, 0));
    loadGraphics(FILE_SHADOW_SCREEN, G2_GetBG0ScrPtr);
    loadGraphics(FILE_LIGHT_SCREEN, G2_GetBG0ScrPtr, 0x800);
    G2_SetBlendAlpha(GX_PLANE_BG0, GX_PLANE_BG2 | GX_PLANE_BG3 | GX_PLANE_OBJ, 4, 3);

    void* tiles = FS::loadExtFile(FILE_SPRITE_TILES);
    void* palette = FS::loadExtFile(FILE_SPRITE_PALETTE);
    MI_UncompressLZ16(tiles, (void*)GX_VRAM_OBJ);
    GX_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);

    visiblePlanesSub |= GX_PLANE_BG3;
    G2S_SetBG3Priority(2);
    G2S_SetBG3Control(GX_BGCNT(0, 0, 2, 4, 0));
    loadGraphics(FILE_BG_TILES, G2S_GetBG3CharPtr, 0x2000);
    loadPalette(FILE_BG_PALETTE, GXS_LoadBGPltt, GAME_BG_PALETTE_START, GAME_BG_PALETTE_SIZE);
    loadGraphics(FILE_LOWER_SCREEN, G2S_GetBG3ScrPtr);
    MI_UncompressLZ16(tiles, (void*)GXS_VRAM_OBJ);
    GXS_LoadOBJPltt(palette, 0, GAME_SPRITE_PALETTE_SIZE);
    FS::unloadFile(tiles);
    FS::unloadFile(palette);

    reset();
    setupGates();
    setupDoors();
    setupElevatorGate();
    step = START;
    count = 0;
    setScreenGap(32);
    setPoints(0);
    return 1;
}

SortOrSplode::~SortOrSplode()
{
}

Object* SortOrSplode::create()
{
    return new SortOrSplode;
}

}
