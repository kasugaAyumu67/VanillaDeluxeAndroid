// ov054
#include "Actors/Trampoline.hpp"
#include "Actors/Timer.hpp"
#include "Nitro/Fx.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_TRAMPOLINE_MODEL = 0x563 };
enum { SFX_TRAMPOLINE_JUMP = 0x172 };
enum { POINTS_200 = 1 };                    // of StageEntity::regularPoints

enum ModelNode { NODE_SPRING = 1, NODE_TOP };       // the second one is in the first

#define TRAMPOLINE_Z FX32(128)
#define HITBOX_HALF_WIDTH FX32(8)
#define HITBOX_HALF_HEIGHT FX32(12)
#define GRAVITY FX32(-0.125)
#define LIQUID_GRAVITY FX32(-0.1875)
#define CEILING_BOUNCE -0xD00
#define NORMAL_JUMP_VELOCITY FX32(2.8125)
#define STOMP_DEPTH FX32(10)                // how deep a player that lands on it can be
#define PRESSED_SCALE FX32(0.125)
#define PRESS_WAY (FX32(1) - PRESSED_SCALE)

enum { BOUNCES = 3 };                       // on the ground, after it was thrown
enum { CARRY_COOLDOWN = 4, RELEASE_COOLDOWN = 8 };

const Trampoline::StateFunction Trampoline::mainFunction = &Trampoline::mainState;
const Trampoline::StateFunction Trampoline::carriedFunction = &Trampoline::carriedState;

const u8 Trampoline::animationDurations[2] = { 17, 33 };
const fx32 Trampoline::jumpBoostVelocities[2] = { FX32(4.25), FX32(6.5) };
const fx32 Trampoline::jumpOffsets[2] = { FX32(4), FX32(8) };
const CollisionMgr::PointSensor Trampoline::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Trampoline::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(15));
const CollisionMgr::LineSensorH Trampoline::topSensorBig(CollisionMgr::SENSOR_LINE, FX32(-12), FX32(12), FX32(31));
const CollisionMgr::LineSensorV Trampoline::sideSensorBig(CollisionMgr::SENSOR_LINE, FX32(8), FX32(24), FX32(12));
const CollisionMgr::LineSensorV Trampoline::sideSensor(CollisionMgr::SENSOR_LINE, FX32(3), FX32(19), FX32(8));
const CollisionMgr::LineSensorH Trampoline::bottomSensorBig(CollisionMgr::SENSOR_LINE, FX32(-12), FX32(12), 0);
const AcConfig Trampoline::acConfig = {
    { 0, HITBOX_HALF_HEIGHT, HITBOX_HALF_WIDTH, HITBOX_HALF_HEIGHT }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS, 0, 0,
    Trampoline::activeCallback
};
const ActorProfile Trampoline::profile = { Trampoline::construct, 0xED, 0x32, Trampoline::loadResources };

bool Trampoline::updateCarried()
{
    StageEntity::updateCarried();
    rotation.y = 0;
    return true;
}

void Trampoline::postRender3D()
{
    model.getNodePosition(NODE_TOP, modelTopPosition);
}

void Trampoline::preRender3D()
{
}

bool Trampoline::updateMain()
{
    countDown(carryCooldown);
    countDown(playerReleaseCooldown[0]);
    countDown(playerReleaseCooldown[1]);
    updateState();
    destroyInactive(0);
    return true;
}

s32 Trampoline::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    forceRender = true;
    u32 bits = settings;
    biggerFlag = bits & SETTING_BIGGER;
    if (bits & SETTING_HALF_TILE_RIGHT)
        position.x += FX32(8);
    animScale = FX32(1);
    animScaleInv = animScale;
    if (!biggerFlag) {
        collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
        carryWeight = CARRY_LIGHT;
        releaseMode = RELEASE_DROP;
    } else {
        collisionMgr.init(this, &bottomSensorBig, &topSensorBig, &sideSensorBig, NULL);
        scale.x = FX32(2);
        scale.y = FX32(2);
        scale.z = FX32(2);
        carryWeight = CARRY_HEAVY;
        releaseMode = RELEASE_DROP_HEAVY;
    }
    collisionMgr.lastPosition.x = position.x;

    activeCollider.init(this, acConfig, 0);
    hitboxY = FX_Mul(scale.y, HITBOX_HALF_HEIGHT);
    hitboxHeight = FX_Mul(scale.y, HITBOX_HALF_HEIGHT);
    hitboxRect.x = 0;
    hitboxRect.y = hitboxY;
    hitboxRect.halfWidth = FX_Mul(scale.x, HITBOX_HALF_WIDTH);
    hitboxRect.halfHeight = hitboxHeight;
    applyHitbox();
    activeCollider.link();
    centerOffset.x = hitboxRect.x;
    centerOffset.y = hitboxRect.y;
    centerOffset.z = 0;

    contractTimer = 0;
    carryCooldown = 0;
    playerJumpBoost[0] = false;
    playerJumpBoost[1] = false;
    playerReleaseCooldown[0] = 0;
    playerReleaseCooldown[1] = 0;
    accelV = GRAVITY;
    alpha = 0xFF;
    fogFlag = false;
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    switchState(mainFunction);
    return 1;
}

bool Trampoline::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_TRAMPOLINE_MODEL), 0, 0);
}

void Trampoline::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

static inline void scaleNode(NNSG3dRS* rs, fx32 scale)
{
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE;
    rs->pJntAnmResult->scale.x = scale;
    rs->pJntAnmResult->scale.y = FX32(1);
    rs->pJntAnmResult->scale.z = FX32(1);
}

// After a command NODEDESC: the number of its node follows.
void Trampoline::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] == NODE_SPRING) {
        Trampoline* trampoline = (Trampoline*)rs->pRenderObj->ptrUser;
        if (trampoline != NULL)
            scaleNode(rs, trampoline->animScale);
    }
    // Its scale is undone for what is in it.
    if (rs->c[1] == NODE_TOP) {
        Trampoline* trampoline = (Trampoline*)rs->pRenderObj->ptrUser;
        if (trampoline != NULL)
            scaleNode(rs, trampoline->animScaleInv);
    }
}

void Trampoline::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

void Trampoline::thrownStop()
{
    position.z = TRAMPOLINE_Z;
    switchState(mainFunction);
    activeCollider.config.callback = activeCallback;
}

void Trampoline::thrown()
{
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
}

void Trampoline::released()
{
    if (linkedPlayerID == -1)
        return;
    Game::getPlayer(linkedPlayerID)->removeLinkedActor(*this);
    linkedPlayerID = -1;
    platformMgr.setPlatform(NULL);
    collisionMgr.collisionResult = CollisionMgr::NOTHING;
    properties &= ~PROPERTY_1;
    bounceCounter = 0;
}

void Trampoline::grabbed()
{
}

bool Trampoline::carriedState()
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

bool Trampoline::updateDropped()
{
    updateVerticalVelocity();
    applyMovement();
    updateBottomSensor();
    updateTopSensor();
    updateSideSensors();
    if (checkCrushed()) {
        getScorePointsRegular(POINTS_200, 0, FX32(24), linkedPlayerID);
        onFatalDamage();
    }
    if (collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        bounceCounter++;
        if (bounceCounter > BOUNCES) {
            bounceCounter = BOUNCES;
            velocity.x = 0;
            velocity.y = 0;
        } else {
            updateBounce(FX32(0.1875), FX32(0.5), FX32(0.5));
        }
        if (velocity.y == 0) {
            updateStateID = UPDATE_MAIN;
            velocity.x = 0;
            Trampoline::thrownStop();
            linkedPlayerID = -1;
            return true;
        }
    } else if (collisionMgr.collisionResult & CollisionMgr::CEILING_ANY) {
        velocity.y = CEILING_BOUNCE;
    }
    if (collisionMgr.collisionResult & CollisionMgr::getWallMask(direction)) {
        direction ^= 1;
        velocity.x = -velocity.x;
        targetVelocity.x = -targetVelocity.x;
        SND::playSFX(SFX_SHELL_BOUNCE, &position);
    }
    updateLiquids(LIQUID_GRAVITY);
    destroyInactive((properties & KEEP_INACTIVE) != 0 ? INACTIVE_KEEP : 0);
    return true;
}

inline void Trampoline::updateScale()
{
    if (!biggerFlag) {
        if (contractTimer >= 12)
            animScale = FX32(1) - (animationDurations[0] - contractTimer) * (PRESS_WAY / 5);
        else if (contractTimer >= 7)
            animScale = PRESSED_SCALE;
        else if (contractTimer < 3)
            animScale = FX32(1);
        else
            animScale = PRESSED_SCALE + (6 - contractTimer) * (PRESS_WAY / 4);
    } else {
        if (contractTimer >= 25)
            animScale = FX32(1) - (animationDurations[1] - contractTimer) * (PRESS_WAY / 8);
        else if (contractTimer >= 15)
            animScale = PRESSED_SCALE;
        else if (contractTimer < 3)
            animScale = FX32(1);
        else
            animScale = PRESSED_SCALE + (14 - contractTimer) * (PRESS_WAY / 12);
    }
    animScaleInv = FX_Div(FX32(1), animScale);
}

inline void Trampoline::applyHitbox()
{
    activeCollider.config.rect = hitboxRect;
}

inline void Trampoline::updateHitbox()
{
    if (contractTimer == 1) {
        hitboxRect.y = hitboxY;
        hitboxRect.halfHeight = hitboxHeight;
    } else {
        fx32 height = FX_Div(hitboxY, FX32(2) - animScale);
        hitboxRect.y = height;
        hitboxRect.halfHeight = height;
    }
    applyHitbox();
}

bool Trampoline::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        accelV = GRAVITY;
    } else if (updateStep != -1) {
        countDown(contractTimer);
        updateVerticalVelocity();
        applyMovement();
        if (updateCollisionSensors() & TOUCHES_BOTTOM) {
            onGround = true;
            remainingGroundForce = false;
            velocity.x = 0;
            if (externalForce.x != 0) {
                remainingGroundForce = true;
                groundForce = externalForce.x;
            }
        } else if (onGround) {
            onGround = false;
            if (remainingGroundForce)
                velocity.x = groundForce;
            else
                velocity.x = 0;
            remainingGroundForce = false;
        }

        updatePlayerInteractions();
        if (contractTimer != 0) {
            if (playerJumping[0])
                updatePlayerJump(0);
            if (playerJumping[1])
                updatePlayerJump(1);
        }
        if (contractTimer == 1) {
            stomping = false;
            carryCooldown = CARRY_COOLDOWN;
        }
        updateScale();
        if (contractTimer != 0)
            updateHitbox();
    }
    return true;
}

inline void Trampoline::clearJump(u8 playerID)
{
    playerJumpTrigger[playerID] = TRIGGER_NONE;
    playerJumping[playerID] = false;
    playerJumpBoost[playerID] = false;
}

void Trampoline::updatePlayerJump(u8 playerID)
{
    Player* player = Game::getPlayer(playerID);
    if (player->collisionMgr.collisionResult & CollisionMgr::CEILING_ANY) {
        clearJump(playerID);
        playerReleaseCooldown[playerID] = RELEASE_COOLDOWN;
        return;
    }
    player->velH = 0;
    if (!biggerFlag) {
        if (updateJumpBoostKeys(*player, playerID)) {
            playerVelocity[playerID] = jumpBoostVelocities[biggerFlag];
            playerJumpTrigger[playerID] = TRIGGER_BOOST;
        } else if (contractTimer == 1 && playerJumpTrigger[playerID] == TRIGGER_NONE) {
            playerVelocity[playerID] = NORMAL_JUMP_VELOCITY;
            playerJumpTrigger[playerID] = TRIGGER_NORMAL;
        }
    } else {
        if (updateJumpBoostKeys(*player, playerID)) {
            playerVelocity[playerID] = jumpBoostVelocities[biggerFlag];
            playerJumpTrigger[playerID] = TRIGGER_BOOST;
        } else if (contractTimer < 3 && playerJumpTrigger[playerID] == TRIGGER_NONE) {
            playerVelocity[playerID] = NORMAL_JUMP_VELOCITY;
            playerJumpTrigger[playerID] = TRIGGER_NORMAL;
        }
    }
    player->position.y = modelTopPosition.y + jumpOffsets[biggerFlag];
    player->position.x = playerPositionX[playerID];
    if (contractTimer != 1) {
        player->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
        return;
    }
    SND::playSFX(SFX_TRAMPOLINE_JUMP, &position);
    if (playerJumpTrigger[playerID] == TRIGGER_NONE)
        return;
    if (playerJumpTrigger[playerID] == TRIGGER_NORMAL)
        player->doWaterTallJump(playerVelocity[playerID], 0, false, true, 0);
    else
        player->doWaterTallJump(playerVelocity[playerID], 0, true, true, 0);
    player->velH = 0;
    clearJump(playerID);
}

bool Trampoline::updateJumpBoostKeys(Player& player, u8 playerID)
{
    if (playerJumpBoost[playerID]) {
        if (player.getJumpKeyHeld())
            return false;
        playerJumpBoost[playerID] = false;
        return true;
    }
    return player.getJumpKeyPressed() != 0;
}

bool Trampoline::updatePlayerInteractions()
{
    if (stomping && contractTimer == 0)
        contractTimer = animationDurations[biggerFlag];
    if (!stomping && contractTimer == 0 && carryCooldown == 0) {
        u16 isTouched = activeCollider.collidedGroups & AC_BIT(GROUP_PLAYER);
        if (isTouched && tryGrab(*activeCollider.getPlayer())) {
            activeCollider.config.callback = NULL;
            switchState(carriedFunction);
        }
    }
    return true;
}

void Trampoline::onMegaGroundPoundShockwave()
{
}

void Trampoline::onMegaWalkShockwave()
{
}

void Trampoline::onBlockHit()
{
    velocity.y = FX32(2);
}

bool Trampoline::updateState()
{
    if (updateFunction == NULL)
        switchState(mainFunction);
    return (this->**updateFunction)();
}

bool Trampoline::switchState(const StateFunction& function)
{
    if (updateFunction == &function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = &function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

void Trampoline::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Player& player = *(Player*)other.owner;
    Trampoline& trampoline = *(Trampoline*)self.owner;
    s8 playerID = player.linkedPlayerID;
    if (trampoline.playerJumping[playerID] || trampoline.playerReleaseCooldown[playerID] != 0)
        return;
    if (!trampoline.checkStomp(self, player))
        return;
    trampoline.playerJumping[playerID] = true;
    trampoline.playerPositionX[playerID] = player.position.x;
    trampoline.stomping = true;
    player.velH = 0;
    if (player.getJumpKeysHeld())
        trampoline.playerJumpBoost[playerID] = true;
}

bool Trampoline::checkStomp(ActiveCollider& collider, Player& player)
{
    Vec3 landing = player.position;
    if (player.velocity.y < 0) {
        fx32 height = collider.config.rect.halfHeight * 2;
        if (height - (landing.y - position.y) < STOMP_DEPTH) {
            landing.y = position.y + height;
            player.actionFlag |= PlayerBase::ACTION_CLIPPED;
            player.position = landing;
            return true;
        }
    }
    return false;
}

bool Trampoline::loadResources()
{
    FS::Cache::loadFile(FILE_TRAMPOLINE_MODEL, false);
    return true;
}

Object* Trampoline::construct()
{
    return new Trampoline;
}
