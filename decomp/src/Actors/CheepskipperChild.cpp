// ov050
#include "Actors/Cheepskipper.hpp"
#include "Actors/Liquid.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_CHEEP_ANIMATION = 0x5BB,
    FILE_CHEEP_MODEL = 0x5BC
};

enum { ANIMATION_CHEEP_SWIM };

enum { SFX_WATER_SPLASH = 0x173 };

enum { RIPPLE_WEAK = 1 };                   // for Liquid::addRipple()

enum { SECOND_JUMP_DELAY = 20 };

#define DEPTH FX32(12)                      // where it swims

const s16 CheepskipperChild::jumpRotationsY[2] = { 0x3000, -0x3000 };
const fx32 CheepskipperChild::swimVelocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 CheepskipperChild::swimAccelerations[3] = { FX32(0.0625), FX32(0.125), FX32(0.25) };
const s32 CheepskipperChild::turnSteps[3] = { 0x400, 0x800, 0xC00 };
const CollisionMgr::PointSensor CheepskipperChild::bottomSensor(CollisionMgr::SENSOR_POINT, 0, FX32(-16));
const fx32 CheepskipperChild::diveAccelerations[3] = { FX32(-0.25), FX32(-0.375), FX32(-0.5) };
const CheepskipperChild::JumpVelocity CheepskipperChild::bossJumpVelocities[4] = {
    { FX32(6), FX32(2) }, { FX32(6.25), FX32(1.75) }, { FX32(6.125), FX32(1.875) }, { FX32(5.875), FX32(1.75) }
};
const CheepskipperChild::JumpVelocity CheepskipperChild::jumpVelocities[4] = {
    { FX32(7), FX32(2) }, { FX32(5.25), FX32(1.75) }, { FX32(5.125), FX32(1.875) }, { FX32(4.875), FX32(1.75) }
};
const fx32 CheepskipperChild::bossSwimVelocitiesX[3][2] = {
    { FX32(2), FX32(-2) }, { FX32(3), FX32(-3) }, { FX32(4), FX32(-4) }
};
const AcConfig CheepskipperChild::acConfig = {
    { 0, 0, FX32(4), FX32(4) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS, 0, damagePlayerCallback
};

const ActorProfile CheepskipperChild::profile = {
    CheepskipperChild::construct, 0x88, 0x9A, CheepskipperChild::loadResources
};

inline Cheepskipper* CheepskipperChild::getBoss() const
{
    return bossGUID != 0 ? (Cheepskipper*)ProcessManager::getObjectByID(bossGUID) : NULL;
}

inline fx32 CheepskipperChild::getSurface() const
{
    return Stage::liquidPosition[Game::localPlayerID];
}

inline fx16 CheepskipperChild::getSwimAngle() const
{
    return Math::atan2(-velocity.y, velocity.x * unitDirection[direction]);
}

inline void CheepskipperChild::splash()
{
    Vec3 place(position.x, getSurface(), position.z);
    Particle::Handler::createWaterParticles(place);
    SND::playSFX(SFX_WATER_SPLASH, &position);
    Liquid::addRipple(position.x, RIPPLE_WEAK);
}

s32 CheepskipperChild::onRender()
{
    Vec3 place(position);
    Vec3s angles(rotation);
    wrapPosition(place, &angles, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angles.x, angles.y, angles.z);
    applyFireballWiggle();
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

s32 CheepskipperChild::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    number = settings & SETTING_NUMBER_MASK;
    hasBoss = settings >> SETTING_HAS_BOSS_SHIFT & 1;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    unk4C5 = 0;
    jumpPhase = 0;
    bossStage = 0;
    if (hasBoss == true)
        velocity.x = bossSwimVelocitiesX[bossStage][direction];
    else
        velocity.x = swimVelocitiesX[direction];
    targetVelocity.x = velocity.x;
    bossGUID = 0;
    viewLeft = Stage::cameraX[0];
#ifdef NSMB_PC
    viewLeft += PC_viewSide(0);
#endif
    viewRight = viewLeft + FX32(256);
    model.init(ANIMATION_CHEEP_SWIM, FrameCtrl::LOOPING, FX32(0.5), 0);
    switchState(&CheepskipperChild::swimState, 0);
    return 1;
}

bool CheepskipperChild::updateMain()
{
    updateState(0);
    if (!hasBoss)
        destroyInactive(0);
    return true;
}

bool CheepskipperChild::updateState(s32 arg)
{
    return (this->*updateFunction)(arg);
}

bool CheepskipperChild::goneState(s32)
{
    if (updateStep == 0) {
        Cheepskipper* boss = getBoss();
        if (boss != NULL)
            boss->onChildGone(number);
        destroy(permanentDestroy);
    }
    return true;
}

bool CheepskipperChild::defeatedState(s32 kind)
{
    if (updateStep == 0) {
        defeatKind = kind;
        if (kind != DEFEAT_MEGA) {
            fx16 angle = rotation.y;
            StageEntity::onEntityHit();
            rotation.y = angle;
            updateStateID = UPDATE_MAIN;
            velocity.y >>= 1;
            rotation.y = rotation.y >= 0 ? 0x4000 : -0x4000;
            velocity.x = 0;
            activeCollider.unlink();
        }
        Cheepskipper* boss = getBoss();
        if (boss != NULL)
            boss->endJump(number);
        jumpPhase = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (defeatKind == DEFEAT_MEGA)
            updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        if (defeatKind != DEFEAT_STOMPED) {
            rotation.x += 0x1000;
        } else {                            // it turns over
            if ((u16)rotation.z != 0x8000)
                rotation.z += 0x1000;
            if (rotation.x < 0) {
                rotation.x += 0x1000;
                if (rotation.x >= 0)
                    rotation.x = 0;
            } else if (rotation.x > 0) {
                rotation.x -= 0x1000;
                if (rotation.x <= 0)
                    rotation.x = 0;
            }
        }
        if (position.y + FX32(8) < getSurface() && jumpPhase == 0) {
            splash();
            jumpPhase = 1;
        }
        if (position.y < getSurface() - FX32(96))
            switchState(&CheepskipperChild::goneState, 0);
    }
    return true;
}

bool CheepskipperChild::jumpState(s32)
{
    getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        const JumpVelocity& jump = bossJumpVelocities[Net::getRandom() & 3];
        swimVelocityX = velocity.x;
        rotation.y = jumpRotationsY[direction];
        if (hasBoss == true) {
            velocity.y = jump.y;
            targetVelV = -velocity.y;
            Vec2 distance;
            getClosestPlayer(&distance.x, &distance.y);
            bool near;
            if (direction == RIGHT)
                near = distance.x >= -32 && distance.x <= 48;
            else
                near = distance.x <= 32 && distance.x >= -48;
            if (near && (Net::getRandom() & 1) == 1) {
                velocity.x = unitDirection[direction] * FX32(1.5);
                velocity.y += FX32(1);
                targetVelV = -velocity.y;
            } else {
                velocity.x = unitDirection[direction] * jump.x;
            }
        } else {
            velocity.y = jumpVelocities[0].y;
            targetVelV = -velocity.y;
        }
        accelV = FX32(-0.1875);
        updateStep++;
    } else if (updateStep == -1) {
        if (!hasBoss)
            velocity.x = swimVelocityX;
        targetVelV = 0;
        accelV = 0;
    } else {
        applyVelocity();
        updateVerticalVelocityClamped();
        fx16 angle = getSwimAngle();
        if (hasBoss == true) {
            rotation.x = angle;
            Math::lerp(rotation.x, angle, 64, 0x1000);
        } else {
            Math::lerp(rotation.x, angle, 12, 0x5000);
        }
        if (velocity.y < 0) {
            if (jumpPhase != 0 && position.y - FX32(32) < getSurface() && hasBoss == true) {
                Cheepskipper* boss = getBoss();
                if (boss != NULL) {
                    boss->endJump(number);
                    jumpPhase = 0;
                }
            }
            if (position.y + DEPTH < getSurface()) {
                splash();
                velocity.x = bossSwimVelocitiesX[bossStage][direction];
                velocity.y = FX32(-1.5);
                switchState(&CheepskipperChild::swimState, 0);
                return true;
            }
        }
        model.update();
    }
    return true;
}

bool CheepskipperChild::diveState(s32)
{
    getClosestPlayer(NULL, NULL);
    if (updateStep == 0) {
        if (hasBoss == true) {
            Cheepskipper* boss = getBoss();
            if (boss != NULL)
                bossStage = boss->damage / Cheepskipper::DAMAGE_STAGE;
            accelV = diveAccelerations[bossStage];
        } else {
            accelV = FX32(-0.375);
            fx32 cameraSpeed = MATH_ABS(Stage::cameraSpeed[0].x);
            fx32 fast = jumpPhase == 1 ? FX32(1.5) : FX32(2.5);
            fx32 speed = cameraSpeed < fast ? FX32(1) : FX32(0.5);
            velocity.x = speed * unitDirection[direction];
            targetVelocity.x = velocity.x;
        }
        targetVelV = FX32(-2);
        updateStep++;
    } else if (updateStep != -1) {
        updateVerticalVelocityClamped();
        applyMovement();
        if (position.y + DEPTH > getSurface()) {
            splash();
            switchState(&CheepskipperChild::jumpState, 0);
            return true;
        }
        if (velocity.y == targetVelV)
            targetVelV = FX32(4.875);
        fx16 angle = getSwimAngle();
        rotation.x = angle;
        Math::lerp(rotation.x, angle, 16, 0x1000);
        model.update();
    }
    return true;
}

bool CheepskipperChild::swimState(s32)
{
    if (updateStep == 0) {
        accelH = swimAccelerations[bossStage];
        if (hasBoss != true) {
            velocity.x = swimVelocitiesX[direction];
            if (jumpPhase != 0)
                velocity.x <<= 1;
            targetVelocity.x = velocity.x;
        }
        rotation.y = directionalRotationY[direction];
        updateStep++;
        return true;
    }
    if (updateStep == -1)
        return true;
    updateHorizontalVelocity();
    applyMovement();
    fx32 surface = getSurface();
    if (position.y + DEPTH < surface) {
        velocity.y += FX32(0.125);
        if (velocity.y > FX32(0.25))
            velocity.y = FX32(0.25);
    } else {
        position.y = surface - DEPTH;
        velocity.y = 0;
    }
    if (hasBoss == true) {
        if (targetVelocity.x == velocity.x) {
            fx32 left = Stage::cameraX[0];
#ifdef NSMB_PC
            fx32 width = Stage::cameraWidth[0];
            if (PC_viewSide(0) != 0) {
                left = viewLeft;
                width = FX32(256);
            }
            if ((velocity.x > 0 && left + width - FX32(48) < position.x)
#else
            if ((velocity.x > 0 && left + Stage::cameraWidth[0] - FX32(48) < position.x)
#endif
                || (velocity.x < 0 && left + FX32(48) > position.x))
                targetVelocity.x = -targetVelocity.x;
        }
        direction = getDirectionOf(velocity.x);
        if (targetVelocity.x > 0 && velocity.x > FX32(-0.125)) {
            rotation.y += turnSteps[bossStage];
            if (rotation.y > directionalRotationY[RIGHT])
                rotation.y = directionalRotationY[RIGHT];
        } else if (targetVelocity.x < 0 && velocity.x < FX32(0.125)) {
            rotation.y -= turnSteps[bossStage];
            if (rotation.y < directionalRotationY[LEFT])
                rotation.y = directionalRotationY[LEFT];
        }
    }
    if (MATH_ABS(velocity.x) > FX32(0.375)) {
        fx16 angle = getSwimAngle();
        rotation.x = angle;
        Math::lerp(rotation.x, angle, 64, 0x800);
    }
    if (hasBoss == true) {
        model.update();
        if (rotation.y == directionalRotationY[direction] && jumpPhase == 0) {
            Vec2 distance;                  // the game looks whether it is 32 to 128 pixels, and does the same anyway
            getClosestPlayer(&distance.x, &distance.y);
            bool waits = true;
            if (bossGUID != 0) {
                Cheepskipper* boss = (Cheepskipper*)ProcessManager::getObjectByID(bossGUID);
                if (boss != NULL)
                    waits = boss->waitsForTurn(number);
            } else {
                waits = false;
            }
            if (!waits) {
                jumpPhase = 1;
                switchState(&CheepskipperChild::diveState, 0);
            }
        }
        return true;
    }
    if (jumpPhase == 0) {
        fx32 distance = MATH_ABS(Stage::cameraSpeed[0].x) < FX32(2.5) ? FX32(-16) : FX32(48);
        bool near;                          // the picture's side it comes from
        if (direction != RIGHT)
#ifdef NSMB_PC
            near = position.x - (Stage::cameraX[0] + PC_playerViewWidth(0)) <= distance;
#else
            near = position.x - (Stage::cameraX[0] + FX32(256)) <= distance;
#endif
        else
            near = Stage::cameraX[0] - position.x <= distance;
        if (near) {
            jumpPhase = 1;
            switchState(&CheepskipperChild::diveState, 0);
        }
    } else {
        jumpPhase++;
        if (jumpPhase == SECOND_JUMP_DELAY)
            switchState(&CheepskipperChild::diveState, 0);
    }
    model.update();
    return true;
}

bool CheepskipperChild::switchState(StateFunction function, s32 arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    if (isSet(updateFunction)) {
        updateStep = 0;
        (this->*updateFunction)(arg);
    }
    return true;
}

void CheepskipperChild::onMegaHit()
{
    switchState(&CheepskipperChild::defeatedState, DEFEAT_MEGA);
    StageEntity::onMegaHit();
    updateStateID = UPDATE_MAIN;
}

void CheepskipperChild::onGroundPound()
{
    Player& player = *Game::getPlayer(linkedPlayerID);
    Vec3 center = Vec3::add(position, centerOffset);
    activeCollider.unlink();
    getScorePointsRegular(player.cycleStandardScoreCombo(), 0, FX32(24), linkedPlayerID);
    Vec3 place(collisionSelfPos.x, collisionSelfPos.y, FX32(512));
    Particle::Handler::createParticle(0xBA, place);
    Particle::Handler::createParticle(0xBB, place);
    Particle::Handler::createParticle(0xBC, place);
    SND::playSFX(SFX_HIT, &center);
    updateStateID = UPDATE_MAIN;
    switchState(&CheepskipperChild::defeatedState, DEFEAT_HIT);
}

void CheepskipperChild::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    updateStateID = UPDATE_MAIN;
    switchState(&CheepskipperChild::defeatedState, DEFEAT_HIT);
}

void CheepskipperChild::onFireballHit()
{
    StageEntity::onFireballHit();
    updateStateID = UPDATE_MAIN;
    switchState(&CheepskipperChild::defeatedState, DEFEAT_HIT);
}

void CheepskipperChild::onStomped()
{
    direction = collisionDirection;
    activeCollider.unlink();
    fx16 angle = rotation.y;
    targetVelocity.y = FX32(-4);
    getScorePointsRegular(1, 0, FX32(24), 0);
    defeat(directionalDefeatedHVelocity[direction], FX32(3), FX32(-0.1875), 0);
    rotation.y = angle;
}

void CheepskipperChild::damagePlayer(ActiveCollider& self, Player& player)
{
    PlayerStompType stomp = STOMP_NONE;
    if (player.getShellState() == SHELL_IDLE)
        return;
    if (isInState(&CheepskipperChild::jumpState))
        stomp = updatePlayerStomp(self, FX32(0.28125), true, true);
    if (stomp == STOMP_NORMAL) {
        onStomped();
        updateStateID = UPDATE_MAIN;
        switchState(&CheepskipperChild::defeatedState, DEFEAT_STOMPED);
    } else if (stomp == STOMP_MINI) {
        player.doJump(FX32(3.28125), 0, false, true, 0);
        if (velocity.y > 0)
            velocity.y = 0;
    } else {
        player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT);
    }
}

bool CheepskipperChild::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_CHEEP_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_CHEEP_ANIMATION), 0, 0, 0);
}

bool CheepskipperChild::loadResources()
{
    FS::Cache::loadFile(FILE_CHEEP_MODEL, false);
    FS::Cache::loadFile(FILE_CHEEP_ANIMATION, false);
    return true;
}

Object* CheepskipperChild::construct()
{
    return new CheepskipperChild;
}
