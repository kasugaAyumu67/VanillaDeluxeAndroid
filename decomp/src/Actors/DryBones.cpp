// ov024
#include "Actors/DryBones.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum {
    FILE_ANIMATION = 0x567,
    FILE_MODEL = 0x568,
    FILE_HEAD_ANIMATION = 0x569,
    FILE_HEAD_MODEL = 0x56A
};

// Of ANIMATION_TOPPLE and ANIMATION_REVIVE.
#define FRAME_HEAD_COMES_OFF 7
#define FRAME_HEAD_IS_NEEDED 0x37

#define GRAVITY FX32(-0.1875)
#define STOMP_VELOCITY FX32(0.28125)
#define HEAD_RETURN_SPEED FX32(2)

const s16 DryBones::rotationSpeeds[2] = { 0x400, -0x400 };
const s16 DryBones::rotationsY[2] = { 0x2000, -0x2000 };
const s16 DryBones::headRotationsX[2] = { 0x400, -0x400 };
const fx32 DryBones::headOffsetsX[2] = { FX32(4), FX32(-4) };
const fx32 DryBones::velocitiesX[2] = { FX32(0.5), FX32(-0.5) };
const fx32 DryBones::headVelocitiesX[2] = { FX32(0.75), FX32(-0.75) };
const CollisionMgr::PointSensor DryBones::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor DryBones::sideSensor(CollisionMgr::SENSOR_POINT, FX32(4), FX32(6));
const CollisionMgr::PointSensor BigDryBones::sideSensor(CollisionMgr::SENSOR_POINT, FX32(6), FX32(6));
const CollisionMgr::PointSensor DryBones::headBottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor DryBones::headTopSensor(CollisionMgr::SENSOR_DONT_MOVE, 0, FX32(8));
const CollisionMgr::PointSensor DryBones::headSideSensor(CollisionMgr::SENSOR_POINT, FX32(2), FX32(3));
const s16 DryBones::stunnedHeadRotationTargetsZ[12] = {
    -0x1000, 0x1000, -0xC00, 0xC00, -0x800, 0x800, -0x400, 0x400, -0x200, 0x200, -0x100, 0x100
};
const AcConfig BigDryBones::acConfig = {
    { 0, FX32(14), FX32(12), FX32(14) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};
const AcConfig DryBones::acConfig = {
    { 0, FX32(8), FX32(8), FX32(8) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL),
    AC_ALL_ATTACKS & ~AC_BIT(ATTACK_FIREBALL), 0, damagePlayerCallback
};
const s16 DryBones::stunnedHeadRotationSpeedsZ[18] = {
    -0x800, 0x800, -0x600, 0x600, -0x400, 0x400, -0x200, 0x200, -0x100, 0x100, -0x80, 0x80, -0x40, 0x40, -0x20, 0x20,
    -0x10, 0x10
};

const DryBones::StateFunction DryBones::sDead = &DryBones::deadState;
const DryBones::StateFunction DryBones::sRevive = &DryBones::reviveState;
const DryBones::StateFunction DryBones::sStunned = &DryBones::stunnedState;
const DryBones::StateFunction DryBones::sTopple = &DryBones::toppleState;
const DryBones::StateFunction DryBones::sTurn = &DryBones::turnState;
const DryBones::StateFunction DryBones::sWalk = &DryBones::walkState;

const ActorProfile DryBones::profile = { construct, 0x37, 0x45, loadResources };
const ActorProfile BigDryBones::profile = { BigDryBones::construct, 0x38, 0x46, loadResources };

void DryBones::postUpdate(BaseReturnState state)
{
    if ((Stage::actorFreezeFlag & actorCategory) == 0 && !destroyFlag)
        headCollisionMgr.acquireColliders();
    StageEntity::postUpdate(state);
}

bool DryBones::preUpdate()
{
    if (!StageEntity::preUpdate())
        return false;
    headCollisionMgr.releaseColliders();
    return true;
}

s32 DryBones::onDestroy()
{
    return true;
}

void DryBones::postRender3D()
{
    model.getNodePosition(NODE_NECK, neckNodePosition);
    if (!renderDetachedHead)
        return;
    Vec3 place(headPosition);
    Vec3s angle(detachedHeadRotation);
    place.y -= FX32(2);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::translate(Game::modelMatrix, 0, detachedHeadOffsetY, 0);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::translate(Game::modelMatrix, 0, -detachedHeadOffsetY, 0);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    headModel.drawAt(Game::modelMatrix, &scale);
}

bool DryBones::updateMain()
{
    updateState();
    if (isInState(sWalk) || isInState(sTurn) || updateVisibility())
        destroyInactive(0);
    return true;
}

s32 DryBones::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    if (id == DRY_BONES) {
        scale.x = FX32(1.875);
        scale.y = FX32(1.875);
        scale.z = FX32(1.875);
        activeCollider.init(this, acConfig, 0);
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        detachedHeadOffsetY = FX32(8);
        big = false;
        centerOffset.x = 0;
        centerOffset.y = FX32(8);
        centerOffset.z = 0;
        activeSize.x = 48;
        activeSize.y = 48;
        viewOffset.x = 0;
        viewOffset.y = 8;
        renderSize.x = 48;
        renderSize.y = 48;
    } else {
        setModelCallback(modelCallback);
        setModelOwner(this);
        scale.x = FX32(3);
        scale.y = FX32(3);
        scale.z = FX32(3);
        activeCollider.init(this, BigDryBones::acConfig, 0);
        collisionMgr.init(this, &bottomSensor, NULL, &BigDryBones::sideSensor, NULL);
        detachedHeadOffsetY = FX32(10);
        big = true;
        centerOffset.x = 0;
        centerOffset.y = FX32(12);
        centerOffset.z = 0;
        activeSize.x = 48;
        activeSize.y = 64;
        viewOffset.x = 0;
        viewOffset.y = 12;
        renderSize.x = 48;
        renderSize.y = 64;
    }
    collisionMgr.lastPosition.x = position.x;
    activeCollider.link();
    headCollisionMgr.init(&headPosition, &headVelocity, &linkedPlayerID, &headBottomSensor, &headTopSensor,
                          &headSideSensor, NULL);
    headCollisionMgr.owner = this;
    headCollisionMgr.linkedPlatformMgr = &headPlatformMgr;
    headPlatformMgr.init(&headPosition, 0);
    headPlatformMgr.linkedCollisionMgr = &headCollisionMgr;

    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = rotationsY[direction];
    rotationTranslation.x = 0;
    rotationTranslation.y = FX32(8);
    renderOffset.x = 0;
    renderOffset.y = 0;
    accelV = GRAVITY;
    alpha = 0xFF;
    fogFlag = false;
    unk49C = 0xFF;
    renderDetachedHead = false;
    onConveyor = false;
    longerDeath = false;
    detachedHeadExternalForce.x = 0;
    detachedHeadExternalForce.y = 0;
    detachedHeadExternalForce.z = 0;
    velocity.x = velocitiesX[direction];
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    switchState(sWalk);
    return true;
}

void DryBones::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void DryBones::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] != NODE_NECK)
        return;
    const DryBones* bones = (const DryBones*)rs->pRenderObj->ptrUser;
    if (bones == NULL || !bones->stunned)
        return;
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationZ(Game::modelMatrix, bones->headRotationZ);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void DryBones::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool DryBones::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    file = FS::Cache::getFile(FILE_HEAD_MODEL);
    if (!headModel.create(file, FS::Cache::getFile(FILE_HEAD_ANIMATION), 0, 0, 0))
        return false;
    return true;
}

bool DryBones::updateVisibility()
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        return false;
    if (headCollisionMgr.getActorGroundCollision())
        return false;
    FxRect box;
    box.x = 0;
    box.y = FX32(8);
    box.halfWidth = FX32(16);
    box.halfHeight = FX32(16);
    return Stage::isOutsidePlayerRange(headPosition, box, viewID) || isOutOfView(headPosition, box, viewID);
}

bool DryBones::reviveState()
{
    if (updateStep == 0) {
        updateStep++;
        headAttached = false;
        unk6BF = 0;
        detachedHeadStopped = true;
        cooldownA = 32;
        reviveStep = 0;
        reviving = false;
    } else if (updateStep == -1) {
        longerDeath = false;
        activeCollider.config.detectAttacks |= AC_BIT(ATTACK_ENTITY);
        activeCollider.config.options &= ~AC_NO_BOUNCE;
    } else {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (cooldownA == 0) {
            detachedHeadStopped = false;
            if (headAttached) {
                headPosition.x = neckNodePosition.x;
                headPosition.y = neckNodePosition.y;
                headPosition.z = neckNodePosition.z;
            } else {
                Vec3 step = Vec3::sub(neckNodePosition, headPosition);
                step.z = 0;
                step = normalizeSafe(step);
                step *= HEAD_RETURN_SPEED;
                headPosition.x += step.x;
                headPosition.y += step.y;
                if (MATH_ABS(neckNodePosition.x - headPosition.x) < FX32(4)
                    && MATH_ABS(neckNodePosition.y - headPosition.y) < FX32(4)) {
                    headAttached = true;
                }
            }
            if (detachedHeadRotation.x != 0) {
                detachedHeadRotation.x += 0x800;
                if (detachedHeadRotation.x >= -0x400 && detachedHeadRotation.x < 0x400)
                    detachedHeadRotation.x = 0;
            }
        } else {
            reviveStep++;
            updateDetachedHeadPhysics();
            detachedHeadRotation.x += headRotationsX[reviveStep >> 2 & 1];
        }

        // The body doesn't get up as long as its head is far below, and waits for it before the end.
        bool waits = position.y - headPosition.y >= FX32(16);
        if (!waits)
            waits = !headAttached && model.getFrame() == FRAME_HEAD_IS_NEEDED;
        if (!waits && !reviving) {
            reviving = true;
            SND::playSFX(SFX_REVIVE, &position);
            model.init(ANIMATION_REVIVE, FrameCtrl::ONCE, FX32(0.5), 0);
        }
        if (model.getFrame() >= FRAME_HEAD_IS_NEEDED + 1)
            renderDetachedHead = false;
        if (reviving && model.finished()) {
            if (prevUpdateFunction == &sTurn)
                switchState(*prevUpdateFunction);
            else if (direction != getHorizontalDirectionToPlayer(position))
                switchState(sTurn);
            else if (prevUpdateFunction == &sStunned)
                switchState(sWalk);
            else
                switchState(*prevUpdateFunction);
            forceRender = false;
        }
        if (!waits && reviving)
            model.update();
        if (!detachedHeadStopped)
            headModel.update();
    }
    return true;
}

bool DryBones::deadState()
{
    if (updateStep == 0) {
        updateStep++;
        reviveTimer = longerDeath ? 192 : 128;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        updateDetachedHead();
        if (reviveTimer != 0)
            reviveTimer--;
        else
            switchState(sRevive);
        model.update();
    }
    return true;
}

bool DryBones::toppleState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        model.init(ANIMATION_TOPPLE, FrameCtrl::ONCE, FX32(0.5), 0);
        forceRender = true;
        toppled = true;
        activeCollider.config.detectAttacks &= ~AC_BIT(ATTACK_ENTITY);
        activeCollider.config.options |= AC_NO_BOUNCE;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        updateDetachedHead();
        if (model.finished())
            switchState(sDead);
        model.update();
    }
    return true;
}

void DryBones::updateDetachedHead()
{
    headCollisionMgr.collisionResult = CollisionMgr::NOTHING;
    if (!toppled)
        return;
    u16 frame = model.getFrame();
    if (frame == FRAME_HEAD_COMES_OFF) {
        renderDetachedHead = true;
        headPosition = neckNodePosition;
        headPosition.x += headOffsetsX[direction];
        headPosition.y -= FX32(8);
        headVelocity.x = headVelocitiesX[direction];
        headVelocity.y = FX32(2);
        detachedHeadRotation.y = rotation.y;
        detachedHeadBounces = 0;
        detachedHeadRotVelX = headRotationsX[0];
    } else if (frame > FRAME_HEAD_COMES_OFF) {
        updateDetachedHeadPhysics();
        detachedHeadRotation.x += detachedHeadRotVelX;
    }
}

void DryBones::updateDetachedHeadPhysics()
{
    headVelocity.y += GRAVITY;
    if (headVelocity.y <= FX32(-4))
        headVelocity.y = FX32(-4);
    headPosition = Vec3::add(Vec3::add(headPosition, headVelocity), detachedHeadExternalForce);
    headCollisionMgr.updateGroundCollision();
    if (headCollisionMgr.collisionResult & CollisionMgr::GROUND_ANY) {
        headVelocity.y = 0;
        if (detachedHeadBounces >= 2) {
            headVelocity.x = 0;
            detachedHeadRotVelX = 0;
        } else {
            headVelocity.y = FX32(1);
            detachedHeadBounces++;
            detachedHeadRotVelX -= 0x100;
        }
        detachedHeadExternalForce = headCollisionMgr.appliedForce;
    } else {
        detachedHeadExternalForce.x = 0;
        detachedHeadExternalForce.y = 0;
        detachedHeadExternalForce.z = 0;
    }
    headCollisionMgr.updateTopSensor(CollisionMgr::NOTHING);
    if (headCollisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0))
        headVelocity.x = -headVelocity.x;
}

bool DryBones::stunnedState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        velocity.y = 0;
        stunned = true;
        stunnedStep = 0;
    } else if (updateStep != -1) {
        velocity.x = 0;
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        headRotationZ += stunnedHeadRotationSpeedsZ[stunnedStep];
        bool swingEnds = false;
        s16 target = stunnedHeadRotationTargetsZ[stunnedStep];
        if (stunnedStep & 1 ? headRotationZ >= target : headRotationZ <= target) {
            headRotationZ = target;
            swingEnds = true;
        }
        if (swingEnds) {
            stunnedStep++;
            if (stunnedStep >= 12)
                switchState(*prevUpdateFunction);
        }
    }
    return true;
}

bool DryBones::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = 0;
        rotation.y = PlayerBase::horizontalKeysDirection[direction];    // 0 for both: it starts from the middle
        direction ^= 1;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        updateSensors();
        if (rotateToTarget((s16*)rotationsY, (s16*)rotationSpeeds))
            switchState(sWalk);
        model.update();
    }
    return true;
}

bool DryBones::walkState()
{
    if (updateStep == 0) {
        updateStep++;
        model.init(ANIMATION_WALK, FrameCtrl::LOOPING, FX32(0.5), 0);
        headModel.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
        velocity.x = velocitiesX[direction];
        conveyorSpeed = 0;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        u32 touched = updateSensors();
        if (touched & TOUCHES_BOTTOM) {
            onGround = true;
            onConveyor = false;
            velocity.x = velocitiesX[direction];
            if (externalForce.x != 0) {
                onConveyor = true;
                conveyorSpeed = externalForce.x;
            }
        } else if (onGround) {
            onGround = false;
            if (onConveyor) {
                velocity.x = conveyorSpeed;
            } else {                    // it doesn't walk off a ledge
                position.x = lastPosition.x;
                collisionMgr.updateGroundCollision();
                switchState(sTurn);
            }
            onConveyor = false;
        }
        if (touched & TOUCHES_SIDES && velocity.x != 0)
            switchState(sTurn);
        model.update();
    }
    return true;
}

u32 DryBones::updateSensors()
{
    u32 touched = 0;
    if (updateBottomSensor()) {
        velocity.y = 0;
        touched |= TOUCHES_BOTTOM;
    }
    if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING))
        touched |= TOUCHES_TOP;
    fx32 ahead = 0;
    fx32 behind = 0;
    if (position.x < lastPosition.x)
        ahead = -1;
    else
        behind = -1;
    if (collisionMgr.updateSideSensors(&ahead, (CollisionMgr::SensorFlags)0))
        touched |= TOUCHES_SIDES;
    collisionMgr.updateSideSensors(&behind, (CollisionMgr::SensorFlags)0);
    return touched;
}

void DryBones::onStomped()
{
}

void DryBones::onStarmanHit()
{
    StageEntity::onStarmanHit();
}

void DryBones::onGroundPound()
{
    if (!isStanding())
        return;
    Player* player = Game::getPlayer(linkedPlayerID);
    Vec3 center = position;
    getScorePointsRegular(player->cycleStandardScoreCombo(), 0, FX32(24), player->linkedPlayerID);
    VEC_Add(&center, &centerOffset, &center);
    SND::playSFX(SFX_HIT, &center);
    prevUpdateFunction = updateFunction;
    if (!big)
        longerDeath = true;
    switchState(sTopple);
    SND::playSFX(SFX_TOPPLE, &center);
}

void DryBones::damagePlayer(ActiveCollider& self, Player& player)
{
    if (!isStanding())
        return;
    bool hurts = false;
    if (big) {
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, true);
        if (stomp == STOMP_NONE) {
            hurts = true;
        } else if (stomp != STOMP_MINI) {
            if (isInState(sStunned)) {
                stunnedStep = 0;
            } else {
                prevUpdateFunction = updateFunction;
                switchState(sStunned);
            }
        }
    } else {
        PlayerStompType stomp = updatePlayerStomp(self, STOMP_VELOCITY, true, false);
        if (stomp == STOMP_NONE) {
            hurts = true;
        } else if (stomp != STOMP_MINI) {
            prevUpdateFunction = updateFunction;
            switchState(sTopple);
            longerDeath = false;
            SND::playSFX(SFX_TOPPLE, &position);
        }
    }
    if (!hurts)
        return;
    if (stopPlayerInShell(self, player)) {
        switchState(sTurn);
        return;
    }
    if (player.dealDamage(*this, 0, FX32(4), DAMAGE_HIT)) {
        direction = isInFrontOfTarget(player);
        if (isInState(sTurn))
            switchState(sWalk);
        rotation.y = rotationsY[direction];
        velocity.x = velocitiesX[direction];
    }
}

void DryBones::entityCollision(ActiveCollider& self, StageActor& actor)
{
    fx32 distance = activeCollider.intersectionDistX[GROUP_ENTITY];
    if ((direction == LEFT && distance > 0) || (direction == RIGHT && distance < 0)) {
        if (isInState(sWalk))
            switchState(sTurn);
    }
}

void DryBones::updateState()
{
    if (updateFunction == NULL)
        switchState(sWalk);
    (this->**updateFunction)();
}

bool DryBones::switchState(const StateFunction& function)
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

bool DryBones::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_HEAD_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_HEAD_ANIMATION, false);
    return true;
}

Object* BigDryBones::construct()
{
    return new BigDryBones;
}

Object* DryBones::construct()
{
    return new DryBones;
}
