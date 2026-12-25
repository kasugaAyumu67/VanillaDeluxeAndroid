// ov054
#include "Actors/Switch.hpp"
#include "Actors/CheepCheep.hpp"
#include "Actors/HitBlock.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Effect.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_BIG_CHEEP_CHEEP = 0x1D, OBJECT_EEL = 0x4B, OBJECT_BIG_EEL = 0x4C };
enum { SFX_SWITCH_APPEARS = 7, SFX_SWITCH_PRESSED = 8 };
enum {
    PARTICLE_PRESSED_1 = 0xFD,
    PARTICLE_PRESSED_CEILING_1 = 0xFE,
    PARTICLE_PRESSED_2 = 0xFF,
    PARTICLE_PRESSED_CEILING_2 = 0x100
};
enum { REPLACE_WITH_USED_BLOCK = 1 };       // StageLayout::Replacement

#define DURATION 54                         // 9 seconds, in 10 frames
#define PRESS_FRAMES 2                      // that somebody has to stand on it
#define FRAME_TIME 2
#define VANISH_TIME 8
#define PRESS_DELAY 4

#define FALL_ACCEL FX32(-0.1875)

#define BRICK_SPEED FX32(2)
#define BRICK_GRAVITY FX32(0.28125)
#define BRICK_MAX_SCALE FX32(1.28125)
#define BRICK_SCALE_STEP FX32(0.0546875)

const Switch::StateFunction Switch::hiddenFunction = &Switch::hiddenState;
const Switch::StateFunction Switch::vanishFunction = &Switch::vanishState;
const Switch::StateFunction Switch::pressedFunction = &Switch::pressedState;
const Switch::StateFunction Switch::goDownFunction = &Switch::goDownState;
const Switch::StateFunction Switch::waitFunction = &Switch::waitState;
const Switch::StateFunction Switch::returnFunction = &Switch::returnState;
const Switch::StateFunction Switch::fallOutFunction = &Switch::fallOutState;
const Switch::StateFunction Switch::bumpDownFunction = &Switch::bumpDownState;
const Switch::StateFunction Switch::bumpUpFunction = &Switch::bumpUpState;
const Switch::StateFunction Switch::inBrickFunction = &Switch::inBrickState;

const ColliderCallback Switch::bottomCallbacks[SIDE_COUNT] = { NULL, Switch::pressCallback };
const ColliderCallback Switch::topCallbacks[SIDE_COUNT] = { Switch::pressCallback, NULL };
const u16 Switch::brickPictures[4] = { 10, 11, 12, 13 };
const CollisionMgr::PointSensor Switch::bottomSensor(0, 0, 0);
const u16 Switch::returnTimes[9] = { 0, 357, 86, 171, 80, 100, 120, 140, 180 };
const u16 Switch::pictureIndices[LOOK_COUNT][4] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 } };
const AcConfig Switch::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), 0, 0, Switch::activeCallback
};

const ActorProfile Switch::profile = { Switch::construct, QUESTION_SWITCH, 0x60, NULL };
const ActorProfile BrickQuestionSwitch::profile = { BrickQuestionSwitch::construct, BRICK_QUESTION_SWITCH, 0x61, NULL };
const ActorProfile PSwitch::profile = { PSwitch::construct, P_SWITCH, 0x62, NULL };
const ActorProfile BrickPSwitch::profile = { BrickPSwitch::construct, BRICK_P_SWITCH, 0x63, NULL };
const ActorProfile ExclamationSwitch::profile = { ExclamationSwitch::construct, EXCLAMATION_SWITCH, 0x64, NULL };
const ActorProfile BrickExclamationSwitch::profile = {
    BrickExclamationSwitch::construct, BRICK_EXCLAMATION_SWITCH, 0x65, NULL
};

// The tile the brick is in the level.
static inline void replaceBrick(const Vec3& position, u32 replacement)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(position.x - FX32(8)), TILE_PIXEL_UP(position.y + FX32(16)), replacement);
}

s32 Switch::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 Switch::onRender()
{
    if (inBrick) {
        OAM::drawSprite(Stage::anmTilesOamTable[brickPictures[AnimatedTiles::brickFrame]], position.x,
                        position.y + brickScale.y * 8, OAM::PRIORITY_1, 0, 0, &brickScale, 0, NULL, OAM::SETTINGS_NONE);
    }
    else {
        Vec3s turned = rotation;
        Vec2 spriteScale(FX32(1), FX32(1));
        s16 pivot[2] = { 0, -8 };
        OAM::drawSprite(pictures[pictureIndices[look][frame]], position.x, position.y, OAM::PRIORITY_1, 0, 0,
                        &spriteScale, turned.z, pivot, OAM::SETTINGS_NONE);
    }
    return 1;
}

inline void Switch::forgetPlayersOnTop()
{
    playersOnTop[0] = -1;
    playersOnTop[1] = -1;
}

inline void Switch::forgetBrickHits()
{
    knocksOff = false;
    playersBelow[0] = -1;
    playersBelow[1] = -1;
    playersAtSide[0] = -1;
    playersAtSide[1] = -1;
}

bool Switch::updateMain()
{
    countDown(pressDelay);
    if (inBrick) {
        updateState();
        collider.updatePosition();
        forgetBrickHits();
        hit = HitBlockBase::HIT_NONE;
    }
    else {
        bool active = true;
        if (events.second != 0) {           // it is only there while this one is on
            collider.unlink();
            if (Stage::events & (EventMask)1 << (events.second - 1)) {
                visible = true;
                collider.link();
            }
            else {
                active = false;
                visible = false;
            }
        }
        if (active) {
            updateState();
            collider.updatePosition();
        }
        if (updateFunction == &waitFunction)
            destroyInactive(0);
        pressed = false;
    }
    forgetPlayersOnTop();
    touched = false;
    return true;
}

s32 Switch::onCreate()
{
    kind = KIND_QUESTION;
    switches = 0;
    look = LOOK_QUESTION;
    switch (id) {
    case P_SWITCH:
        kind = KIND_P;
        switches = StageLayout::SWITCH_COINS;
        look = LOOK_P;
        break;
    case EXCLAMATION_SWITCH:
        kind = KIND_EXCLAMATION;
        switches = StageLayout::SWITCH_2;
        look = LOOK_EXCLAMATION;
        break;
    case BRICK_QUESTION_SWITCH:
        kind = KIND_BRICK_QUESTION;
        break;
    case BRICK_P_SWITCH:
        kind = KIND_BRICK_P;
        switches = StageLayout::SWITCH_COINS;
        look = LOOK_P;
        break;
    case BRICK_EXCLAMATION_SWITCH:
        kind = KIND_BRICK_EXCLAMATION;
        switches = StageLayout::SWITCH_2;
        look = LOOK_EXCLAMATION;
        break;
    }

    fromBrick = false;
    inBrick = false;
    if (kind >= KIND_BRICK_QUESTION) {
        fromBrick = true;
        inBrick = true;
        brickScale.x = FX32(1);
        brickScale.y = FX32(1);
        forgetPlayersOnTop();
        forgetBrickHits();
        side = ON_FLOOR;
    }
    startPosition.x = position.x;
    startPosition.y = position.y;

    u32 bits = settings;
    side = bits >> SETTING_SIDE_SHIFT & 0xF;
    if ((u32)side >= SIDE_COUNT)
        side = ON_CEILING;
    bothWays = bits >> SETTING_SIDE_SHIFT & 0xF;
    unk584 = 0;
    returnTime = 0;
    comesBack = bits >> SETTING_COMES_BACK_SHIFT & 0xF;
    turnsOff = bits >> SETTING_TURNS_OFF_SHIFT & 0xF;
    falls = bits >> SETTING_FALLS_SHIFT & 0xF;
    duration = DURATION;
    lasts = bits >> SETTING_LASTS_SHIFT & 0xF;
    if (switches == 0)
        returnTime = bits >> SETTING_RETURN_TIME_SHIFT & 7;
    else if (switches == StageLayout::SWITCH_2 && bits >> SETTING_OTHER_SWITCH_SHIFT & 0xF)
        switches = StageLayout::SWITCH_4;
    if (lasts != 0)
        duration = 0;
    if (kind < KIND_BRICK_QUESTION && bits >> SETTING_HALF_TILE_SHIFT & 0xF)
        position.x += FX32(8);

    pressedFrames = 0;
    pressed = false;
    playersTouching[0] = false;
    playersTouching[1] = false;
    pressDelay = 0;
    collisionType = COLLISION_UNK1;
    hit = HitBlockBase::HIT_NONE;
    frame = FRAME_UP;
    frameTimer = 0;
    touched = false;

    if (comesBack == 0) {
        if (fromBrick) {
            bool used = false;
            if (ObjectMemory::load(startPosition.x, startPosition.y) != 0)
                used = true;
            else if (Stage::eventData[0] != 0 && Stage::events & (EventMask)1 << (Stage::eventData[0] - 1))
                used = true;
            if (used) {
                replaceBrick(position, REPLACE_WITH_USED_BLOCK);
                return 0;
            }
        }
        else if (kind == KIND_P && ObjectMemory::load(startPosition.x, startPosition.y) != 0) {
            *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
            return 0;
        }
    }

    ticks = switches == 0 && lasts == 0;
    if (!fromBrick) {
        if (side == ON_CEILING) {
            rotation.z = -0x8000;
            position.x -= FX32(1);
            position.y += FX32(1);
        }
        else {
            position.y -= FX32(1);
        }
    }
    eventID = Stage::eventData[0] != 0 ? Stage::eventData[0] - 1 : 0;
    if (Stage::eventData[1] != 0)
        Stage::spawningEvents &= ~((EventMask)1 << (Stage::eventData[1] - 1));

    if (!fromBrick) {
        spriteFlags = getSpriteFlags(0);
        initSwitchCollider();
        collider.link();
        return begin();
    }
    spriteFlags = OAM::PRIORITY_2;
    restY = position.y;
    initBrickCollider();
    beginInBrick();
    return 1;
}

bool Switch::beginInBrick()
{
    replaceBrick(position, StageLayout::REPLACE_WITH_NOTHING);
    switchState(inBrickFunction);
    return true;
}

bool Switch::begin()
{
    if (turnsOff == 0) {
        if (Stage::spawningEvents & Stage::events) {
            if (duration == 0)
                return false;
            frame = FRAME_DOWN;
            switchState(pressedFunction);
        }
        else {
            switchState(waitFunction);
        }
    }
    else {
        // ~ is meant: like this only the first event counts, and only while all of them are off.
        if (Stage::spawningEvents & !Stage::events) {
            if (duration == 0)
                return false;
            frame = FRAME_DOWN;
            switchState(pressedFunction);
        }
        else {
            switchState(waitFunction);
        }
    }
    return true;
}

void Switch::initBrickCollider()
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale.x = FX32(1);
    colliderScale.y = FX32(1);
    colliderScale.z = FX32(1);
    colliderInfo.left = FX32(-8);
    colliderInfo.top = FX32(16);
    colliderInfo.right = FX32(8);
    colliderInfo.bottom = 0;
    colliderInfo.topCallback = brickTopCallback;
    colliderInfo.bottomCallback = brickBottomCallback;
    colliderInfo.sideCallback = brickSideCallback;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.tileType = TILE_BRICK;
    collider.link();
}

void Switch::initSwitchCollider()
{
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    unk578 = FX32(8);
    activeCollider.init(this, acConfig, 0);
    box.x = 0;
    box.y = FX32(8);
    box.halfWidth = FX32(8);
    box.halfHeight = FX32(8);
    activeCollider.config.rect = box;
    colliderScale.x = FX32(1);
    colliderScale.y = FX32(1);
    colliderScale.z = FX32(1);
    colliderInfo.topCallback = topCallbacks[side];
    colliderInfo.bottomCallback = bottomCallbacks[side];
    colliderInfo.sideCallback = NULL;
    resetCollider();
}

bool Switch::fallOutState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    }
    else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (side == ON_FLOOR)
            updatePressFromAbove();
        else if (side == ON_CEILING)
            updatePressFromBelow();
        if (collisionMgr.updateGroundCollision()) {
            velocity.y = 0;
            switchState(waitFunction);
        }
    }
    return true;
}

// Up to its largest size or back to its own.
inline void Switch::stretchBrick(bool grows)
{
    if (grows) {
        brickScale.x += BRICK_SCALE_STEP;
        if (brickScale.x >= BRICK_MAX_SCALE)
            brickScale.x = BRICK_MAX_SCALE;
    }
    else {
        brickScale.x -= BRICK_SCALE_STEP;
        if (brickScale.x <= FX32(1))
            brickScale.x = FX32(1);
    }
    brickScale.y = brickScale.x;
}

bool Switch::bumpDownState()
{
    if (updateStep == 0) {
        velocity.y = -BRICK_SPEED;
        updateStep++;
        pushedDown = true;
    }
    else if (updateStep != -1) {
        velocity.y += BRICK_GRAVITY;
        if (velocity.y >= BRICK_SPEED)
            velocity.y = BRICK_SPEED;
        stretchBrick(velocity.y < 0);
        applyVelocity();
        if (position.y >= restY) {
            position.y = restY;
            brickScale.x = FX32(1);
            brickScale.y = FX32(1);
            endBump();
        }
    }
    return true;
}

bool Switch::bumpUpState()
{
    if (updateStep == 0) {
        velocity.y = BRICK_SPEED;
        updateStep++;
        pushedDown = false;
    }
    else if (updateStep != -1) {
        velocity.y -= BRICK_GRAVITY;
        if (velocity.y <= -BRICK_SPEED)
            velocity.y = -BRICK_SPEED;
        stretchBrick(velocity.y > 0);
        applyVelocity();
        if (position.y <= restY) {
            position.y = restY;
            brickScale.x = FX32(1);
            brickScale.y = FX32(1);
            endBump();
        }
    }
    return true;
}

// The brick is back in its place: now the switch appears, on the other side of where it was hit.
void Switch::endBump()
{
    if (staysInBrick) {
        switchState(inBrickFunction);
        return;
    }
    replaceBrick(position, REPLACE_WITH_USED_BLOCK);
    if (pushedDown)
        position.y -= FX32(16);
    else
        position.y += FX32(16);
    lastPosition = position;
    spriteFlags = getSpriteFlags(0);
    comeOut(0);
    side = ON_FLOOR;
    switchState(fallOutFunction);
}

void Switch::comeOut(fx32 smokeOffsetY)
{
    inBrick = false;
    if (pushedDown)
        position.x -= FX32(1);
    initSwitchCollider();
    collider.link();
    Vec3 place(position.x, position.y + FX32(8) + smokeOffsetY, FX32(512));
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, place);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, place);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, place);
    SND::playSFX(SFX_SWITCH_APPEARS, &position);
}

bool Switch::inBrickState()
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        updateBrick();
    return true;
}

inline void Switch::startReturn()
{
    activeCollider.link();
    frame = FRAME_HALF;
    frameTimer = FRAME_TIME;
    playersTouching[0] = false;
    playersTouching[1] = false;
    returnTimer = 0;
}

bool Switch::returnState()
{
    if (updateStep == 0) {
        updateStep++;
        if (returnTime != 0)
            returnTimer = returnTimes[returnTime];
        else
            startReturn();
    }
    else if (updateStep == -1) {
        activeCollider.unlink();
        resetCollider();
    }
    else {
        updateFall();
        countDown(returnTimer);
        if (returnTimer == 1)
            startReturn();
        if (returnTimer == 0) {
            throwPlayers();
            if (!touched) {
                countDown(frameTimer);
                if (frameTimer == 0)
                    frame = FRAME_UP;
                if (frame == FRAME_UP)
                    switchState(waitFunction);
            }
        }
    }
    return true;
}

inline void Switch::setEvent(bool on)
{
    if (events.first != 0)
        setTimedEvent(eventID, 0, on, false, false);
}

bool Switch::pressedState()
{
    if (updateStep == 0) {
        updateStep++;
        if (falls)
            collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    }
    else if (updateStep != -1) {
        updateFall();
        if (events.first != 0) {
            if (turnsOff == 0) {
                if (!(eventMask & Stage::events)) {
                    setEvent(false);
                    switchState(returnFunction);
                }
            }
            else if (eventMask & Stage::events) {
                setEvent(true);
                switchState(returnFunction);
            }
        }
        else if (StageLayout::switches == 0) {
            switchState(returnFunction);
        }
    }
    return true;
}

bool Switch::hiddenState()
{
    if (updateStep == 0) {
        updateStep++;
        visible = false;
        activeCollider.unlink();
        collider.unlink();
    }
    else if (updateStep != -1) {
        if (!(eventMask & Stage::events))
            destroy(true);
    }
    return true;
}

bool Switch::vanishState()
{
    if (updateStep == 0) {
        updateStep++;
        cooldownA = VANISH_TIME;
    }
    else if (updateStep != -1) {
        updateFall();
        if (cooldownA == 0) {
            if (comesBack != 0)
                switchState(hiddenFunction);
            else
                destroy(true);
        }
    }
    return true;
}

bool Switch::goDownState()
{
    if (updateStep == 0) {
        updateStep++;
        frame = FRAME_HALF;
        frameTimer = FRAME_TIME;
        SND::playSFX(SFX_SWITCH_PRESSED, &position);
        if (side == ON_FLOOR)
            colliderInfo.top = FX32(4);
        else if (side == ON_CEILING)
            colliderInfo.bottom = FX32(12);
        collider.init(this, colliderInfo, 0, 0, &colliderScale);
        pressedFrames = 0;
    }
    else if (updateStep != -1) {
        updateFall();
        countDown(frameTimer);
        if (frameTimer == 0) {
            frame++;
            if (frame >= FRAME_DOWN)
                frame = FRAME_DOWN;
        }
        if (frame == FRAME_DOWN) {
            bool playsMusic = false;
            if (comesBack == 0)
                ObjectMemory::store(startPosition.x, startPosition.y, 1);
            Vec3 place = position;
            if (side == ON_CEILING) {
                place.y += FX32(8);
                Particle::Handler::createParticle(PARTICLE_PRESSED_CEILING_1, place);
                Particle::Handler::createParticle(PARTICLE_PRESSED_CEILING_2, place);
            }
            else {
                place.y += FX32(8);
                Particle::Handler::createParticle(PARTICLE_PRESSED_1, place);
                Particle::Handler::createParticle(PARTICLE_PRESSED_2, place);
            }
            if (switches != 0) {
                StageLayout::switches = switches;
                StageLayout::switchTimer = duration * 10;
                if (duration != 0) {
                    playsMusic = true;
                    StageLayout::switchBlinkTimer = 0;
                }
                else {
                    StageLayout::switchBlinkTimer = 0xFFFF;
                }
            }
            if (events.first != 0) {
                if (turnsOff != 0)
                    setTimedEvent(eventID, (u8)duration, false, false, ticks);
                else
                    setTimedEvent(eventID, (u8)duration, true, false, ticks);
                if (duration != 0)
                    playsMusic = true;
            }
            if (Game::flags & Game::FLAG_COMMON_BOSS_CODE)
                playsMusic = false;
            if (playsMusic)
                SND::requestSpecialBGM(BGM_SWITCH);
            if (duration == 0 || comesBack == 0)
                switchState(vanishFunction);
            else
                switchState(pressedFunction);
        }
    }
    return true;
}

bool Switch::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        if (falls) {
            accelV = FALL_ACCEL;
            velocity.x = 0;
            velocity.y = 0;
            collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
        }
    }
    else if (updateStep != -1) {
        if (side == ON_FLOOR) {
            updatePressFromAbove();
            if (falls)
                fall();
        }
        else if (side == ON_CEILING) {
            updatePressFromBelow();
        }
    }
    return true;
}

inline void Switch::fall()
{
    updateVerticalVelocity();
    applyMovement();
    if (collisionMgr.updateGroundCollision())
        velocity.y = 0;
}

void Switch::updateFall()
{
    if (side == ON_FLOOR && falls)
        fall();
}

void Switch::updatePressFromBelow()
{
    if (pressed)
        switchState(goDownFunction);
}

void Switch::updatePressFromAbove()
{
    if (pressed) {
        pressedFrames++;
        if (pressedFrames >= PRESS_FRAMES)
            switchState(goDownFunction);
    }
    else {
        pressedFrames = 0;
    }
}

void Switch::resetCollider()
{
    colliderInfo.left = FX32(-8);
    colliderInfo.right = FX32(8);
    colliderInfo.top = FX32(16);
    colliderInfo.bottom = 0;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.link();
}

bool Switch::updateState()
{
    if (updateFunction == NULL)
        switchState(waitFunction);
    return (this->**updateFunction)();
}

bool Switch::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

void Switch::onBlockHit()
{
    if (falls)
        velocity.y = FX32(2);
}

// playerID stays as it is when nobody touches it there.
static inline bool findToucher(const s8 (&touching)[Game::PLAYER_MAX], s8& playerID)
{
    bool found = false;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (touching[i] != -1) {
            playerID = touching[i];
            found = true;
        }
    }
    return found;
}

// What hit the brick, and what comes of it.
void Switch::updateBrick()
{
    staysInBrick = false;
    s8 playerID = -1;
    u32 from = HIT_NONE;
    if (findToucher(playersBelow, playerID))
        from = HIT_FROM_BELOW;
    if (findToucher(playersOnTop, playerID))
        from = HIT_FROM_ABOVE;
    if (findToucher(playersAtSide, playerID))
        from = HIT_FROM_BELOW;

    if (collider.collisionResult & CollisionMgr::BRICK_HIT_SMALL) {
        if (from == HIT_FROM_BELOW) {
            if (bothWays != 0)
                staysInBrick = true;
            switchState(bumpUpFunction);
        }
        else if (from == HIT_FROM_ABOVE) {
            if (bothWays != 0)
                staysInBrick = true;
            switchState(bumpDownFunction);
        }
        return;
    }
    if (!(collider.collisionResult & (CollisionMgr::BRICK_HIT | CollisionMgr::BLOCK_DESTROYED)))
        return;

    if (bothWays != 0) {
        // The brick breaks, and the switch is where it was: on its upper or its lower side.
        if (from == HIT_FROM_BELOW) {
            side = ON_CEILING;
            rotation.z = -0x8000;
            pressDelay = PRESS_DELAY;
            comeOut(FX32(8));
            switchState(waitFunction);
            Vec3 place = position;
            place.y += FX32(4);
            if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED)
                collider.unlink();
            else
                Effects::spawn(Effects::EFFECT_BLOCK_PIECES, place, 0, 0, playerID, Block::UPWARDS);
        }
        else if (from == HIT_FROM_ABOVE) {
            side = ON_FLOOR;
            rotation.z = 0;
            pressDelay = PRESS_DELAY;
            comeOut(0);
            switchState(waitFunction);
            if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED)
                collider.unlink();
            else
                Effects::spawn(Effects::EFFECT_BLOCK_PIECES, position, 0, 0, playerID, Block::DOWNWARDS);
        }
    }
    else if (from == HIT_FROM_BELOW) {
        switchState(bumpUpFunction);
        if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED)
            collider.unlink();
    }
    else if (from == HIT_FROM_ABOVE) {
        switchState(bumpDownFunction);
        if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED)
            collider.unlink();
    }
}

// Off the switch when it comes up again.
void Switch::throwPlayers()
{
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (playersOnTop[i] != -1 && playersTouching[i])
            Game::getPlayer(playersOnTop[i])->doTallJump(FX32(6), 0, true, true, 0);
    }
}

// While it comes up again.
void Switch::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Switch& sw = static_cast<Switch&>(*self.owner);
    StageActor& actor = *other.owner;
    if (actor.actorType == ACTOR_PLAYER) {
        s8 playerID = actor.linkedPlayerID;
        if (sw.playersTouching[playerID])
            return;
        sw.playersTouching[playerID] = true;
        if (sw.side == ON_CEILING)
            actor.velocity.y = FX32(-3);
        else
            sw.touched = true;
    }
    else if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (actor.id == OBJECT_BIG_EEL || actor.id == OBJECT_EEL || actor.id == CheepCheep::CHEEP_CHEEP
            || actor.id == OBJECT_BIG_CHEEP_CHEEP || actor.id == CheepCheep::COIN_CHEEP_CHEEP)
            return;
        actor.velocity.y = sw.side == ON_CEILING ? FX32(-2) : FX32(2);
    }
}

void Switch::brickBottomCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    Switch& sw = static_cast<Switch&>(self);
    s8 playerID = other.linkedPlayerID;
    sw.playersBelow[playerID] = playerID;
    sw.knocksOff = true;
    sw.hit = HitBlockBase::HIT_FROM_BELOW;
}

inline void Switch::scoreKnock(StageEntity& entity)
{
    if (!(entity.properties & PROPERTY_1))
        return;
    entity.properties &= ~PROPERTY_1;
    u8 combo = scoreCombo;
    if (entity.scoreType != SCORE_NONE) {
        if (entity.scoreType == SCORE_REGULAR)
            getScorePointsRegular(combo, 0, FX32(24), 0);
        else
            getScorePointsEnhanced(combo, 0, FX32(24), 0);
    }
    if (combo < 8)
        combo++;
    scoreCombo = combo;
}

void Switch::brickTopCallback(StageActor& self, StageActor& other)
{
    Switch& sw = static_cast<Switch&>(self);
    if (other.actorType == ACTOR_PLAYER) {
        s8 playerID = other.linkedPlayerID;
        sw.playersOnTop[playerID] = playerID;
        if (static_cast<Player&>(other).actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
            sw.hit = HitBlockBase::HIT_GROUND_POUND;
    }
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& entity = static_cast<StageEntity&>(other);
        if (entity.updateStateID != UPDATE_CARRIED && sw.knocksOff) {
            sw.scoreKnock(entity);
            entity.collisionType |= COLLISION_BLOCK;
            entity.blockHitDirection = getDirectionOf(entity.position.x - sw.position.x);
        }
    }
}

void Switch::brickSideCallback(StageActor& self, StageActor& other)
{
    Switch& sw = static_cast<Switch&>(self);
    s8 playerID = other.linkedPlayerID;
    if (other.actorType == ACTOR_PLAYER)
        sw.playersAtSide[playerID] = playerID;
    if (other.actorType == ACTOR_STAGE_ENTITY)      // a shell: the player it belongs to
        sw.playersAtSide[playerID] = playerID;
}

void Switch::pressCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    Switch& sw = static_cast<Switch&>(self);
    if (sw.pressDelay != 0)
        return;
    s8 playerID = other.linkedPlayerID;
    sw.playersOnTop[playerID] = playerID;
    sw.pressed = true;
    if (sw.side == ON_CEILING)
        other.velocity.y = FX32(-2);
}

Object* BrickExclamationSwitch::construct()
{
    return new BrickExclamationSwitch;
}

Object* ExclamationSwitch::construct()
{
    return new ExclamationSwitch;
}

Object* BrickPSwitch::construct()
{
    return new BrickPSwitch;
}

Object* PSwitch::construct()
{
    return new PSwitch;
}

Object* BrickQuestionSwitch::construct()
{
    return new BrickQuestionSwitch;
}

Object* Switch::construct()
{
    return new Switch;
}
