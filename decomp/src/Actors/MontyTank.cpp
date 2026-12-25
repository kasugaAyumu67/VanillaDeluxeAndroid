// ov019
#include "Actors/MontyTank.hpp"
#include "Actors/BobOmb.hpp"
#include "Actors/BossKey.hpp"
#include "Actors/BulletBill.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageScene.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BODY_1_MODEL = 0x4CB,
    FILE_BODY_2_MODEL = 0x4CC,
    FILE_BODY_3_MODEL = 0x4CD,
    FILE_MOLE_ANIMATION = 0x4E6,
    FILE_MOLE_MODEL = 0x4E7,
    FILE_BODY_ANIMATION = 0x4E8,
    FILE_WHEEL_MODEL = 0x5E6
};

enum BossParticle {
    PARTICLE_DUST_LEFT = 8,                 // so many
    PARTICLE_DUST_RIGHT = 0xC,
    PARTICLE_DUST_COUNT = 4
};

enum {                                      // of the models
    WHEEL_NODE = 1,                         // the first
    MIDDLE_WHEEL_NODE = 2,
    BODY_NODE = 0,
    MOLE_HEAD_NODE = 5
};

#define EXPLODED_Z FX32(384)                // in front of everything else
#define GRAVITY FX32(-0.3125)
#define MOLE_GRAVITY FX32(-0.1875)


const s16 MontyTank::bodyAngles[2] = { 0x4000, -0x4000 };
const fx32 MontyTank::cannonOffsets[BODY_COUNT] = { FX32(24), FX32(20), FX32(18) };
const fx32 MontyTank::bodyHeights[BODY_COUNT] = { FX32(13), FX32(37), FX32(61) };
const VecFx32 MontyTank::moleHeadOffset = { 0, 0, FX32(-3) };
const CollisionMgr::LineSensorH MontyTank::bottomSensor(CollisionMgr::SENSOR_LINE, FX32(-24), FX32(23), 0);
const VecFx32 MontyTank::wheelStartOffsets[BODY_COUNT] = {
    { 0, FX32(-9), FX32(14) }, { 0, FX32(-9), 0 }, { 0, FX32(-9), FX32(-14) }
};
const ActorProfile MontyTank::profile = { construct, 0x2B, 0x39, loadResources };

s32 MontyTank::onDestroy()
{
    if (bobOmbGUID != 0) {
        BobOmb* bobOmb = (BobOmb*)ProcessManager::getObjectByID(bobOmbGUID);
        if (bobOmb != NULL)
            bobOmb->destroy(false);
    }
    wheelCollider.unlink();
    for (s32 i = 0; i < BODY_COUNT; i++) {
        bodyColliders[i].unlink();
        cannonColliders[i].unlink();
    }
    return 1;
}

void MontyTank::onCleanupResources()
{
}

void MontyTank::wheelsCallback(NNSG3dRS* rs)
{
    NNSG3dJntAnmResult* joint = rs->pJntAnmResult;
    s32 node = NNS_G3dRSGetCurrentNodeID(rs);
    MontyTank* tank = (MontyTank*)rs->pRenderObj->ptrUser;
    if (node < WHEEL_NODE || node >= WHEEL_NODE + BODY_COUNT)
        return;
    setWheelPosition(joint, tank->wheelOffsets[node - WHEEL_NODE]);
    setWheelRotation(joint, tank->wheelRotations[node - WHEEL_NODE]);
}

void MontyTank::setWheelRotation(NNSG3dJntAnmResult* joint, const Vec3s& rotation)
{
    joint->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotation(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    MTX_Concat33(&joint->rot, (const MtxFx33*)&Game::modelMatrix, &joint->rot);
}

void MontyTank::setWheelPosition(NNSG3dJntAnmResult* joint, const VecFx32& position)
{
    joint->trans = position;
}

inline void MontyTank::drawPart(Model& model, const Vec3& place, const Vec3s& angles, const Vec3& size, bool white)
{
    Vec3 at = place;
    Vec3s turned = angles;
    wrapPosition(at, &turned, true);
    MTX::setTranslation(Game::modelMatrix, at.x, at.y, at.z);
    MTX::rotate(Game::modelMatrix, turned.x, turned.y, turned.z);
    model.matrix = Game::modelMatrix;
    if (white) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&size);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&size);
    }
}

// Every part flies away on its own.
inline void MontyTank::drawExploded()
{
    bool white = flashStep != BossFlash::OFF;
    drawPart(wheels, Vec3(wheelPosition.x, wheelPosition.y, EXPLODED_Z), rotation, scale, white);
    for (s32 i = 0; i <= topBody; i++)
        drawPart(bodies[i], Vec3(bodyPositions[i].x, bodyPositions[i].y, EXPLODED_Z), bodyRotations[i], scale, white);
    drawPart(mole, molePosition, moleRotation, wiggleScale, white);
    updateMoleHeadPosition();
}

inline void MontyTank::drawBody(s32 body)
{
    drawPart(bodies[body], Vec3(position.x, position.y + bodyHeights[body], position.z), bodyRotations[body], scale,
             flashStep != BossFlash::OFF);
    bodies[body].getNodePosition(BODY_NODE, bodyPositions[body]);
    bodyPositions[body] -= position;
    setBox(bodyInfos[body], bodyPositions[body].x, bodyPositions[body].y, bodySizes[body]);
    bodyColliders[body].initRect(bodyInfos[body], &scale);
    if (bodyStates[body] == BODY_APPEARS)
        return;
    updateCannonPosition(body);
    fx32 y = cannonPositions[body].y;
    if (body == 0)
        y -= FX32(6);
    setBox(cannonInfos[body], cannonPositions[body].x, y, cannonSizes[body]);
    cannonColliders[body].initRect(cannonInfos[body], &scale);
}

s32 MontyTank::onRender()
{
    if (beaten && !burnsStill) {
        drawExploded();
        return 1;
    }
    drawPart(wheels, position, rotation, scale, flashStep != BossFlash::OFF);
    wheels.getNodePosition(MIDDLE_WHEEL_NODE, wheelPosition);
    wheelPosition -= position;
    setBox(wheelInfo, wheelPosition.x, wheelPosition.y, wheelSize);
    wheelCollider.initRect(wheelInfo, &scale);
    for (s32 i = 0; i < BODY_COUNT; i++) {
        if (i <= topBody)
            drawBody(i);
    }
    applyFireballWiggle();
    drawPart(mole, molePosition, moleRotation, wiggleScale, flashStep != BossFlash::OFF || hitFlashTimer & 4);
    updateMoleHeadPosition();
    return 1;
}

void MontyTank::updateMoleHeadPosition()
{
    MtxFx43 matrix;
    mole.getNodeMatrix(MOLE_HEAD_NODE, &matrix);
    VecFx32 offset = moleHeadOffset;
    MTX_MultVec43(&offset, &matrix, &moleHeadPosition);
}

void MontyTank::updateCannonPosition(s32 body)
{
    MtxFx43 matrix;
    bodies[body].getNodeMatrix(BODY_NODE, &matrix);
    VecFx32 offset = { cannonOffsets[body], 0, 0 };
    MTX_MultVec43(&offset, &matrix, &cannonPositions[body]);
    cannonPositions[body] -= position;
}

bool MontyTank::updateMain()
{
    camera.update();
    if (introTimer != 0) {
        Game::getPlayer(0)->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
        introTimer--;
        if (introTimer == 0)
            Stage::inventoryLocked = false;
    }
    updateWheels();
    updateTank();
    updateMole();
    playerOnTop = false;
    return true;
}

void MontyTank::updateWheels()
{
    if (beaten) {
        if (goneParts() & GONE_WHEELS || burnsStill)
            return;
        wheelVelocity.y -= FX32(0.1875);
        wheelPosition += wheelVelocity;
        rotation.x -= 0x200;
        rotation.z += 0x400;
        if (wheelPosition.y < getLowestY()) {
            wheelPosition.y = getLowestY();
            goneParts() |= GONE_WHEELS;
        }
        return;
    }
    if (velocity.x == 0) {
        if (drivingHeard) {
            drivingHeard = false;
            stopDriveSFX();
        }
        return;
    }
    for (s32 i = 0; i < BODY_COUNT; i++)
        wheelOffsets[i].y += FX_Mul(FX_Sin(bobAngle + i * 0x2000), FX32(0.5));
    bobAngle -= 0x2000;
    for (s32 i = 0; i < BODY_COUNT; i++)
        wheelRotations[i].x += velocity.x >> 1;
    if (!drivingHeard) {
        drivingHeard = true;
        if (isInTankState(&MontyTank::rushState))
            SND::playSFX(SFX_RUSH, &position);
        SND::playSFX(SFX_DRIVE, &position);
    }
    if (!(collisionMgr.collisionResult & CollisionMgr::GROUND_ANY))
        return;
    u32* emitterIDs = velocity.x > 0 ? dustRightEmitterIDs : dustLeftEmitterIDs;
    u32 particle = velocity.x > 0 ? PARTICLE_DUST_RIGHT : PARTICLE_DUST_LEFT;
    for (s32 i = 0; i < PARTICLE_DUST_COUNT; i++) {
        const fx32* floor = i == PARTICLE_DUST_COUNT - 1 ? &groundY : NULL;     // the last ones are stones
        emitterIDs[i] = Particle::Handler::runEmitterBoss(emitterIDs[i], particle + i, position, NULL, floor, NULL,
                                                             NULL);
    }
}

inline void MontyTank::startBody(s32 body, s32 state)
{
    bodyStates[body] = state;
    bodySteps[body] = 0;
    (this->*bodyFunctions[bodyStates[body]])(body);
}

s32 MontyTank::onCreate()
{
    if (!prepareResourcesSafe(0xE0, Memory::gameHeapPtr))
        return 0;
    introTimer = 0;
    damage = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    direction = RIGHT;
    forceRender = true;
    bobOmbGUID = 0;
    accelV = GRAVITY;
    rotation.y = bodyAngles[direction];
    topBody = 0;
    groundY = position.y;
    bobAngle = 0;
    drivingHeard = false;
    for (s32 i = 0; i < BODY_COUNT; i++)
        wheelOffsets[i] = wheelStartOffsets[i];
    wheels.setCommandCallback(wheelsCallback, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
    wheels.setOwner(this);
    bodyDirections[0] = RIGHT;
    bodyRotations[0].x = 0;
    bodyRotations[0].y = bodyAngles[RIGHT];
    bodyRotations[0].z = 0;
    startBody(0, BODY_IDLE);
    startBody(1, BODY_HIDDEN);
    startBody(2, BODY_HIDDEN);

    molePosition = position;
    moleDirection = RIGHT;
    moleGravity = MOLE_GRAVITY;
    moleVelocityLimit.y = FX32(-4);
    stompTriggerHeight = 2;
    moleRotation.x = 0;
    moleRotation.y = moleHiddenRotations[RIGHT];
    moleRotation.z = 0;
    moleFunction = NULL;
    switchMoleState(&MontyTank::moleSearchState);

    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    wheelSize.x = FX32(18);
    wheelSize.y = FX32(6);
    setBox(wheelInfo, wheelPosition.x, wheelPosition.y, wheelSize);
    wheelInfo.topCallback = NULL;
    wheelInfo.bottomCallback = NULL;
    wheelInfo.sideCallback = wheelSideCallback;
    wheelCollider.init(this, wheelInfo, 0, LAYER_FRONT, &scale);
    wheelCollider.link();
    bodySizes[0].x = FX32(18);
    bodySizes[0].y = FX32(16);
    setBox(bodyInfos[0], bodyPositions[0].x, bodyPositions[0].y, bodySizes[0]);
    bodyInfos[0].topCallback = topCallback;
    bodyInfos[0].bottomCallback = bottomCallback;
    bodyInfos[0].sideCallback = bottomBodySideCallback;
    bodyColliders[0].init(this, bodyInfos[0], 0, LAYER_FRONT, &scale);
    bodyColliders[0].link();
    cannonSizes[0].x = FX32(16);
    cannonSizes[0].y = FX32(16);
    setBox(cannonInfos[0], cannonPositions[0].x, cannonPositions[0].y, cannonSizes[0]);
    cannonInfos[0].topCallback = topCallback;
    cannonInfos[0].bottomCallback = bottomCallback;
    cannonInfos[0].sideCallback = bottomCannonSideCallback;
    cannonColliders[0].init(this, cannonInfos[0], 0, LAYER_FRONT, &scale);
    cannonColliders[0].link();

    for (s32 i = 0; i < PARTICLE_DUST_COUNT; i++) {
        dustRightEmitterIDs[i] = 0;
        dustLeftEmitterIDs[i] = 0;
    }
    for (s32 i = 0; i < BODY_COUNT; i++) {
        smokeRightEmitterIDs[i] = 0;
        smokeRightEmitterIDs2[i] = 0;
        afterSmokeRightEmitterIDs[i] = 0;
        smokeLeftEmitterIDs[i] = 0;
        smokeLeftEmitterIDs2[i] = 0;
        afterSmokeLeftEmitterIDs[i] = 0;
    }
    playerOnTopTimer = 0;
    beatenByMega = false;
    flashStep = BossFlash::OFF;
    scoreType = SCORE_NONE;
    switchTankState(&MontyTank::waitForEventState);
    collisionType = COLLISION_UNK1;
    return 1;
}

bool MontyTank::onPrepareResources()
{
    if (!wheels.create(FS::Cache::getFile(FILE_WHEEL_MODEL), 0, 0))
        return false;
    void* modelFile = FS::Cache::getFile(FILE_BODY_1_MODEL);
    if (!bodies[0].create(modelFile, FS::Cache::getFile(FILE_BODY_ANIMATION), 0, 0, 0))
        return false;
    modelFile = FS::Cache::getFile(FILE_BODY_2_MODEL);
    if (!bodies[1].create(modelFile, FS::Cache::getFile(FILE_BODY_ANIMATION), 0, 0, 0))
        return false;
    modelFile = FS::Cache::getFile(FILE_BODY_3_MODEL);
    if (!bodies[2].create(modelFile, FS::Cache::getFile(FILE_BODY_ANIMATION), 0, 0, 0))
        return false;
    modelFile = FS::Cache::getFile(FILE_MOLE_MODEL);
    return mole.create(modelFile, FS::Cache::getFile(FILE_MOLE_ANIMATION), 0, 0, 0);
}

bool MontyTank::loadResources()
{
    FS::Cache::loadFile(FILE_WHEEL_MODEL, false);
    FS::Cache::loadFile(FILE_BODY_1_MODEL, false);
    FS::Cache::loadFile(FILE_BODY_2_MODEL, false);
    FS::Cache::loadFile(FILE_BODY_3_MODEL, false);
    FS::Cache::loadFile(FILE_BODY_ANIMATION, false);
    FS::Cache::loadFile(FILE_MOLE_MODEL, false);
    FS::Cache::loadFile(FILE_MOLE_ANIMATION, false);
    BossKey::loadResources();
    BulletBill::loadResources();
    BobOmb::loadResources();
    return true;
}

MontyTank::MontyTank()
{
}

MontyTank::~MontyTank()
{
}

Object* MontyTank::construct()
{
    return new MontyTank;
}
