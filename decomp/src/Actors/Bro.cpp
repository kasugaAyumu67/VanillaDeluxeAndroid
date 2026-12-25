// ov056
#include "Actors/Bro.hpp"
#include "Actors/Timer.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

enum {
    FILE_BOOMERANG_MODEL = 0x4DB,
    FILE_ANIMATION = 0x513,
    FILE_MODEL = 0x514,
    FILE_HAMMER_MODEL = 0x527
};

enum {
    OBJECT_HAMMER_BRO = 0x44,
    OBJECT_FIRE_BRO = 0x58,
    OBJECT_BOOMERANG_BRO = 0x59
};

enum { SFX_THROW_HAMMER = 0x135 };

enum { ARM_NODE = 2 };                      // of the model

#define WALK_VELOCITY FX32(0.1875)
#define BOOMERANG_BRO_VELOCITY FX32(0.5)
#define BOOMERANG_BRO_JUMP_VELOCITY FX32(3)
#define FIRE_BRO_JUMP_VELOCITY FX32(3.5)
#define FIRE_BRO_HOP_VELOCITY FX32(2.5)
#define BOOMERANG_CENTER_Y FX32(8)          // it turns around this
#define DEFEATED_GRAVITY FX32(-0.1875)
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define SCREEN_HEIGHT_MASK (FX32(256) - 1)  // how far down in its part of the stage

const s16 Bro::boomerangRotationsZ[2] = { 0x2000, -0x2000 };
const u16 Bro::passTimes[JUMP_COUNT] = { 40, 32 };
const s16 Bro::hammerRotationsY[2] = { 0, -0x8000 };
const u16 Bro::paletteOffsets[KIND_COUNT] = { 0, 2, 4 };
const fx32 Bro::hammerOffsetsX[2] = { FX32(-4), FX32(-4) };
const fx32 Bro::hammerOffsetsZ[2] = { FX32(16), 0 };
const fx32 Bro::jumpVelocities[JUMP_COUNT] = { FX32(3), FX32(6) };
const CollisionMgr::PointSensor Bro::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Bro::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const AcConfig Bro::acConfig = {
    { 0, FX32(14), FX32(8), FX32(14) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const Bro::StateFunction Bro::hammerFunction = &Bro::hammerState;
const Bro::StateFunction Bro::boomerangFunction = &Bro::boomerangState;
const Bro::StateFunction Bro::fireFunction = &Bro::fireState;

const ActorProfile Bro::profile = { Bro::construct, OBJECT_HAMMER_BRO, 0x50, Bro::loadResources };
const ActorProfile FireBro::profile = { FireBro::construct, OBJECT_FIRE_BRO, 0x6F, Bro::loadResources };
const ActorProfile BoomerangBro::profile = { BoomerangBro::construct, OBJECT_BOOMERANG_BRO, 0x70, Bro::loadResources };

u16 Bro::paletteBase;

void Bro::postRender3D()
{
    model.getNodePosition(ARM_NODE, handPosition);
    weaponPosition = handPosition;
    if (kind == HAMMER_BRO) {
        if (getHeldWeapon() == NO_WEAPON)
            return;
        weaponPosition.x += hammerOffsetsX[direction];
        weaponPosition.y += FX32(16);
        weaponPosition.z += hammerOffsetsZ[direction];
        Vec3s angles = weaponRotation;
        MTX::setTranslation(Game::modelMatrix, weaponPosition.x, weaponPosition.y, weaponPosition.z);
        MTX::rotateY(Game::modelMatrix, angles.y);
        MTX::rotateX(Game::modelMatrix, angles.x);
        MTX::rotateZ(Game::modelMatrix, angles.z);
        weapon.drawAt(Game::modelMatrix, &scale);
    } else if (kind == BOOMERANG_BRO) {
        if (getHeldWeapon() == NO_WEAPON)
            return;
        Vec3s angles = weaponRotation;
        MTX::setTranslation(Game::modelMatrix, weaponPosition.x, weaponPosition.y, weaponPosition.z);
        MTX::rotateY(Game::modelMatrix, angles.y);
        MTX::rotateX(Game::modelMatrix, angles.x);
        MTX::translate(Game::modelMatrix, 0, BOOMERANG_CENTER_Y, 0);
        MTX::rotateZ(Game::modelMatrix, angles.z);
        MTX::translate(Game::modelMatrix, 0, -BOOMERANG_CENTER_Y, 0);
        weapon.drawAt(Game::modelMatrix, &scale);
    }
}

void Bro::preRender3D()
{
    model.getMaterialData(0)->texPlttBase = paletteBase + paletteOffsets[palette];
#ifdef NSMB_PC
    PC_modelVariant = palette;
#endif
}

bool Bro::updateMain()
{
    countDown(passTimer);
    countDown(jumpTimer);
    countDown(throwTimer);
    updateWeaponTimers();
    updateState();
    updateArm();
    destroyInactive(0);
    return true;
}

s32 Bro::onCreate()
{
    if (id == OBJECT_HAMMER_BRO)
        kind = HAMMER_BRO;
    else if (id == OBJECT_FIRE_BRO)
        kind = FIRE_BRO;
    else
        kind = BOOMERANG_BRO;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    weaponRotation.x = 0;
    weaponRotation.y = 0;
    weaponRotation.z = 0;
    turning = false;
    armAngle = 0;
    armSwing = 0;
    armMoves = false;
    armStep = ARM_STILL;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(14);
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    activeSize.x = 16;
    activeSize.y = 40;
    viewOffset.x = 0;
    viewOffset.y = 14;
    renderSize.x = 16;
    renderSize.y = 40;
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    palette = kind;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    scoreType = SCORE_ENHANCED;
    if (kind == HAMMER_BRO) {
        switchState(hammerFunction);
    } else if (kind == FIRE_BRO) {
        switchState(fireFunction);
    } else {
        weaponRotation.x = 0;
        weaponRotation.y = 0x4000;
        weaponRotation.z = boomerangRotationsZ[direction];
        switchState(boomerangFunction);
    }
    return 1;
}

bool Bro::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    if (kind == BOOMERANG_BRO && !weapon.create(FS::Cache::getFile(FILE_BOOMERANG_MODEL), 0, 0))
        return false;
    if (kind == HAMMER_BRO && !weapon.create(FS::Cache::getFile(FILE_HAMMER_MODEL), 0, 0))
        return false;
    return true;
}

void Bro::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

// Turns its arm, before the node's matrix is made.
void Bro::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != ARM_NODE)               // the command's node
        return;
    Bro* bro = (Bro*)rs->pRenderObj->ptrUser;
    if (bro == NULL || !bro->armMoves)
        return;
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationY(Game::modelMatrix, bro->armAngle);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void Bro::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

inline void Bro::facePlayer()
{
    u8 lastDirection = direction;
    direction = getHorizontalDirectionToPlayer(position);
    if (lastDirection != direction)
        turning = true;
}

// The Hammer Bro's and the Fire Bro's steps.
inline void Bro::walkBackAndForth()
{
    walkTimer++;
    velocity.x = walkTimer & 0x40 ? WALK_VELOCITY : -WALK_VELOCITY;
    updateVerticalVelocity();
    applyMovement();
}

bool Bro::boomerangState()
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
        walkStep = getRandom() >> 16 & 3;
        actionTimer = 0;
        frame = 0;
        updateStep++;
    } else if (updateStep != -1) {
        frame++;
        if ((frame & 0xF) == 0)
            facePlayer();
        updateVerticalVelocity();
        applyMovement();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
            velocity.y = 0;
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);

        if (walkStep == WALK_RIGHT)
            walk(BOOMERANG_BRO_VELOCITY);
        else if (walkStep == WALK_LEFT)
            walk(-BOOMERANG_BRO_VELOCITY);
        else
            stand();
        walkStep &= 3;

        if (throwWeapon() != NO_WEAPON) {
            Vec3 place = weaponPosition;
            Vec3 size(FX32(1), FX32(1), FX32(1));
            Projectiles::spawn(Projectile::BOOMERANG, place, 0, direction, &size);
        }
        weaponRotation.z = boomerangRotationsZ[direction];
        updateRotation();
        model.update();
    }
    return true;
}

void Bro::walk(fx32 velocityX)
{
    velocity.x = velocityX;
    if (frame == 0 && getRandom() >> 16 & 0x80)
        velocity.y = BOOMERANG_BRO_JUMP_VELOCITY;
    if (cooldownB == 0) {
        walkStep++;
        cooldownB = 16;
    }
    if ((actionTimer++ & 0xBF) == 0x1F && !turning)
        grabWeapon(16);
}

void Bro::stand()
{
    if (cooldownB == 0) {
        walkStep++;
        cooldownB = 64;
    }
    velocity.x = 0;
}

bool Bro::fireState()
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
        updateStep++;
        walkStep = WALK_STAND;
        hopping = false;
        frame = 144;
        actionTimer = getRandom() >> 16;
    } else if (updateStep != -1) {
        bool onGround = false;
        facePlayer();
        walkBackAndForth();
        if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
            velocity.y = 0;
            onGround = true;
        }
        collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);

        frame++;
        if (frame >= 160) {
            frame = 0;
            cooldownA = getRandom() >> 16 & 0x80 ? 80 : 48;
            velocity.x = 0;
        }
        if (cooldownA == 32 && !(getRandom() >> 16 & 0x80) && onGround)
            velocity.y = FIRE_BRO_JUMP_VELOCITY;
        if (cooldownA == 31 && !turning)
            grabWeapon(8);

        if (cooldownA == 0 && !hopping) {
            actionTimer++;
            if ((actionTimer & 0x1F) == 0 && getRandom() >> 16 & 1 && onGround) {
                hopping++;
                velocity.y = FIRE_BRO_HOP_VELOCITY;
                velocity.x = 0;
            }
        } else if (onGround) {
            hopping = false;
        }

        if (throwWeapon() != NO_WEAPON) {
            Vec3 place = weaponPosition;
            Fireballs::spawnFireBroFireball(place, direction);
            SND::playSFX(SFX_THROW_FIREBALL, &position);
        }
        updateRotation();
        model.update();
    }
    return true;
}

bool Bro::hammerState()
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
        updateStep++;
        frame = 0;
        throwStep = THROW_PAUSE;
        throwTimer = 0;
    } else if (updateStep != -1) {
        facePlayer();
        walkBackAndForth();
        if (passTimer == 0) {
            if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
                velocity.y = 0;
                if (jumpTimer == 0) {
                    jumpTimer = (getRandom() >> 16 & 0x3E) + 192;
                    fx32 depth = -position.y & SCREEN_HEIGHT_MASK;
                    u8 jump;
                    if (depth < FX32(128))
                        jump = JUMP_DOWN;
                    else if (depth >= FX32(224))
                        jump = JUMP_UP;
                    else
                        jump = getRandom() >> 16 & 1;
                    velocity.y = jumpVelocities[jump];
                    passTimer = passTimes[jump];
                }
            }
            collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
        }

        if (throwStep == THROW_PAUSE) {
            if (throwTimer == 0) {
                hammersLeft = 1;
                if (Net::getRandomBelow(3) != 0)
                    hammersLeft = 3;
                throwStep = THROW_GRAB;
            }
        } else if (throwStep == THROW_GRAB) {
            if (throwTimer == 0 && !turning) {
                grabWeapon(16);
                throwStep = THROW_AIM;
            }
        } else if (throwStep == THROW_AIM) {
            throwTimer = 12;
        } else if (throwStep == THROW_DONE) {
            if (throwTimer == 0) {
                hammersLeft--;
                if (hammersLeft == 0) {
                    throwStep = THROW_PAUSE;
                    throwTimer = 80;
                } else {
                    throwStep = THROW_GRAB;
                    throwTimer = 16;
                }
            }
        }

        weaponRotation.y = hammerRotationsY[direction];
        if (throwWeapon() != NO_WEAPON) {
            Vec3 place = weaponPosition;
            Vec3 size(FX32(1), FX32(1), FX32(1));
            Projectiles::spawn(Projectile::HAMMER, place, 0, (s32)direction, &size, NULL);
            SND::playSFX(SFX_THROW_HAMMER, &position);
            throwStep = THROW_DONE;
        }
        updateRotation();
        model.update();
    }
    return true;
}

void Bro::updateRotation()
{
    if (turning && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
        turning = false;
}

void Bro::updateArm()
{
    if (armStep == ARM_FORWARD) {
        armSwing -= 0x1000;
        if (armSwing <= -0x8000) {
            armSwing = -0x8000;
            armStep = ARM_BACK;
        }
        armAngle = armSwing;
    } else if (armStep == ARM_BACK) {
        armSwing += 0x1000;
        if (armSwing >= -0x5000) {
            armSwing = -0x5000;
            armStep = ARM_STILL;
        }
        armAngle = armSwing;
    }
}

s32 Bro::getHeldWeapon() const
{
    for (s32 i = 0; i < WEAPON_COUNT; i++) {
        if (weaponTimers[i] != 0)
            return i;
    }
    return NO_WEAPON;
}

s32 Bro::throwWeapon()
{
    for (s32 i = 0; i < WEAPON_COUNT; i++) {
        if (weaponTimers[i] == 1) {
            if (turning) {
                weaponTimers[i]++;
                return NO_WEAPON;
            }
            weaponTimers[i] = 0;
            if (getHeldWeapon() == NO_WEAPON)
                armStep = ARM_FORWARD;
            return i;
        }
    }
    return NO_WEAPON;
}

void Bro::updateWeaponTimers()
{
    for (u8 i = 0; i < WEAPON_COUNT; i++)
        countDown(weaponTimers[i]);
}

void Bro::grabWeapon(u16 time)
{
    if (getHeldWeapon() == NO_WEAPON) {
        armMoves = true;
        armAngle = 0x2000;
        armSwing = 0x2000;
    }
    for (u8 i = 0; i < WEAPON_COUNT; i++) {
        if (weaponTimers[i] == 0) {
            weaponTimers[i] = time;
            weaponKinds[i] = kind;
            return;
        }
    }
}

void Bro::onStomped()
{
    activeCollider.unlink();
}

void Bro::damagePlayer(ActiveCollider& self, Player& player)
{
    if (updateStateID == UPDATE_DEFEATED)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_MINI)
            return;
        defeat(0, 0, DEFEATED_GRAVITY, 1);
        setStompCollision(player);
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    direction = isInFrontOfTarget(player);
    rotation.y = directionalRotationY[direction];
}

void Bro::entityCollision(ActiveCollider&, StageActor&)
{
}

bool Bro::updateState()
{
    if (updateFunction == NULL)
        switchState(hammerFunction);
    return (this->**updateFunction)();
}

bool Bro::switchState(const StateFunction& function)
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

bool Bro::loadResources()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
        paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_BOOMERANG_MODEL, false);
    FS::Cache::loadFile(FILE_HAMMER_MODEL, false);
    return true;
}

Object* BoomerangBro::construct()
{
    return new BoomerangBro;
}

Object* FireBro::construct()
{
    return new FireBro;
}

Object* Bro::construct()
{
    return new Bro;
}
