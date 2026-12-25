// ov033
#include "Actors/Wiggler.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum HeadAnimation {
    HEAD_WALK,
    HEAD_DAMAGE,                            // the body's second one is for this too
    HEAD_WALK_DAMAGE                        // the body walks as always
};

enum {
    PARTICLE_ANGER = 0xAE,
    PARTICLE_STEAM = 0xB5
};

#define PART_DISTANCE_Z FX32(32)

#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define GRAVITY FX32(-0.1875)
#define FALL_SPEED FX32(-4)
#define DEFEAT_SPIN 0x600

#define ANIMATION_SPEED FX32(0.5)
#define ANGRY_ANIMATION_SPEED FX32(2)
#define ANIMATION_ACCEL FX32(0.015625)
#define PART_ANIMATION_DELAY 3              // frames, for each part after the one before

#define COLOR_FRAME_RED FX32(2)

#define STOMP_WIGGLE_FRAMES 48
#define WIGGLE_FRAMES 24
#define WIGGLE_STEP FX32(0.0625)

#define TURN_DELAY 40
#define ANGER_FRAMES 96
#define STEAM_BEGIN 76
#define STEAM_END 93
#define BACK_FRAMES 48
#define FLIPPED_FRAMES 32
#define FLIP_SPEED 0x800
#define FLIPPED_ANGLE 0x8000
#define FLIPPED_PART_DELAY 6

const s16 Wiggler::turnSpeeds[2] = { 0x400, -0x400 };
const s16 Wiggler::rotationsY[2] = { 0x1000, -0x1000 };
const s16 Wiggler::walkSpeeds[2][2] = { { FX32(0.5), FX32(-0.5) }, { FX32(1), FX32(-1) } };
const fx32 Wiggler::middleHeights[2] = { FX32(10), FX32(20) };
const CollisionMgr::PointSensor Wiggler::bottomSensor(0, 0, 0);
const CollisionMgr::LineSensorH Wiggler::initialBodySensor(
    CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_LINE, FX32(-8), FX32(7), 0);
const u32 Wiggler::modelFiles[PART_COUNT] = { 0x51F, 0x4C3, 0x4C5, 0x4C7, 0x4C9 };
const u32 Wiggler::animationFiles[PART_COUNT] = { 0x518, 0x519, 0x51A, 0x51B, 0x51C };
const u32 Wiggler::colorAnimationFiles[PART_COUNT] = { 0x520, 0x4C4, 0x4C6, 0x4C8, 0x4CA };
const CollisionMgr::PointSensor Wiggler::sideSensors[2] = {
    CollisionMgr::PointSensor(0, FX32(8), FX32(8)), CollisionMgr::PointSensor(0, FX32(16), FX32(16))
};
const AcConfig Wiggler::acConfig = {
    { 0, FX32(14), FX32(14), FX32(14) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL),
    AC_OPTION_2, StageEntity::damagePlayerCallback
};
const s32 Wiggler::partDelays[2][PART_COUNT] = { { 0, 13, 34, 52, 72 }, { 0, 6, 17, 26, 36 } };
const FxRect Wiggler::partBoxes[PART_COUNT] = {
    { FX32(4), FX32(8), FX32(6), FX32(8) },
    { 0, FX32(8), FX32(6), FX32(8) },
    { 0, FX32(8), FX32(6), FX32(8) },
    { 0, FX32(8), FX32(6), FX32(8) },
    { 0, FX32(8), FX32(6), FX32(8) }
};

const ActorProfile Wiggler::profile = { Wiggler::construct, 0x6F, 0x81, Wiggler::loadResources };

inline void Wiggler::turnRed()
{
    for (s32 i = 0; i < PART_COUNT; i++)
        colorAnimations[i].setFrame(COLOR_FRAME_RED);
}

inline void Wiggler::startWiggle(u16 frames)
{
    wiggleTimer = frames;
    wiggleFactor = FX32(1);
}

inline void Wiggler::updateGround()
{
    updateVerticalVelocity();
    applyMovement();
    if (!collisionMgr.updateGroundCollision()) {
        isOnGround = false;
    } else {
        bodyCollisionMgr.updateBottomSensor(false);
        velocity.y = 0;
        isOnGround = true;
    }
}

inline void Wiggler::speedUp()
{
    animationSpeed += ANIMATION_ACCEL;
    if (animationSpeed > ANGRY_ANIMATION_SPEED)
        animationSpeed = ANGRY_ANIMATION_SPEED;
    models[0].setSpeed(animationSpeed);
}

void Wiggler::onBlockHit()
{
    if (mood < ANGRY) {
        mood++;
        turnRed();
    }
    animationSpeed = ANGRY_ANIMATION_SPEED;
}

bool Wiggler::skipRender()
{
    if (updateStateID == UPDATE_MAIN)
        return StageEntity::skipRender();
    return hiddenParts == ALL_PARTS;
}

void Wiggler::onGroundPound()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    fx32 force = player->constants->jumpVelocity + STOMP_JUMP_VELOCITY;
    if (mood < ANGRY) {
        mood++;
        turnRed();
        switchState(&Wiggler::flipState);
    }
    player->doJump(force, 0, true, true, 0);
    SND::playSFX(stompSFX, &position);
    startWiggle(STOMP_WIGGLE_FRAMES);
    wigglesUpDown = true;
}

void Wiggler::onMegaHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    Game::addMegaDestructionScore(linkedPlayerID, 10);
    direction = collisionDirection;
    fx32 speed = player->velocity.x - velocity.x + (unitDirection[direction] << 12);
    if (speed > FX32(6))
        speed = FX32(6);
    else if (speed < FX32(-6))
        speed = FX32(-6);
    defeatMega(speed, FX32(3), GRAVITY);
}

void Wiggler::onStarmanHit()
{
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 place(position);
    place.x += centerOffset.x;
    place.y += centerOffset.y;
    s8 combo = player->cycleStarmanScoreCombo();
    getScorePointsRegular(combo, centerOffset.x, centerOffset.y, linkedPlayerID);
    SND::playSFX(SFX_HIT, &place);
    defeat(0, FX32(5), GRAVITY, 0);
}

void Wiggler::onFireballHit()
{
    direction = collisionDirection;
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    SND::playSFX(SFX_HIT, &position);
    targetVelocity.y = FALL_SPEED;
    defeat(directionalDefeatedHVelocity[direction], FX32(3), GRAVITY, 0);
}

void Wiggler::onEntityHit()
{
    direction = collisionDirection;
    targetVelocity.y = FALL_SPEED;
    defeat(0, FX32(5), GRAVITY, 0);
}

s32 Wiggler::onDestroy()
{
    for (s32 i = 0; i < PART_COUNT; i++)
        colliders[i].unlink();
    return 1;
}

void Wiggler::onCleanupResources()
{
}

s32 Wiggler::onRender()
{
    u32 size = settings & SETTING_BIG;
    applyFireballWiggle();
    for (s32 i = 0; i < PART_COUNT; i++) {
        if (hiddenParts & 1 << i)
            continue;
        Vec3 place(partPositions[i]);
        Vec3s turned(rotation.x, partRotationsY[i], partRotationsZ[i]);
        place.y -= FX32(1);
        place.z -= i * PART_DISTANCE_Z;
        wrapPosition(place, &turned, true);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateY(Game::modelMatrix, turned.y);
        MTX::rotateX(Game::modelMatrix, turned.x);
        MTX::translate(Game::modelMatrix, 0, middleHeights[size], 0);
        MTX::rotateZ(Game::modelMatrix, turned.z);
        MTX::translate(Game::modelMatrix, 0, -middleHeights[size], 0);
        if (wigglesUpDown) {
            wiggleScale.x = FX32(1) << size;
            wiggleScale.z = FX32(1) << size;
        }
#ifdef NSMB_PC
        PC_modelVariant = colorAnimations[i].animation->frame != 0;          // it is red
#endif
        models[i].drawAt(Game::modelMatrix, &wiggleScale);
    }
    return 1;
}

void Wiggler::updateFireballWiggle()
{
    for (s32 i = 0; i < PART_COUNT; i++) {
        if (colliders[i].collidedGroups & AC_BIT(GROUP_FIREBALL)) {
            startWiggle(WIGGLE_FRAMES);
            break;
        }
    }
    if (wiggleTimer == 0) {
        wigglesUpDown = false;
        wiggleFactor = FX32(1);
        return;
    }
    wiggleTimer--;
    if (wiggleTimer & 4)
        wiggleFactor += WIGGLE_STEP;
    else
        wiggleFactor -= WIGGLE_STEP;
}

void Wiggler::updateAnimation()
{
    models[0].update();
    updateParts();
}

void Wiggler::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = self.intersectionDistX[GROUP_ENTITY];
    if (!isInState(&Wiggler::walkState) && !isInState(&Wiggler::turnState))
        return;
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0))
        switchState(&Wiggler::turnState);
}

void Wiggler::damagePlayer(ActiveCollider& self, Player& player)
{
    fx32 force = player.constants->jumpVelocity + STOMP_JUMP_VELOCITY;
    if (isInState(&Wiggler::walkState) || isInState(&Wiggler::turnState)) {
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, true);
        if (stomp != STOMP_NONE) {
            if (stomp != STOMP_NORMAL)
                return;
            startWiggle(STOMP_WIGGLE_FRAMES);
            wigglesUpDown = true;
            if (mood < ANGRY) {
                mood++;
                switchState(&Wiggler::angerState);
            }
            return;
        }
        if (player.getShellState() == SHELL_IDLE) {
            u8 side = (self.intersectionDistX[GROUP_PLAYER] & 0x80000000) >> 31;     // Direction from the player
            if (!isInState(&Wiggler::walkState) && !isInState(&Wiggler::turnState))
                return;
            if ((side == RIGHT && player.velH > 0) || (side != RIGHT && player.velH < 0))
                player.velH = 0;
            if (direction != side)
                switchState(&Wiggler::turnState);
            return;
        }
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
        return;
    }
    if (isInState(&Wiggler::flipState)) {
        player.doJump(force, 0, true, true, 0);
        SND::playSFX(stompSFX, &position);
        return;
    }
    if (updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, true) != STOMP_NONE) {
        startWiggle(WIGGLE_FRAMES);
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
}

bool Wiggler::updateDefeatedMega()
{
    updateVerticalVelocity();
    applyVelocity();
    updateAnimation();
    destroyInactive(0);
    return true;
}

bool Wiggler::updateDefeated()
{
    rotation.y += DEFEAT_SPIN;
    updateVerticalVelocity();
    applyVelocity();
    updateAnimation();
    destroyInactive(0);
    return true;
}

void Wiggler::defeat(fx32 velocityX, fx32 velocityY, fx32 accelY, u8 arg)
{
    for (s32 i = 0; i < PART_COUNT; i++)
        colliders[i].unlink();
    StageEntity::defeat(velocityX, velocityY, accelY, arg);
}

void Wiggler::defeatMega(fx32 velocityX, fx32 velocityY, fx32 accelY)
{
    for (s32 i = 0; i < PART_COUNT; i++)
        colliders[i].unlink();
    StageEntity::defeatMega(velocityX, velocityY, accelY);
}

bool Wiggler::updateMain()
{
    bodySensor.left = 0;
    bodySensor.right = partPositions[PART_COUNT - 1].x - partPositions[0].x;
    for (s32 i = 0; i < PART_COUNT; i++) {
        fx32 x = partPositions[i].x - partPositions[0].x;
        if (x < bodySensor.left)
            bodySensor.left = x;
        if (x > bodySensor.right)
            bodySensor.right = x;
    }
    updateState();
    updateParts();
    destroyInactive(0);
    for (s32 i = 0; i < PART_COUNT; i++)
        colliders[i].clearCollision();
    return true;
}

void Wiggler::updateParts()
{
    if (updateStateID != UPDATE_MAIN) {
        moveParts();
        advanceHistory();
        updatePartAnimations();
        return;
    }
    if (isInState(&Wiggler::flipState) || isInState(&Wiggler::backState)) {
        moveFlippedParts();
    } else if (!isInState(&Wiggler::angerState) || !(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY)) {
        moveParts();
        advanceHistory();
    }
    updatePartRotationsZ();
    updatePartAnimations();
}

// The parts catch up one frame at a time when their delays change.
void Wiggler::advanceHistory()
{
    u32 bigShift = settings & SETTING_BIG;
    for (s32 i = 0; i < PART_COUNT; i++) {
        s32 delay = partDelays[mood][i];
        if (updateStateID != UPDATE_MAIN)
            delay = partDelays[ANGRY][i];
        if (bigShift)
            delay <<= 1;
        u8 target = historyIndices[0] - delay;
        if (target >= HISTORY_FRAMES)
            target += HISTORY_FRAMES;
        if (target != historyIndices[i]) {
            historyIndices[i]++;
            if (historyIndices[i] >= HISTORY_FRAMES)
                historyIndices[i] -= HISTORY_FRAMES;
        }
        historyIndices[i]++;
        if (historyIndices[i] >= HISTORY_FRAMES)
            historyIndices[i] = 0;
    }
}

inline void Wiggler::placeCollider(s32 part, u32 bigShift)
{
    FxRect& rect = colliders[part].config.rect;
    const FxRect& box = partBoxes[part];
    if (part == 0) {
        rect.x = FX_Mul(box.x, FX_Cos(partRotationsY[0] - 0x4000)) << bigShift;
        rect.y = box.y << bigShift;
    } else {
        fx32 y = partPositions[part].y + (box.y << bigShift) - partPositions[0].y;
        rect.x = partPositions[part].x + (unitDirection[direction] * box.x << bigShift) - partPositions[0].x;
        rect.y = y;
    }
}

void Wiggler::moveFlippedParts()
{
    u32 bigShift = settings & SETTING_BIG;
    heightHistory[heightIndex] = position.y;
    for (s32 i = 0; i < PART_COUNT; i++) {
        u8 index = heightIndex - i * FLIPPED_PART_DELAY;
        if (index >= HISTORY_FRAMES)
            index += HISTORY_FRAMES;
        partPositions[i].y = heightHistory[index];
        placeCollider(i, bigShift);
    }
    heightIndex++;
    if (heightIndex >= HISTORY_FRAMES)
        heightIndex = 0;
}

void Wiggler::moveParts()
{
    u32 bigShift = settings & SETTING_BIG;
    positionHistory[historyIndices[0]] = position;
    rotationYHistory[historyIndices[0]] = rotation.y;
    for (s32 i = 0; i < PART_COUNT; i++) {
        partPositions[i] = positionHistory[historyIndices[i]];
        partRotationsY[i] = rotationYHistory[historyIndices[i]];
        if (updateStateID == UPDATE_MAIN)
            placeCollider(i, bigShift);
    }
}

void Wiggler::updatePartAnimations()
{
    u32 headAnimation = models[0].animID;
    animationHistory[animationIndex] = headAnimation != HEAD_WALK_DAMAGE ? headAnimation : HEAD_WALK;
    frameHistory[animationIndex] = models[0].frameController.currentFrame;
    for (s32 i = 1; i < PART_COUNT; i++) {
        s32 index = (animationIndex - i * PART_ANIMATION_DELAY) & (ANIMATION_FRAMES - 1);
        u32 animation = animationHistory[index];
        if (animation != models[i].animID)
            models[i].init(animation, FrameCtrl::LOOPING, FX32(1), 0);
        models[i].frameController.currentFrame = frameHistory[index];
    }
    animationIndex++;
    animationIndex &= ANIMATION_FRAMES - 1;
}

void Wiggler::updatePartRotationsZ()
{
    rotationZHistory[rotationZIndex] = rotation.z;
    for (s32 i = 0; i < PART_COUNT; i++) {
        u8 index = rotationZIndex - i * FLIPPED_PART_DELAY;
        if (index >= ROTATION_Z_FRAMES)
            index += ROTATION_Z_FRAMES;
        partRotationsZ[i] = rotationZHistory[index];
    }
    rotationZIndex++;
    if (rotationZIndex >= ROTATION_Z_FRAMES)
        rotationZIndex = 0;
}

s32 Wiggler::onCreate()
{
    u32 bigShift = settings & SETTING_BIG;
    if (!prepareResourcesSafe(0x1C0, Memory::gameHeapPtr))
        return 0;
    centerOffset.x = 0;
    centerOffset.y = FX32(8);
    centerOffset.z = 0;
    scale.x = FX32(1) << bigShift;
    scale.y = FX32(1) << bigShift;
    scale.z = FX32(1) << bigShift;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    isOnGround = false;
    if (settings & SETTING_WIDE_ACTIVE) {
        activeSize.x = 480;
        activeSize.y = 192;
        viewOffset.x = 0;
        viewOffset.y = 16;
        renderSize.x = 112;
        renderSize.y = 32;
    } else {
        activeSize.x = 112;
        activeSize.y = 192;
        viewOffset.x = 0;
        viewOffset.y = 16;
        renderSize.x = 112;
        renderSize.y = 32;
    }
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensors[bigShift], NULL);
    bodySensor = initialBodySensor;
    bodyCollisionMgr.init(this, &bodySensor, NULL, NULL, NULL);

    for (s32 i = 0; i < HISTORY_FRAMES; i++) {
        positionHistory[i] = position;
        rotationYHistory[i] = rotation.y;
    }
    for (s32 i = 0; i < ROTATION_Z_FRAMES; i++)
        rotationZHistory[i] = rotation.z;
    for (s32 i = 0; i < ANIMATION_FRAMES; i++) {
        frameHistory[i] = 0;
        animationHistory[i] = HEAD_WALK;
    }
    for (s32 i = 0; i < PART_COUNT; i++) {
        s32 delay = partDelays[mood][i];
        if (bigShift)
            delay <<= 1;
        u8 index = historyIndices[0] - delay;
        if (index >= HISTORY_FRAMES)
            index += HISTORY_FRAMES;
        historyIndices[i] = index;
        partPositions[i] = position;
        partRotationsY[i] = rotation.y;
        partRotationsZ[i] = rotation.z;

        const FxRect& box = partBoxes[i];
        partAcConfig = acConfig;
        partAcConfig.rect.x = partPositions[i].x + (unitDirection[direction] * box.x << bigShift) - partPositions[0].x;
        partAcConfig.rect.y = partPositions[i].y + (box.y << bigShift) - partPositions[0].y;
        partAcConfig.rect.halfWidth = box.halfWidth << bigShift;
        partAcConfig.rect.halfHeight = box.halfHeight << bigShift;
        colliders[i].init(this, partAcConfig, 0);
        colliders[i].link();
    }
    animationSpeed = ANIMATION_SPEED;
    switchState(&Wiggler::walkState);
    return 1;
}

bool Wiggler::turnState()
{
    if (updateStep == 0) {
        velocity.x = 0;
        direction ^= 1;
        updateStep++;
    } else if (updateStep != -1) {
        updateGround();
        rotation.y += turnSpeeds[direction];
        if (rotation.y >= rotationsY[RIGHT] || rotation.y <= rotationsY[LEFT])
            rotation.y = rotationsY[direction];
        if (rotation.y == rotationsY[direction]) {
            switchState(&Wiggler::walkState);
            return true;
        }
        if (mood != CALM)
            speedUp();
        models[0].update();
    }
    return true;
}

// It gets red from the head on, then steam comes out.
bool Wiggler::angerState()
{
    if (updateStep == 0) {
        models[0].init(HEAD_DAMAGE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        Particle::Handler::createParticle(PARTICLE_ANGER, position);
        timer = 0;
        velocity.x = 0;
        updateStep++;
    } else if (updateStep == -1) {
        animationSpeed = ANGRY_ANIMATION_SPEED;
    } else {
        updateGround();
        timer++;
        s32 part = timer >> 1;
        if (part < PART_COUNT)
            colorAnimations[part].setFrame(COLOR_FRAME_RED);
        if (timer > ANGER_FRAMES) {
            switchState(&Wiggler::walkState);
            return true;
        }
        if (timer >= STEAM_BEGIN && timer <= STEAM_END) {
            Vec3 place(position);
            Vec3 offset(0, 0, FX32(13));
            offset.applyRotXZ(rotation.y);
            place += offset;
            emitterID = Particle::Handler::runEmitter(emitterID, PARTICLE_STEAM, place, NULL, NULL, NULL, NULL);
        }
        models[0].update();
    }
    return true;
}

bool Wiggler::backState()
{
    if (updateStep == 0) {
        timer = BACK_FRAMES;
        updateStep++;
    } else if (updateStep != -1) {
        updateGround();
        if (timer != 0) {
            timer--;
        } else {
            rotation.z += FLIP_SPEED;
            if (rotation.z == 0) {
                switchState(&Wiggler::walkState);
                return true;
            }
        }
        speedUp();
        models[0].update();
    }
    return true;
}

bool Wiggler::flipState()
{
    if (updateStep == 0) {
        models[0].init(HEAD_DAMAGE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        Particle::Handler::createParticle(PARTICLE_ANGER, position);
        u32 bigShift = settings & SETTING_BIG;
        heightIndex = historyIndices[0];
        for (s32 i = 0; i < HISTORY_FRAMES; i++)
            heightHistory[i] = positionHistory[i].y;
        timer = FLIPPED_FRAMES;
        rotation.y = rotationsY[direction];
        velocity.x = 0;
        velocity.y = FX32(3) << bigShift;
        velocity.z = 0;
        updateStep++;
    } else if (updateStep != -1) {
        updateGround();
        u16 angle = rotation.z + FLIP_SPEED;
        if (angle >= FLIPPED_ANGLE)
            angle = FLIPPED_ANGLE;
        rotation.z = angle;
        if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
            if (timer != 0) {
                timer--;
            } else if (angle == FLIPPED_ANGLE) {
                switchState(&Wiggler::backState);
                return true;
            }
        }
        models[0].update();
    }
    return true;
}

bool Wiggler::walkState()
{
    if (updateStep == 0) {
        if (mood != CALM)
            models[0].init(HEAD_WALK_DAMAGE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        rotation.y = rotationsY[direction];
        velocity.x = walkSpeeds[mood][direction];
        targetVelocity.x = 0;
        targetVelocity.y = FALL_SPEED;
        targetVelocity.z = 0;
        turnTimer = TURN_DELAY;
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision()) {
            bodyCollisionMgr.updateBottomSensor(false);
            isOnGround = true;
            velocity.y = 0;
        } else {
            if (isOnGround) {               // it doesn't walk off an edge
                position = lastPosition;
                collisionMgr.updateGroundCollision();
                switchState(&Wiggler::turnState);
                return true;
            }
            isOnGround = false;
        }
        if (collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT)) {
            switchState(&Wiggler::turnState);
            return true;
        }
        if (mood != CALM) {
            if (getHorizontalDirectionToPlayer(position) == direction) {
                turnTimer = TURN_DELAY;
            } else {
                turnTimer--;
                if (turnTimer == 0) {
                    switchState(&Wiggler::turnState);
                    return true;
                }
            }
            speedUp();
        }
        models[0].update();
    }
    return true;
}

bool Wiggler::updateState()
{
    return (this->*updateFunction)();
}

bool Wiggler::switchState(StateFunction function)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool Wiggler::loadResources()
{
    for (s32 i = 0; i < PART_COUNT; i++) {
        FS::Cache::loadFile(modelFiles[i], false);
        FS::Cache::loadFile(animationFiles[i], false);
        FS::Cache::loadFile(colorAnimationFiles[i], false);
    }
    return true;
}

bool Wiggler::onPrepareResources()
{
    for (s32 i = 0; i < PART_COUNT; i++) {
        void* modelFile = FS::Cache::getFile(modelFiles[i]);
        if (!models[i].create(modelFile, FS::Cache::getFile(animationFiles[i]), 0, 0, 0))
            return false;
        if (!colorAnimations[i].create(&models[i].renderObj, FS::Cache::getFile(colorAnimationFiles[i]), 0,
                                       models[i].texture))
            return false;
        models[i].init(HEAD_WALK, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        colorAnimations[i].setFrame(0);
    }
    return true;
}

Object* Wiggler::construct()
{
    return new Wiggler;
}
