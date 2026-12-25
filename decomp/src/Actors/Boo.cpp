// ov071
#include "Actors/Boo.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageView.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_ANIMATION = 0x4B3,
    FILE_MODEL = 0x4B4,
    FILE_FACE = 0x4B5
};

enum { PICTURE_FILES = 22 };                // of OAM::fileEntries

enum ModelAnimation {
    ANIMATION_WAIT,
    ANIMATION_MOVE,
    ANIMATION_EXPAND
};

enum FaceAnimation {
    FACE_WAIT,
    FACE_EXPAND
};

enum {                                      // of the model
    NODE_ROOT = 0,
    NODE_MOUTH = 3,
    NODE_TAIL = 4
};

enum { PICTURE_SHY = 3 };

enum {
    SFX_BOO = 0xA2,
    SFX_DEFLATE = 0xA6,
    SFX_INFLATE = 0xA7,
    SFX_BALLOON_CHASE = 0xA8
};

enum {
    PARTICLE_INFLATE_SMALL_RIGHT = 0xC,
    PARTICLE_INFLATE_LARGE_RIGHT,
    PARTICLE_INFLATE_SMALL_LEFT,
    PARTICLE_INFLATE_LARGE_LEFT,
    PARTICLE_DEFLATE_LEFT = 0x11,
    PARTICLE_DEFLATE_RIGHT
};

#define ANIMATION_SPEED FX32(0.5)
#define BOO_HITBOX FX32(9)
#define BALLOON_HITBOX FX32(18)
#define BALLOON_FULL FX32(3)
#define BALLOON_EMPTY FX32(0.75)
#define EVENT_BALLOON_EMPTY FX32(1.125)
#define CHASER_SCALE FX32(2)

const s16 Boo::rotationYStep[2] = { 0x100, -0x100 };
const s16 Boo::balloonRotationY[2] = { 0x2000, -0x2000 };
const s16 Boo::balloonRotationYStep[2] = { 0x400, -0x400 };
const s16 Boo::rotationY[2] = { 0x2000, -0x2000 };
const u16 Boo::waveFrameIDs[4] = { 0, 1, 2, 1 };
const u16 Boo::turnFrameIDs[2][4] = { { 4, 5, 6 }, { 6, 5, 4 } };
const AcConfig Boo::acConfig = {
    { 0, FX32(7), FX32(18), FX32(18) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};
const fx32 Boo::stackOffsets[8] = {
    0, FX32(8), FX32(16), FX32(-8), FX32(12), FX32(-16), FX32(8), FX32(-4)
};
const fx32 Boo::chaseVelocitiesY[SPEED_COUNT][2] = {
    { FX32(0.625), FX32(-0.625) }, { FX32(1.25), FX32(-1.25) }, { FX32(0.5), FX32(-0.5) },
    { FX32(3), FX32(-3) }, { FX32(0.375), FX32(-0.375) }
};
const fx32 Boo::chaseAccelerationsX[SPEED_COUNT][2] = {
    { 0x20, -0x20 }, { 0x80, -0x80 }, { 0xC0, -0xC0 }, { 0x100, -0x100 }, { 0x20, -0x20 }
};
const fx32 Boo::balloonChaseAccelerationsX[SPEED_COUNT][2] = {
    { 0x20, -0x20 }, { 0x80, -0x80 }, { 0xC0, -0xC0 }, { 0x100, -0x100 }, { 0x20, -0x20 }
};
const fx32 Boo::chaseVelocitiesX[SPEED_COUNT][2] = {
    { FX32(0.625), FX32(-0.625) }, { FX32(1.25), FX32(-1.25) }, { FX32(1), FX32(-1) },
    { FX32(1), FX32(-1) }, { FX32(0.375), FX32(-0.375) }
};
const fx32 Boo::balloonChaseVelocitiesX[SPEED_COUNT][2] = {
    { FX32(0.625), FX32(-0.625) }, { FX32(1.25), FX32(-1.25) }, { FX32(0.75), FX32(-0.75) },
    { FX32(0.75), FX32(-0.75) }, { FX32(0.375), FX32(-0.375) }
};
const fx32 Boo::chaseAccelerationsY[SPEED_COUNT][2] = {
    { 0x20, -0x20 }, { 0x80, -0x80 }, { 0x40, -0x40 }, { 0x100, -0x100 }, { 0x20, -0x20 }
};

const Boo::StateFunction Boo::eventInflateFunction = &Boo::eventInflateState;
const Boo::StateFunction Boo::mainFunction = &Boo::mainState;
const Boo::StateFunction Boo::eventDeflateFunction = &Boo::eventDeflateState;

const ActorProfile Boo::profile = { Boo::construct, 0x29, 0x37, Boo::loadResources };
const ActorProfile BalloonBoo::profile = { BalloonBoo::construct, 0x2A, 0x38, BalloonBoo::loadResources };

inline void Boo::setScale(fx32 size)
{
    scale.x = size;
    scale.y = size;
    scale.z = size;
}

inline void Boo::setHitboxSize(fx32 halfSize)
{
    hitbox.halfWidth = FX_Mul(scale.x, halfSize);
    hitbox.halfHeight = FX_Mul(scale.y, halfSize);
}

#ifdef NSMB_PC
// With the program's model instead of the picture, if it has one.
bool Boo::drawModel(const Vec3& place)
{
    if (!PC_hasModel(PC_MODEL_BOO))
        return false;
    PCPicture picture;
    picture.place = place;
    picture.place.z = layerPosition[backLayer];
    picture.angle = rotation.x;
    picture.pivotY = 0;
    picture.scale.x = picture.scale.y = picture.scale.z = FX32(1);
    picture.turn = directionalRotationY[direction];
    picture.tilt = 0;
    u32 motion = PC_MOTION_WALK;
    fx32 time = (u16)bobAngle >> 4;                 // it bobs all the time
    if (booAnimation == BOO_TURNS)
        picture.turn = PC_turnBetween(picture.turn, -picture.turn, turnTimer != 0 ? 0 : animationFrame * 2 + animationTimer, 6);
    else if (booAnimation == BOO_SHY)
        motion = PC_MOTION_SHY;
    PC_drawInstead(picture, PC_MODEL_BOO, motion, time);
    return true;
}
#endif

s32 Boo::onRender()
{
    if (isBalloon) {
        StageEntity3DAnm::onRender();
        Vec3 root;
        model.getNodePosition(NODE_ROOT, root);
        rootPosition = Vec3::sub(root, position);
        rootPosition.y -= FX32(6);
        model.getNodePosition(NODE_TAIL, tailPosition);
        model.getNodePosition(NODE_MOUTH, mouthPosition);
    } else {
        Vec3 drawPosition(position);
        Vec3s drawRotation(rotation);
        drawPosition.y += bobOffsetY;
        wrapPosition(drawPosition, &drawRotation, true);
#ifdef NSMB_PC
        if (drawModel(drawPosition))
            return 1;
#endif
        u32 flip = 0;
        if (booAnimation != BOO_TURNS && direction != RIGHT)
            flip = OAM::FLIP_X;
        Vec2 drawScale(FX32(1), FX32(1));
        s16 pivot[2] = { 0, 0 };
        OAM::drawSprite(pictures[picture], drawPosition.x, drawPosition.y, (OAM::Flags)(flip | getSpriteFlags(0)), 0, 3,
                        &drawScale, rotation.x, pivot, OAM::SETTINGS_NONE);
    }
    return 1;
}

bool Boo::updateMain()
{
    if (type != TYPE_BOO) {
        updateState();
    } else {
        updateMusicEvents();
        countDown(turnTimer);
        countDown(shyTimer);
        updateState();
    }
    if (isInState(mainFunction)) {
        if (type == TYPE_BALLOON)
            destroyViewLeft();
        else
            destroyInactive(0);
    }
    countDown(manualTimerA);
    return true;
}

bool Boo::destroyViewLeft()
{
    FxRect box = getBoxAround(activeSize);
    if (!isOutOfView(position, box, viewID))
        return false;
    destroy(permanentDestroy);
    return true;
}

s32 Boo::onCreate()
{
    if (id == 0x29) {
        type = TYPE_BOO;
        isBalloon = false;
    } else {
        type = TYPE_BALLOON;
        if (Stage::eventData[0] != 0 || Stage::eventData[1] != 0)
            type = TYPE_EVENT_BALLOON;
        isBalloon = true;
        if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
            return 0;
    }
    u32 setting = settings;
    speedType = setting & SETTING_SPEED;
    if (speedType > SPEED_FAST)
        speedType = SPEED_FAST;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    direction = getHorizontalDirectionToPlayer(position);
    zoneID = 0;
    staysInZone = 0;
    if (type == TYPE_BALLOON || type == TYPE_EVENT_BALLOON) {
        isChaser = setting >> SETTING_CHASER_SHIFT & SETTING_CHASER_MASK;
        if (isChaser) {
            type = TYPE_CHASER_BALLOON;
            speedType = SPEED_CHASER_BALLOON;
            balloonScale = CHASER_SCALE;
            setScale(CHASER_SCALE);
        } else {
            if (type == TYPE_BALLOON) {
                zoneID = setting >> SETTING_ZONE_SHIFT;
                staysInZone = setting >> SETTING_IN_ZONE_SHIFT & SETTING_IN_ZONE_MASK;
            }
            speedType = SPEED_BALLOON;
            balloonScale = BALLOON_FULL;
            setScale(BALLOON_FULL);
        }
        centerOffset.x = 0;
        centerOffset.y = 0;
        centerOffset.z = 0;
        hitbox.x = 0;
        hitbox.y = 0;
        setHitboxSize(BALLOON_HITBOX);
        activeCollider.shape = ActiveCollider::ROUND;
        rotation.y = directionalRotationY[direction];
        if (type == TYPE_BALLOON)
            forceRender = true;
    } else {
        setScale(FX32(1));
        centerOffset.x = 0;
        centerOffset.y = FX32(8);
        centerOffset.z = 0;
        hitbox.x = 0;
        hitbox.y = 0;
        setHitboxSize(BOO_HITBOX);
        activeCollider.shape = ActiveCollider::ROUND;
        stackIndex = Stage::currentBooStackIndex;
        Stage::currentBooStackIndex = (stackIndex + 1) & 7;
    }
    activeCollider.link();
    activeCollider.config.rect = hitbox;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    booAnimation = BOO_CHASES;
    animationFrame = 0;
    picture = 0;
    animationTimer = 0;
    bobOffsetY = 0;
    spawnY = position.y;
    bobAngle = 0;
    velocity.y = 0;
    cooldownA = 0;
    chaseSoundTimer = 0;
    inflateSoundTimer = 0;
    deflateEmitterLeft = 0;
    deflateEmitterRight = 0;
    inflateSmallEmitterRight = 0;
    inflateLargeEmitterRight = 0;
    inflateSmallEmitterLeft = 0;
    inflateLargeEmitterLeft = 0;
    turnTimer = 0;
    shyTimer = 0;
    unk596 = 0;
    stopped = false;
    unk58C = 0;
    spawnPositionCentered = position;
    spawnPosition = position;
    spawnPositionCentered.y += FX32(8);
    switchState(mainFunction);
    return 1;
}

bool Boo::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return faceAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_FACE), 0, model.texture);
}

bool Boo::eventInflateState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateStandard();
        balloonScale += 0xD;
        if (balloonScale >= BALLOON_FULL) {
            balloonScale = BALLOON_FULL;
            switchState(mainFunction);
        }
        setScale(balloonScale);
        setHitboxSize(BALLOON_HITBOX);
        hitbox.y = rootPosition.y;
        activeCollider.config.rect = hitbox;
        model.update();
    }
    return true;
}

bool Boo::eventDeflateState()
{
    if (updateStep == 0) {
        updateStep++;
        balloonScale = BALLOON_FULL;
    } else if (updateStep != -1) {
        balloonScale -= FX32(0.25);
        if (balloonScale <= EVENT_BALLOON_EMPTY) {
            balloonScale = EVENT_BALLOON_EMPTY;
            switchState(eventInflateFunction);
        }
        setScale(balloonScale);
        setHitboxSize(BALLOON_HITBOX);
        hitbox.y = rootPosition.y;
        activeCollider.config.rect = hitbox;
        model.update();
    }
    return true;
}

bool Boo::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        if (isBalloon) {
            model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
            faceAnimation.init(FACE_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
        } else {
            booAnimation = BOO_CHASES;
            turning = false;
        }
    } else if (updateStep != -1) {
        if (type == TYPE_BALLOON)
            speedType = hasLeftCamera() ? SPEED_BALLOON_FAR : SPEED_BALLOON;
        if (staysInZone)
            updateZoneLimited();
        else if (type != TYPE_BOO || !stopped)
            updateStandard();
        if (type == TYPE_EVENT_BALLOON && (eventMask & Stage::events) != 0)
            switchState(eventDeflateFunction);
        if (isBalloon) {
            faceAnimation.update();
            model.update();
        } else {
            updateSpriteAnimation();
        }
    }
    return true;
}

void Boo::updateZoneLimited()
{
    BalloonAnimation animation = BALLOON_DEFLATES;
    BalloonAnimation change = BALLOON_DEFLATES;
    Player* player = getClosestPlayer(NULL, NULL);
    s32 distance = (player->position.x - position.x) >> 12;
    if (checkPlayerInZone(player)) {
        if (distance == 0 || updateChase())
            animation = BALLOON_INFLATES;
        else
            updateZoneLimit();
    } else {
        animation = BALLOON_WAITS;
    }
    if (animation != BALLOON_DEFLATES) {
        velocity.x = 0;
        velocity.y = 0;
        change = animation;
        cooldownA = 4;
    }
    balloonAnimation = animation;
    updateAnimations(change);
}

void Boo::updateStandard()
{
    BalloonAnimation animation = BALLOON_DEFLATES;
    BalloonAnimation change = BALLOON_DEFLATES;
    s32 distance = (getClosestPlayer(NULL, NULL)->position.x - position.x) >> 12;
    if (distance == 0 || updateChase()) {
        shyTimer = 16;
        animation = BALLOON_INFLATES;
    } else if (isBalloon) {
        if (balloonAnimation != BALLOON_DEFLATES)
            SND::playSFXUnique(SFX_BOO, &position);
    } else {
        if (turning) {
            if (turnTimer == 0)
                booAnimation = BOO_TURNS;
        } else if (shyTimer != 0) {
            booAnimation = BOO_SHY;
        } else {
            booAnimation = BOO_CHASES;
        }
        if (shyTimer == 1)
            SND::playSFXUnique(SFX_BOO, &position);
    }
    if (animation != BALLOON_DEFLATES) {
        velocity.x = 0;
        velocity.y = 0;
        cooldownA = 4;
        booAnimation = BOO_SHY;
        change = BALLOON_INFLATES;
    }
    balloonAnimation = animation;
    updateAnimations(change);
}

void Boo::updateAnimations(BalloonAnimation change)
{
    if (isBalloon) {
        updateTurnRotation();
        if (type == TYPE_BALLOON) {
            u32 animation = ANIMATION_WAIT;
            if (change == BALLOON_DEFLATES) {
                animation = ANIMATION_MOVE;
                balloonScale -= 0x40;
                if (balloonScale <= BALLOON_EMPTY) {
                    animation = ANIMATION_WAIT;
                    balloonScale = BALLOON_EMPTY;
                }
            } else if (change == BALLOON_INFLATES) {
                animation = ANIMATION_EXPAND;
                balloonScale += 0x10;
                if (balloonScale >= BALLOON_FULL) {
                    animation = ANIMATION_WAIT;
                    balloonScale = BALLOON_FULL;
                }
            }
            setScale(balloonScale);
            setHitboxSize(BALLOON_HITBOX);
            hitbox.y = rootPosition.y;
            if (animation == ANIMATION_MOVE) {
                SND::playSFXContinuous(SFX_DEFLATE, &position);
                if (model.animID != ANIMATION_MOVE) {
                    model.init(ANIMATION_MOVE, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                    faceAnimation.init(FACE_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                }
                updateChaseSound();
                updateDeflateParticles();
            } else if (animation == ANIMATION_EXPAND) {
                updateInflateSound();
                if (model.animID != ANIMATION_EXPAND) {
                    model.init(ANIMATION_EXPAND, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                    faceAnimation.init(FACE_EXPAND, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                }
                updateInflateParticles();
            } else {
                if (model.animID != ANIMATION_WAIT) {
                    model.init(ANIMATION_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                    faceAnimation.init(FACE_WAIT, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
                }
                if (balloonAnimation != BALLOON_WAITS && balloonScale == BALLOON_EMPTY)
                    updateChaseSound();
            }
        }
    } else {
        bobAngle += 0x400;
        bobOffsetY = FX_Mul(FX_Sin(bobAngle), FX32(3));
        hitbox.y = FX_Mul(bobOffsetY, scale.y);
    }
    activeCollider.config.rect = hitbox;
}

static inline void accelerate(fx32& velocity, fx32 acceleration, fx32 fastest, bool canBeFaster)
{
    if (canBeFaster)
        velocity += acceleration;
    else
        velocity = fastest;
}

bool Boo::updateChase()
{
    Player* player = getClosestPlayer(NULL, NULL);
    u8 directionToPlayer = getHorizontalDirectionToPlayer(position);
    fx32 targetY;
    if (isBalloon)
        targetY = player->getCenterY() - FX32(8);
    else
        targetY = player->getCenterY() + stackOffsets[stackIndex];
    s32 distanceX = (player->position.x - position.x) >> 12;
    if (player->direction != directionToPlayer)
        return true;
    if (!isBalloon && shyTimer != 0)
        return false;

    u8 left = getDirectionOf(distanceX);
    if (direction != left && !turning) {
        turning = true;
        if (isBalloon) {
            direction ^= 1;
        } else {
            animationFrame = 0;
            animationTimer = 0;
            turnTimer = 16;
        }
    }
    if (cooldownA == 0 && !turning) {
        if (type == TYPE_BALLOON && velocity.y != 0) {
            fx32 fastest = balloonChaseVelocitiesX[speedType][left];
            accelerate(velocity.x, balloonChaseAccelerationsX[speedType][left], fastest,
                       left ? velocity.x >= fastest : velocity.x <= fastest);
        } else {
            fx32 fastest = chaseVelocitiesX[speedType][left];
            accelerate(velocity.x, chaseAccelerationsX[speedType][left], fastest,
                       left ? velocity.x >= fastest : velocity.x <= fastest);
        }
    }

    s32 distanceY = (targetY - (position.y + FX32(8))) >> 12;
    if (MATH_ABS(distanceY) < 4) {
        velocity.y = 0;
    } else if (cooldownA == 0 && !turning) {
        u8 down = getDirectionOf(distanceY);
        fx32 fastest = chaseVelocitiesY[speedType][down];
        accelerate(velocity.y, chaseAccelerationsY[speedType][down], fastest,
                   down ? velocity.y > fastest : velocity.y < fastest);
    }
    applyVelocity();
    return false;
}

void Boo::updateInflateSound()
{
    chaseSoundTimer = 0;
    countDown(inflateSoundTimer);
    if (inflateSoundTimer != 0)
        return;
    if (((model.frameController.currentFrame + FX32(1)) & ~0xFFF) != FX32(4))
        return;
    SND::playSFX(SFX_INFLATE, &position);
    inflateSoundTimer = 3;
}

void Boo::updateChaseSound()
{
    inflateSoundTimer = 0;
    countDown(chaseSoundTimer);
    if (chaseSoundTimer != 0)
        return;
    chaseSoundTimer = 8;
    SND::playSFX(SFX_BALLOON_CHASE, &position);
}

// The larger it is, the more air comes out.
void Boo::updateDeflateParticles()
{
    s32 size = (scale.x - BALLOON_EMPTY) >> 4;
    fx16 smokeScale = size * 42 + FX16(3);
    fx16 smokeVelocity = size * 11 + 0x990;
    if (direction == RIGHT) {
        deflateEmitterLeft = Particle::Handler::runEmitterInitialVelocityAxis(
            deflateEmitterLeft, PARTICLE_DEFLATE_LEFT, tailPosition, NULL, NULL, &smokeScale, &smokeVelocity, NULL);
    } else {
        deflateEmitterRight = Particle::Handler::runEmitterInitialVelocityAxis(
            deflateEmitterRight, PARTICLE_DEFLATE_RIGHT, tailPosition, NULL, NULL, &smokeScale, &smokeVelocity, NULL);
    }
}

void Boo::updateInflateParticles()
{
    s32 size = (scale.x - BALLOON_EMPTY) >> 4;
    fx16 smallScale = size * 18 + FX16(4.25);
    fx16 largeScale = size * 25 + FX16(6);
    if (direction == RIGHT) {
        inflateSmallEmitterRight = Particle::Handler::runEmitter(
            inflateSmallEmitterRight, PARTICLE_INFLATE_SMALL_RIGHT, mouthPosition, NULL, NULL, &smallScale, NULL);
        inflateLargeEmitterRight = Particle::Handler::runEmitter(
            inflateLargeEmitterRight, PARTICLE_INFLATE_LARGE_RIGHT, mouthPosition, NULL, NULL, &largeScale, NULL);
    } else {
        inflateSmallEmitterLeft = Particle::Handler::runEmitter(
            inflateSmallEmitterLeft, PARTICLE_INFLATE_SMALL_LEFT, mouthPosition, NULL, NULL, &smallScale, NULL);
        inflateLargeEmitterLeft = Particle::Handler::runEmitter(
            inflateLargeEmitterLeft, PARTICLE_INFLATE_LARGE_LEFT, mouthPosition, NULL, NULL, &largeScale, NULL);
    }
}

bool Boo::updateZoneLimit()
{
    if (isPlayerInZone((const Player&)*this, zoneID))       // it only looks at the actor's position
        return false;
    Rectangle<fx32> zone;
    StageZone::get(zoneID, &zone);
    fx32 right = zone.x + zone.width;
    fx32 bottom = zone.y - zone.height;
    if (position.y >= zone.y)
        position.y = zone.y;
    if (position.y <= bottom)
        position.y = bottom;
    if (position.x <= zone.x)
        position.x = zone.x;
    if (zone.x >= right)                    // the game's mistake: position.x is meant, twice
        position.x = zone.x;
    return true;
}

bool Boo::checkPlayerInZone(Player* player)
{
    return isPlayerInZone(*player, zoneID);
}

bool Boo::updateTurnRotation()
{
    if (!turning)
        return false;
    if (type == TYPE_BALLOON) {
        if (!rotateToTarget((s16*)balloonRotationY, (s16*)balloonRotationYStep))
            return false;
    } else {
        if (!rotateToTarget((s16*)rotationY, (s16*)rotationYStep))
            return false;
    }
    turning = false;
    return true;
}

bool Boo::hasLeftCamera()
{
    return Stage::isOutsideCamera(position, getBoxAround(renderSize), Game::localPlayerID);
}

void Boo::updateMusicEvents()
{
    if (SND::bgmVariables[2] <= 0)
        return;
    stopped = true;
    unk58C = 0;
    unk590 = 0;
}

void Boo::updateSpriteAnimation()
{
    if (booAnimation == BOO_CHASES) {
        animationTimer++;
        if (animationTimer >= 8) {
            animationTimer = 0;
            animationFrame++;
            if (animationFrame >= 4)
                animationFrame = 0;
        }
        picture = waveFrameIDs[animationFrame];
    } else if (booAnimation == BOO_TURNS) {
        if (turnTimer != 0)
            return;
        animationTimer++;
        if (animationTimer >= 2) {
            animationTimer = 0;
            animationFrame++;
            if (animationFrame >= 3) {
                animationFrame = 0;
                turning = false;
                direction ^= 1;
                picture = waveFrameIDs[animationFrame];
                booAnimation = BOO_CHASES;
                return;
            }
        }
        picture = turnFrameIDs[direction][animationFrame];
    } else {
        picture = PICTURE_SHY;
    }
}

void Boo::damagePlayer(ActiveCollider& self, Player& player)
{
    Boo* boo = (Boo*)self.owner;
    if (player.isUnhurtable() || player.getShellState() == SHELL_IDLE)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    if (!boo->isBalloon && Game::getPlayerCount() == 1)
        manualTimerA = 2;
}

void Boo::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    (this->**updateFunction)();
}

bool Boo::switchState(const StateFunction& function)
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

bool Boo::loadResources()
{
    OAM::loadFilesToVRAM(PICTURE_FILES);
    return true;
}

bool BalloonBoo::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_FACE, false);
    return true;
}

BalloonBoo::~BalloonBoo()
{
}

Object* BalloonBoo::construct()
{
    return new BalloonBoo;
}

Object* Boo::construct()
{
    return new Boo;
}
