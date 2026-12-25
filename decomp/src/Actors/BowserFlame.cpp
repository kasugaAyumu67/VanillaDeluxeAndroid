// ov013
#include "Actors/BowserFlame.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_MODEL = 0x578,
    FILE_ANIMATION,
    FILE_BLUE_MODEL,
    FILE_BLUE_ANIMATION
};

enum FlameParticle {
    PARTICLE_FLAME1 = 5,
    PARTICLE_FLAME2,
    PARTICLE_DRY_FLAME1 = 8,
    PARTICLE_DRY_FLAME2,
    PARTICLE_BURST_FLAME1 = 23,
    PARTICLE_BURST_FLAME2,
    PARTICLE_CHASING_FLAME1,
    PARTICLE_CHASING_FLAME2
};

enum {
    SFX_BURNS = 0xDF,
    SFX_FAILS = 0x125
};

enum {
    RESOURCE_HEAP_SIZE = 0x60,
    FIRST_POLYGON_ID = 5,
    POLYGON_IDS = 5
};

enum { TURN_PERIOD = 32, TURN_FRAMES = 7 };

// Frames that are left when a flame that goes after the player changes.
enum FlameTime {
    TIME_STRAIGHT = 243,
    TIME_BURST = 380,
    TIME_BURST_SLOWS = 368,
    TIME_CHASE = 270,
    TIME_CHASE_SLOWS = 258,
    TIME_CHASE_BEGINS = 240,
    TIME_SHORT_CHASE = 200,
    TIME_SHORT_CHASE_SLOWS = 188,
    TIME_SHORT_CHASE_BEGINS = 170
};

#define SMOKE_Z FX32(257)
#define FAST_SPEED FX32(3)
#define SPREAD_SPEED FX32(1.5)
#define CHASE_SPEED FX32(0.625)
#define SLOWDOWN FX32(0.19775390625)
#define SPREAD_SLOWDOWN FX32(0.07275390625)
#define TARGET_STEP FX32(32)
#define TARGET_DISTANCE FX32(48)            // to the left of the player
#define TURN_SPEED 0x100
#define VIEW_MARGIN FX32(32)
#define HALF_SIZE FX32(20)
#define VIEW_HEIGHT FX32(192)

const fx32 BowserFlame::spreadHeights[2] = { FX32(-208), FX32(208) };
const fx32 BowserFlame::velocities[2] = { FX32(1.25), FX32(-1.25) };
const u32 BowserFlame::modelFiles[TYPE_COUNT] = { FILE_MODEL, FILE_BLUE_MODEL, FILE_BLUE_MODEL, FILE_MODEL };
const u32 BowserFlame::animationFiles[TYPE_COUNT] = {
    FILE_ANIMATION, FILE_BLUE_ANIMATION, FILE_BLUE_ANIMATION, FILE_ANIMATION
};
const BowserFlame::ParticlePair BowserFlame::straightParticles[3] = {
    { PARTICLE_FLAME1, PARTICLE_FLAME2 },
    { PARTICLE_DRY_FLAME1, PARTICLE_DRY_FLAME2 },
    { PARTICLE_BURST_FLAME1, PARTICLE_BURST_FLAME2 }
};
const AcConfig BowserFlame::acConfig = {
    { 0, 0, FX32(5), FX32(5) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL), AC_BIT(ATTACK_STARMAN), 0,
    NULL
};
s8 BowserFlame::lastPolygonNumber = -1;
const ActorProfile BowserFlame::profile = { construct, BOWSER_FLAME_ID, 0x5A, NULL };

inline void BowserFlame::setVelocity(fx32 length)
{
    velocity.x = FX_Mul(length, FX_Cos(angle));
    velocity.y = FX_Mul(length, FX_Sin(angle));
    velocity.z = 0;
}

inline void BowserFlame::vanish()
{
    Vec3 place = position;
    place.z = SMOKE_Z;
    Particle::Handler::createSmokePuff(place);
}

inline void BowserFlame::aimAt(const Vec2& place)
{
    targetAngle = getAngleTo(place);
    turnFrames = TURN_FRAMES;
}

inline void BowserFlame::aimAtPlayer()
{
    Player* player = Game::getLocalPlayer();
    aimAt(Vec2(player->position.x, player->position.y));
}

inline void BowserFlame::turnToTarget(fx32 length)
{
    if (turnFrames <= 0)
        return;
    Math::stepFx<s16>(angle, targetAngle, TURN_SPEED);
    rotation.z = angle + 0x8000;
    setVelocity(length);
    turnFrames--;
}

inline bool BowserFlame::isAimTime()
{
    turnTimer++;
    turnTimer &= TURN_PERIOD - 1;
    return turnTimer == 0;
}

inline bool BowserFlame::isLifeOver()
{
    lifeTime--;
    return lifeTime == 0;
}

bool BowserFlame::skipRender()
{
    return false;
}

s32 BowserFlame::onDestroy()
{
    return 1;
}

void BowserFlame::onCleanupResources()
{
}

s32 BowserFlame::onRender()
{
    Vec3 place = position;
    Vec3s turn = rotation;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, turn.y);
    MTX::rotateZ(Game::modelMatrix, turn.z);
    model.matrix = Game::modelMatrix;
    NNS_G3dMdlSetMdlPolygonIDAll(model.data, polygonNumber + FIRST_POLYGON_ID);
    model.draw(&scale);
    return 1;
}

bool BowserFlame::isOutOfView()
{
    if (position.x + HALF_SIZE < Stage::cameraX[Game::localPlayerID] - VIEW_MARGIN)
        return true;
    fx32 top = -Stage::cameraY[Game::localPlayerID];
    if (position.y - HALF_SIZE > top + VIEW_MARGIN)
        return true;
    return position.y + HALF_SIZE < top - VIEW_HEIGHT - VIEW_MARGIN;
}

bool BowserFlame::updateMain()
{
    updateState();
    Vec3 place = position;
    place.z += FX32(1);
    emitterIDs[0] = Particle::Handler::runEmitterBoss(emitterIDs[0], particleIDs[0], place, NULL, NULL, NULL, NULL);
    emitterIDs[1] = Particle::Handler::runEmitterBoss(emitterIDs[1], particleIDs[1], place, NULL, NULL, NULL, NULL);
    SND::playSFXContinuous(SFX_BURNS, &position);
    s32 hit = checkPlayerHit();
    if (hit != HIT_NOTHING) {
        if (hit == HIT_PLAYER)
            vanish();
        destroy(true);
        return true;
    }
    if (isOutOfView())
        destroy(true);
    return true;
}

void BowserFlame::aimAtAngle()
{
    angle = settings >> SETTING_ANGLE_SHIFT;
    rotation.z = angle + 0x8000;
}

void BowserFlame::aimAroundPlayer()
{
    Player* player = Game::getLocalPlayer();
    Vec2 place(player->position.x, player->position.y);
    fx32 height = spreadHeights[settings >> SETTING_HEIGHT_SHIFT & 3];
    place.x -= TARGET_DISTANCE;
    place.y += height;
    if (height <= 0) {
        targetStep.x = 0;
        targetStep.y = TARGET_STEP;
    } else {
        targetStep.x = 0;
        targetStep.y = -TARGET_STEP;
    }
    target.x = place.x;
    target.y = place.y;
    angle = getAngleTo(place);
    rotation.z = angle + 0x8000;
}

void BowserFlame::aimSlowing()
{
    rotation.z = 0;
}

void BowserFlame::aimStraight()
{
    rotation.z = 0;
}

void BowserFlame::setBurstParticles()
{
    particleIDs[0] = PARTICLE_BURST_FLAME1;
    particleIDs[1] = PARTICLE_BURST_FLAME2;
}

void BowserFlame::setSpreadParticles()
{
    particleIDs[0] = PARTICLE_CHASING_FLAME1;
    particleIDs[1] = PARTICLE_CHASING_FLAME2;
}

void BowserFlame::setSlowParticles()
{
    particleIDs[0] = PARTICLE_CHASING_FLAME1;
    particleIDs[1] = PARTICLE_CHASING_FLAME2;
}

void BowserFlame::setStraightParticles()
{
    u32 breather = settings >> SETTING_KIND_SHIFT & 0xF;
    particleIDs[0] = straightParticles[breather].first;
    particleIDs[1] = straightParticles[breather].second;
}

bool BowserFlame::beginState()
{
    static const StateFunction states[TYPE_COUNT] = {
        &BowserFlame::straightState, &BowserFlame::slowState, &BowserFlame::spreadState, &BowserFlame::angleState
    };
    return switchState(states[settings & SETTING_TYPE], true);
}

s32 BowserFlame::onCreate()
{
    if (!prepareResourcesSafe(RESOURCE_HEAP_SIZE, Memory::gameHeapPtr))
        return 0;
    lastPolygonNumber = (s8)(lastPolygonNumber + 1) % POLYGON_IDS;
    polygonNumber = lastPolygonNumber;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    velocity.x = velocities[direction];
    velocity.y = 0;
    velocity.z = 0;
    properties = SURVIVES_GOAL | NO_GROUND_POUND | NO_MEGA_KICK | NO_MEGA | NO_STARMAN | NO_SLIDING | NO_BLUE_SHELL
                 | FENCE_SLAM | 0x2000;
    activeSize.x = 48;
    activeSize.y = 4;
    viewOffset.x = 0;
    viewOffset.y = 0;
    renderSize.x = 48;
    renderSize.y = 4;
    emitterIDs[0] = 0;
    emitterIDs[1] = 0;
    beginState();
    return 1;
}

s16 BowserFlame::getAngleTo(const Vec2& place)
{
    return Math::atan2(place.x - position.x, -(place.y - position.y)) - 0x4000;
}

bool BowserFlame::spreadState(bool switching)
{
    if (updateStep == 0) {
        turnTimer = -1;
        lifeTime = TIME_CHASE;
        textureAnimation.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        speed = SPREAD_SPEED;
        setSpreadParticles();
        aimAroundPlayer();
        updateStep++;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        if (lifeTime > TIME_CHASE_SLOWS)
            speed -= SPREAD_SLOWDOWN;
        if (isAimTime()) {
            aimAt(target);
            target.x += targetStep.x;
            target.y += targetStep.y;
        }
        turnToTarget(speed);
        applyMovement();
        textureAnimation.update();
        lifeTime--;
        if (lifeTime < TIME_CHASE_BEGINS)
            updateStep = 2;
    } else if (updateStep == 2) {
        if (isAimTime())
            aimAtPlayer();
        turnToTarget(CHASE_SPEED);
        applyMovement();
        textureAnimation.update();
        if (isLifeOver()) {
            vanish();
            destroy(true);
        }
    }
    return true;
}

bool BowserFlame::slowState(bool switching)
{
    if (updateStep == 0) {
        turnTimer = -1;
        lifeTime = TIME_CHASE;
        if (settings >> SETTING_SHORT_SHIFT & 0xF)
            lifeTime = TIME_SHORT_CHASE;
        textureAnimation.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        speed = FAST_SPEED;
        setSlowParticles();
        aimSlowing();
        angle = -0x8000;
        updateStep++;
    } else if (updateStep == -1) {
    } else if (updateStep == 1) {
        position.x -= speed;
        textureAnimation.update();
        lifeTime--;
        if (settings >> SETTING_SHORT_SHIFT & 0xF) {
            if (lifeTime > TIME_SHORT_CHASE_SLOWS)
                speed -= SLOWDOWN;
            else if (lifeTime < TIME_SHORT_CHASE_BEGINS)
                updateStep = 2;
        } else {
            if (lifeTime > TIME_CHASE_SLOWS)
                speed -= SLOWDOWN;
            else if (lifeTime < TIME_CHASE_BEGINS)
                updateStep = 2;
        }
    } else if (updateStep == 2) {
        if (isAimTime())
            aimAtPlayer();
        turnToTarget(CHASE_SPEED);
        applyMovement();
        textureAnimation.update();
        if (isLifeOver()) {
            vanish();
            destroy(true);
        }
    }
    return true;
}

bool BowserFlame::angleState(bool switching)
{
    if (updateStep == 0) {
        setBurstParticles();
        aimAtAngle();
        speed = FAST_SPEED;
        setVelocity(speed);
        lifeTime = TIME_BURST;
        textureAnimation.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        if (lifeTime >= TIME_BURST_SLOWS) {
            setVelocity(speed);
            speed -= SLOWDOWN;
        }
        applyVelocity();
        textureAnimation.update();
        if (isLifeOver()) {
            vanish();
            destroy(true);
        }
    }
    return true;
}

bool BowserFlame::straightState(bool switching)
{
    if (updateStep == 0) {
        velocity.x = FX32(-1.25);
        velocity.y = 0;
        velocity.z = 0;
        lifeTime = TIME_STRAIGHT;
        setStraightParticles();
        aimStraight();
        textureAnimation.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        updateStep++;
    } else if (updateStep != -1) {
        applyVelocity();
        textureAnimation.update();
        if (isLifeOver()) {
            vanish();
            destroy(true);
        }
    }
    return true;
}

s32 BowserFlame::checkPlayerHit()
{
    if (activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER)) {
        Player* player = activeCollider.getPlayer();
        if (Game::playerStarmanTimer[player->linkedPlayerID] == 0) {
            if (player->getShellState() == SHELL_IDLE) {
                SND::playSFX(SFX_FAILS, &position);
                return HIT_PLAYER;
            }
            if (player->getShellState() == SHELL_SLIDING) {
                SND::playSFX(SFX_FAILS, &position);
                return HIT_PLAYER;
            }
            if (player->currentPowerup == POWERUP_MEGA) {
                SND::playSFX(SFX_FAILS, &position);
                return HIT_PLAYER;
            }
            if (!player->isUnhurtable()) {
                if (isBelowCamera(position.y, activeCollider, player->linkedPlayerID))
                    return HIT_BELOW_VIEW;
                player->dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
                return HIT_PLAYER;
            }
        }
    }
    return HIT_NOTHING;
}

bool BowserFlame::updateState()
{
    if (!isSet(state))
        return true;
    return (this->*state)(false);
}

void BowserFlame::onStageBeaten(Player& player)
{
    vanish();
    SND::playSFX(SFX_HIT, &position);
    destroy(true);
}

bool BowserFlame::switchState(StateFunction next, bool switching)
{
    if (state == next)
        return true;
    if (isSet(state)) {
        updateStep = -1;
        (this->*state)(switching);
    }
    state = next;
    updateStep = 0;
    (this->*state)(switching);
    return true;
}

bool BowserFlame::onPrepareResources()
{
    u32 type = settings & SETTING_TYPE;
    if (!model.create(FS::Cache::getFile(modelFiles[type]), 0, 0))
        return false;
    return textureAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(animationFiles[type]), 0, model.texture);
}

bool BowserFlame::loadGiantResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BLUE_MODEL, false);
    FS::Cache::loadFile(FILE_BLUE_ANIMATION, false);
    return true;
}

bool BowserFlame::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    return true;
}

Object* BowserFlame::construct()
{
    return new BowserFlame;
}
