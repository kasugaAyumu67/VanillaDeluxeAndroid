// ov024
#include "Actors/Thwomp.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Particle.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_MODEL = 0x4F2,
    FILE_FACE = 0x4F3
};

enum { SHAKE_LANDS = 3 };

#define GIANT_SENSOR_FLAGS (CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_STOMP_BLOCKS \
    | CollisionMgr::SENSOR_BREAK_SOUND | CollisionMgr::SENSOR_THROUGH_BROKEN)

const fx32 Thwomp::attackRanges[2] = { FX32(48), FX32(80) };
const fx32 Thwomp::shakeOffsets[2] = { FX32(2), 0 };
const CollisionMgr::LineSensorH GiantThwomp::topSensor(CollisionMgr::SENSOR_LINE, FX32(-31), FX32(31), FX32(72));
const CollisionMgr::LineSensorH Thwomp::bottomSensor(CollisionMgr::SENSOR_LINE, FX32(-15), FX32(15), FX32(1));
const CollisionMgr::LineSensorH Thwomp::topSensor(CollisionMgr::SENSOR_LINE, FX32(-15), FX32(15), FX32(36));
const AcConfig Thwomp::acConfig = {
    { 0, FX32(18), FX32(13), FX32(15) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};
const AcConfig GiantThwomp::acConfig = {
    { 0, FX32(35), FX32(24), FX32(29) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_STARMAN), 0, damagePlayerCallback
};

const Thwomp::StateFunction Thwomp::sFall = &Thwomp::fallState;
const Thwomp::StateFunction Thwomp::sAttack = &Thwomp::attackState;
const Thwomp::StateFunction Thwomp::sIdle = &Thwomp::idleState;
const Thwomp::StateFunction Thwomp::sAlert = &Thwomp::alertState;
const Thwomp::StateFunction Thwomp::sRise = &Thwomp::riseState;
const Thwomp::StateFunction Thwomp::sLand = &Thwomp::landState;

const ActorProfile Thwomp::profile = { construct, 0x25, 0x33, loadResources };
const ActorProfile GiantThwomp::profile = { GiantThwomp::construct, 0x26, 0x34, loadResources };

s32 Thwomp::onDestroy()
{
    return true;
}

bool Thwomp::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 Thwomp::onCreate()
{
    if (!prepareResourcesSafe(0x60, Memory::gameHeapPtr))
        return 0;
    position.y -= FX32(4);
    isGiant = false;
    unusedFlag = settings & 0xF;
    if (id == THWOMP) {
        activeCollider.init(this, acConfig, 0);
        collisionMgr.init(this, &bottomSensor, &topSensor, NULL, NULL);
        scale.x = FX32(0.7);
        scale.y = FX32(0.7);
        scale.z = FX32(0.7);
        centerOffset.x = 0;
        centerOffset.y = FX32(18);
        centerOffset.z = 0;
        activeSize.x = 32;
        activeSize.y = 64;
        viewOffset.x = 0;
        viewOffset.y = 0;
        renderSize.x = 32;
        renderSize.y = 64;
    } else {
        isGiant = true;
        giantBottomSensor.flags = GIANT_SENSOR_FLAGS;
        giantBottomSensor.left = FX32(-31);
        giantBottomSensor.right = FX32(31);
        giantBottomSensor.y = FX32(1);
        activeCollider.init(this, GiantThwomp::acConfig, 0);
        collisionMgr.init(this, &giantBottomSensor, &GiantThwomp::topSensor, NULL, NULL);
        scale.x = FX32(1.4);
        scale.y = FX32(1.4);
        scale.z = FX32(1.4);
        centerOffset.x = 0;
        centerOffset.y = FX32(36);
        centerOffset.z = 0;
    }
    activeCollider.link();
    alpha = 0xFF;
    fogFlag = false;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-8);
    targetVelocity.z = 0;
    accelV = FX32(-0.25);
    switchState(sIdle);
    return true;
}

bool Thwomp::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    if (!faceAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_FACE), 0, model.texture))
        return false;
    return true;
}

#ifdef NSMB_PC
void Thwomp::preRender3D()
{
    // Which of three faces: calm, or how angry.
    u32 frames = faceAnimation.frameController.getFrameCount();
    PC_modelVariant = frames > 1 ? (faceAnimation.getFrame() * 2 + frames - 2) / (frames - 1) : 0;
}
#endif

bool Thwomp::riseState()
{
    if (updateStep == 0) {
        updateStep++;
        collisionMgr.clearCollision();
    } else if (updateStep != -1) {
        velocity.y = FX32(0.875);
        applyVelocity();
        if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING)) {
            switchState(sIdle);
            waitTimer = 12;
        }
    }
    return true;
}

bool Thwomp::landState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (waitTimer != 0) {
            waitTimer--;
            if (waitTimer == 32)
                faceAnimation.setSpeed(FX32(-0.5));
        } else {
            switchState(sRise);
        }
        faceAnimation.update();
    }
    return true;
}

bool Thwomp::fallState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.y = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyVelocity();
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        if (ground) {
            if (unusedFlag && ground & CollisionMgr::GROUND_PLATFORM)
                velocity.y = 0;
            if (ground & CollisionMgr::BRICK_HIT) {         // it falls on
                giantBottomSensor.flags = CollisionMgr::SENSOR_LINE;
                velocity.y = 0;
                ViewShaker::start(SHAKE_LANDS, viewID);
                spawnLandingParticles();
                collisionMgr.clearCollision();
            } else {
                switchState(sLand);
                waitTimer = 64;
                velocity.y = 0;
                if (SND::playSFX(SFX_LAND, &position)) {    // only where it can be heard
                    ViewShaker::start(SHAKE_LANDS, viewID);
                    spawnLandingParticles();
                }
            }
        }
    }
    return true;
}

void Thwomp::spawnLandingParticles() const
{
    if (!isGiant) {
        Particle::Handler::createParticle(0x1C, position);
        Particle::Handler::createParticle(0x1D, position);
    } else {
        Particle::Handler::createParticle(0x1E, position);
        Particle::Handler::createParticle(0x1F, position);
        Particle::Handler::createParticle(0x20, position);
    }
}

bool Thwomp::attackState()
{
    if (updateStep == 0) {
        updateStep++;
        shakeTimer = 8;
        shakePhase = 0;
    } else if (updateStep != -1) {
        if (shakeTimer != 0) {
            shakeTimer--;
            if (shakeTimer & 2) {
                shakePhase ^= 1;
                renderOffset.x = shakeOffsets[shakePhase];
            }
        } else {
            renderOffset.x = 0;
            switchState(sFall);
        }
    }
    return true;
}

bool Thwomp::alertState()
{
    if (updateStep == 0) {
        updateStep++;
        faceAnimation.init(0, FrameCtrl::ONCE, FX32(0.5), 0);
    } else if (updateStep != -1) {
        if (faceAnimation.finished())
            switchState(sAttack);
        faceAnimation.update();
    }
    return true;
}

bool Thwomp::idleState()
{
    if (updateStep == 0) {
        waitTimer = 0;
        updateStep++;
        if (isGiant)
            giantBottomSensor.flags = GIANT_SENSOR_FLAGS;
    } else if (updateStep != -1) {
        if (waitTimer != 0) {
            waitTimer--;
        } else if (checkPlayersInRange(attackRanges[isGiant], FX32(256))) {
            switchState(sAlert);
            velocity.y = 0;
        }
    }
    return true;
}

bool Thwomp::updateDefeatedMega()
{
    rotation.y = 0;
    applyVelocity();
    updateVerticalVelocity();
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

bool Thwomp::updateDefeated()
{
    rotation.y = 0;
    updateVerticalVelocity();
    applyVelocity();
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

void Thwomp::onBlockHit()
{
    StageEntity::onBlockHit();
    getScorePointsRegular(1, 0, FX32(24), linkedPlayerID);
    rotation.y = 0;
}

void Thwomp::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    rotation.y = 0;
}

void Thwomp::onStarmanHit()
{
    StageEntity::onStarmanHit();
    rotation.y = 0;
}

void Thwomp::onMegaKicked()
{
    StageEntity::onMegaKicked();
    rotation.y = 0;
}

void Thwomp::onMegaHit()
{
    StageEntity::onMegaHit();
    rotation.y = 0;
}

void Thwomp::updateState()
{
    if (updateFunction == NULL)
        switchState(sIdle);
    (this->**updateFunction)();
}

bool Thwomp::switchState(const StateFunction& function)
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

bool Thwomp::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_FACE, false);
    return true;
}

Object* GiantThwomp::construct()
{
    return new GiantThwomp;
}

Object* Thwomp::construct()
{
    return new Thwomp;
}
