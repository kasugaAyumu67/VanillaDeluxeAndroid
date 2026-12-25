// ov054
#include "Actors/HammerBro.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Projectile.hpp"
#include "Game/Stage.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"
#include "System/Save.hpp"

enum {
    FILE_ANIMATION = 0x513,
    FILE_MODEL = 0x514,
    FILE_HAMMER_MODEL = 0x527
};

enum { SFX_THROW_HAMMER = 0x135 };

enum { ARM_NODE = 2 };                      // of the model

enum LeftItem {                             // of StageEntity::droppedItems
    LEAVES_ONE_UP = 3,
    LEAVES_FLOWER,
    LEAVES_MINI_MUSHROOM,
    LEAVES_BLUE_SHELL,
    LEAVES_MEGA_MUSHROOM
};

#define WALK_VELOCITY FX32(0.1875)
#define DEFEATED_GRAVITY FX32(-0.1875)
#define STOMP_JUMP_VELOCITY FX32(0.28125)
#define SMALL_WRAP_X (FX32(256) - 1)        // Game::wrapX of a stage that is one screen wide

const u16 HammerBro::paletteOffsets[2] = { 0, 0 };
const s16 HammerBro::hammerRotationsY[2] = { 0, -0x8000 };
const u16 HammerBro::passTimes[JUMP_COUNT] = { 40, 32, 0 };
const fx32 HammerBro::hammerOffsetsX[2] = { FX32(-4), FX32(-4) };
const fx32 HammerBro::hammerOffsetsZ[2] = { FX32(16), 0 };
const fx32 HammerBro::jumpVelocities[JUMP_COUNT] = { FX32(3), FX32(6), FX32(6) };
const CollisionMgr::PointSensor HammerBro::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor HammerBro::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(28));
const CollisionMgr::PointSensor HammerBro::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const AcConfig HammerBro::acConfig = {
    { 0, FX32(14), FX32(8), FX32(14) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};

const HammerBro::StateFunction HammerBro::mainFunction = &HammerBro::mainState;

const ActorProfile HammerBro::profile = { HammerBro::construct, 0x45, 0x51, HammerBro::loadResources };

u16 HammerBro::paletteBase;

void HammerBro::postRender3D()
{
    model.getNodePosition(ARM_NODE, handPosition);
    hammerPosition = handPosition;
    if (getHeldHammer() == NO_HAMMER)
        return;
    hammerPosition.x += hammerOffsetsX[direction];
    hammerPosition.y += FX32(16);
    hammerPosition.z += hammerOffsetsZ[direction];
    Vec3s angles = hammerRotation;
    MTX::setTranslation(Game::modelMatrix, hammerPosition.x, hammerPosition.y, hammerPosition.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::rotateZ(Game::modelMatrix, angles.z);
    hammer.drawAt(Game::modelMatrix, &scale);
}

void HammerBro::preRender3D()
{
    model.getMaterialData(0)->texPlttBase = paletteBase + paletteOffsets[palette];
}

bool HammerBro::updateMain()
{
    countDown(jumpTimer);
    countDown(passTimer);
    countDown(throwTimer);
    updateHammerTimers();
    updateState();
    updateArm();
    destroyInactive(0);
    return true;
}

s32 HammerBro::onCreate()
{
    leavesMegaMushroom = settings & SETTING_MEGA_MUSHROOM;
    staysOnLevel = settings >> SETTING_STAYS_SHIFT & 0xF;
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    upperY = position.y + FX32(16);
    lowerY = position.y - FX32(16);
    facePlayer();
    rotation.y = directionalRotationY[direction];
    hammerRotation.x = 0;
    hammerRotation.y = 0;
    hammerRotation.z = 0;
    turning = false;
    armAngle = 0;
    armSwing = 0;
    armMoves = false;
    armStep = ARM_STILL;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.link();
    activeSize.x = 16;
    activeSize.y = 40;
    viewOffset.x = 0;
    viewOffset.y = 14;
    renderSize.x = 16;
    renderSize.y = 40;
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(14);
    renderOffset.x = 0;
    renderOffset.y = FX32(-1);
    alpha = 255;
    fogFlag = false;
    unk49C = 255;
    palette = 0;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    scoreType = SCORE_ENHANCED;
    jumpTimer = 120;
    switchState(mainFunction);
    return 1;
}

bool HammerBro::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return hammer.create(FS::Cache::getFile(FILE_HAMMER_MODEL), 0, 0);
}

void HammerBro::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

// Turns its arm, before the node's matrix is made.
void HammerBro::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != ARM_NODE)               // the command's node
        return;
    HammerBro* bro = (HammerBro*)rs->pRenderObj->ptrUser;
    if (bro == NULL || !bro->armMoves)
        return;
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationY(Game::modelMatrix, bro->armAngle);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void HammerBro::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool HammerBro::mainState()
{
    if (updateStep == 0) {
        model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
        updateStep++;
        unk5BC = 0;
        throwStep = THROW_PAUSE;
        throwTimer = 0;
    } else if (updateStep != -1) {
        u8 lastDirection = direction;
        facePlayer();
        if (lastDirection != direction)
            turning = true;

        walkTimer++;
        velocity.x = walkTimer & 0x40 ? WALK_VELOCITY : -WALK_VELOCITY;
        updateVerticalVelocity();
        applyMovement();
        if (passTimer == 0) {
            if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
                velocity.y = 0;
                if (jumpTimer == 0) {
                    jumpTimer = (getRandom() >> 16 & 0x3E) + 192;
                    u32 jump = JUMP_DOWN;
                    if (staysOnLevel)
                        jump = JUMP_ON_SPOT;
                    else if (position.y < lowerY || position.y <= upperY)
                        jump = JUMP_UP;
                    velocity.y = jumpVelocities[jump];
                    passTimer = passTimes[jump];
                }
            }
            collisionMgr.updateSideSensors(NULL, CollisionMgr::SENSOR_POINT);
            if (checkLavaCollision(position))
                onFatalDamage();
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
                grabHammer(16);
                throwStep = THROW_AIM;
            }
        } else if (throwStep == THROW_AIM) {
            throwTimer = 12;
        } else if (throwStep == THROW_DONE) {
            if (throwTimer == 0) {
                hammersLeft--;
                if (hammersLeft == 0) {
                    throwStep = THROW_PAUSE;
                    throwTimer = 128;
                } else {
                    throwStep = THROW_GRAB;
                    throwTimer = 16;
                }
            }
        }

        hammerRotation.y = hammerRotationsY[direction];
        if (throwHammer() != NO_HAMMER) {
            Vec3 place = hammerPosition;
            Vec3 size(FX32(1), FX32(1), FX32(1));
            Projectiles::spawn(Projectile::HAMMER, place, 0, (s32)(direction | 0x10), &size, NULL);
            throwStep = THROW_DONE;
            SND::playSFX(SFX_THROW_HAMMER, &position);
        }
        updateRotation();
        model.update();
    }
    return true;
}

void HammerBro::updateRotation()
{
    if (turning && rotateToTarget((s16*)directionalRotationY, (s16*)directionalRotationYVelocity))
        turning = false;
}

void HammerBro::facePlayer()
{
    direction = getHorizontalDirectionToPlayer(position);
    if (!Stage::hasSetting(STAGE_WRAP_AROUND))
        return;
    if (Game::wrapX != SMALL_WRAP_X)
        return;
    Player* player = getClosestPlayer(NULL, NULL);
    direction = RIGHT;
    if (position.x >= (player->position.x & SMALL_WRAP_X))
        direction = LEFT;
}

void HammerBro::updateArm()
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

s32 HammerBro::getHeldHammer() const
{
    for (s32 i = 0; i < HAMMER_COUNT; i++) {
        if (hammerTimers[i] != 0)
            return i;
    }
    return NO_HAMMER;
}

s32 HammerBro::throwHammer()
{
    for (s32 i = 0; i < HAMMER_COUNT; i++) {
        if (hammerTimers[i] == 1) {
            if (turning) {
                hammerTimers[i]++;
                return NO_HAMMER;
            }
            hammerTimers[i] = 0;
            if (getHeldHammer() == NO_HAMMER)
                armStep = ARM_FORWARD;
            return i;
        }
    }
    return NO_HAMMER;
}

void HammerBro::updateHammerTimers()
{
    for (u8 i = 0; i < HAMMER_COUNT; i++)
        countDown(hammerTimers[i]);
}

void HammerBro::grabHammer(u16 time)
{
    if (getHeldHammer() == NO_HAMMER) {
        armMoves = true;
        armAngle = 0x2000;
        armSwing = 0x2000;
    }
    for (u8 i = 0; i < HAMMER_COUNT; i++) {
        if (hammerTimers[i] == 0) {
            hammerTimers[i] = time;
            return;
        }
    }
}

void HammerBro::leaveItem()
{
    u32 chance = Net::getRandomBelow(10);
    u32 item;
    if (!leavesMegaMushroom) {
        if (chance <= 2)
            item = LEAVES_FLOWER;
        else if (chance <= 5)
            item = LEAVES_MINI_MUSHROOM;
        else if (chance <= 8)
            item = LEAVES_BLUE_SHELL;
        else
            item = LEAVES_ONE_UP;
    } else {
        if (chance <= 1)
            item = LEAVES_FLOWER;
        else if (chance <= 3)
            item = LEAVES_MINI_MUSHROOM;
        else if (chance <= 5)
            item = LEAVES_BLUE_SHELL;
        else
            item = LEAVES_MEGA_MUSHROOM;
    }
    Vec3 place(position.x, position.y + FX32(16), 0);
    dropItem(place, item, Game::getLocalPlayer()->linkedPlayerID, 0x1000000, true, false);
    Save::disableCurrentWorldmapActor(MainSave::WorldmapActor::HAMMER_BRO);
}

void HammerBro::onMegaGroundPound()
{
    activeCollider.unlink();
    defeat(0, FX32(2), DEFEATED_GRAVITY, 0);
    leaveItem();
}

void HammerBro::onBlockHit()
{
    StageEntity::onBlockHit();
    leaveItem();
}

void HammerBro::onBlueShellHit()
{
    StageEntity::onBlueShellHit();
    leaveItem();
}

void HammerBro::onEntityHit()
{
    StageEntity::onEntityHit();
    leaveItem();
}

void HammerBro::onStarmanHit()
{
    StageEntity::onStarmanHit();
    leaveItem();
}

void HammerBro::onSlidingHit()
{
    StageEntity::onSlidingHit();
    leaveItem();
}

void HammerBro::onFireballHit()
{
    direction = collisionDirection;
    activeCollider.unlink();
    scoreHit();
    SND::playSFX(SFX_HIT, &position);
    targetVelocity.y = FX32(-4);
    knockOff(FX32(3), DEFEATED_GRAVITY);
    leaveItem();
}

void HammerBro::onGroundPound()
{
    StageEntity::onGroundPound();
    leaveItem();
}

void HammerBro::onMegaHit()
{
    StageEntity::onMegaHit();
    leaveItem();
}

void HammerBro::onStomped()
{
    leaveItem();
    activeCollider.unlink();
}

void HammerBro::damagePlayer(ActiveCollider& self, Player& player)
{
    if (updateStateID == UPDATE_DEFEATED)
        return;
    PlayerStompType stomp = updatePlayerStomp(self, STOMP_JUMP_VELOCITY, true, false);
    if (stomp != STOMP_NONE) {
        if (stomp == STOMP_MINI)
            return;
        defeat(0, 0, DEFEATED_GRAVITY, 1);
        setStompCollision(player);
        linkedPlayerID = player.linkedPlayerID;
        return;
    }
    if (player.getShellState() == SHELL_IDLE)
        return;
    if (!player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT))
        return;
    direction = isInFrontOfTarget(player);
    rotation.y = directionalRotationY[direction];
}

void HammerBro::entityCollision(ActiveCollider&, StageActor&)
{
}

bool HammerBro::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    return (this->**updateFunction)();
}

bool HammerBro::switchState(const StateFunction& function)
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

bool HammerBro::loadResources()
{
    void* file = FS::Cache::loadFile(FILE_MODEL, false);
    if (file != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(file), 0);
        paletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_HAMMER_MODEL, false);
    return true;
}

Object* HammerBro::construct()
{
    return new HammerBro;
}
