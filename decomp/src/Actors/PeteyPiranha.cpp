// ov015
#include "Actors/PeteyPiranha.hpp"
#include "Actors/BossKey.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Graphics/Particle.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x4DC,
    FILE_MODEL = 0x4DD
};

#define SCALE FX32(1.125)
#define PLATFORM_HEIGHT FX32(-1)
#define PLATFORM_WIDTH FX32(16)             // to each side
#define TOP_PLATFORM_WIDTH FX32(14)
#define PLATFORM_ANGLE 0x2000               // outward


const s16 PeteyPiranha::hopTurnAngles[2] = { -0x3000, 0x3000 };
const s16 PeteyPiranha::flyTurnAngles[2] = { -0x3000, 0x3000 };
const s16 PeteyPiranha::hopTurnSpeeds[2] = { -0x400, 0x400 };
const s16 PeteyPiranha::flyTurnSpeeds[2] = { -0x400, 0x400 };
const VecFx32 PeteyPiranha::headOffset = { FX32(24), 0, 0 };
const AcConfig PeteyPiranha::acConfig = {
    { FX32(24), FX32(16), FX32(20), FX32(16) }, GROUP_ENTITY, ATTACK_NONE,
    AC_PLAYERS | AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL), AC_ALL_ATTACKS, 0,
    damagePlayerCallback
};
const ActorProfile PeteyPiranha::profile = { construct, 0x77, 0x8A, loadResources };

s32 PeteyPiranha::onCreate()
{
    if (!prepareResourcesSafe(0xC0, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    scale.x = SCALE;
    scale.y = SCALE;
    scale.z = SCALE;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = -0x3000;
    spawnPosition = position;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    activeCollider.unlink();
    outerPlatform.init(this, 0, FX32(16), PLATFORM_HEIGHT, FX32(24), FX32(-24), PLATFORM_ANGLE, 0, NULL);
    outerPlatform.flags = Platform::ONLY_PLAYERS;
    innerPlatform.init(this, 0, FX32(16), PLATFORM_HEIGHT, FX32(24), FX32(-24), -PLATFORM_ANGLE, 0, NULL);
    innerPlatform.flags = Platform::ONLY_PLAYERS;
    topPlatform.init(this, 0, FX32(16), PLATFORM_HEIGHT, FX32(24), FX32(-24), 0, 0, NULL);
    topPlatform.flags = Platform::ONLY_PLAYERS;
    hitbox.halfWidth = FX32(16);
    unlinkPlatforms();
    whiteFlag = false;
    blinkTimer = 0;
    leftLegRotation.x = 0;
    leftLegRotation.y = 0;
    leftLegRotation.z = -0x8000;
    rightLegRotation.x = 0;
    rightLegRotation.y = 0;
    rightLegRotation.z = 0;
    neckRotation.x = 0xA00;
    neckRotation.y = -0x800;
    neckRotation.z = 0x2000;
    damage = 0;
    hitPlayer = false;
    pose = POSE_ON_BACK;
    nodeRotation = ROTATES_NOTHING;
    unk6E4 = 0;
    unk6EC = 0;
    diveStep = 0;
    dizzyEmitterID = 0;
    burnEmitterIDs[0] = 0;
    burnEmitterIDs[1] = 0;
    flashStep = BossFlash::OFF;
    hitCooldown = 0;
    squashed = false;
    squash.x = FX32(1);
    squash.y = FX32(1);
    squash.z = FX32(1);
    switchState(&PeteyPiranha::sleepState, ARG_NONE);
    activeSize.x = 512;
    activeSize.y = 512;
    renderSize.x = 256;
    renderSize.y = 256;
    collisionType = COLLISION_UNK1;
    return 1;
}

s32 PeteyPiranha::onRender()
{
    Vec3 place = position;
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, rotation.x, rotation.y, rotation.z);
    model.matrix = Game::modelMatrix;
    if (!squashed)
        applyFireballWiggle();
    if (whiteFlag) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&wiggleScale);
    }
    updateNodePositions();
    return 1;
}

void PeteyPiranha::updateNodePositions()
{
    MtxFx43 matrix;
    model.getNodeMatrix(NODE_NECK_2, &matrix);
    VecFx32 offset = headOffset;
    MTX_MultVec43(&offset, &matrix, &headPosition);
    model.getNodeMatrix(NODE_NAVEL, &matrix);
    VecFx32 navel = { 0, 0, 0 };
    MTX_MultVec43(&navel, &matrix, &navelPosition);
    model.getNodeMatrix(NODE_UPPER_JAW, &matrix);
    VecFx32 jaw = { 0, 0, 0 };
    MTX_MultVec43(&jaw, &matrix, &jawPosition);
}

void PeteyPiranha::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

static inline void rotateNode(NNSG3dRS* rs, const Vec3s& angles)
{
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationZ(Game::modelMatrix, angles.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void PeteyPiranha::modelCallback(NNSG3dRS* rs)
{
    const PeteyPiranha& petey = *(const PeteyPiranha*)rs->pRenderObj->ptrUser;
    switch (petey.nodeRotation) {
    case ROTATES_LEGS:
        if (rs->c[1] == NODE_LEFT_LEG)
            rotateNode(rs, petey.leftLegRotation);
        else if (rs->c[1] == NODE_RIGHT_LEG)
            rotateNode(rs, petey.rightLegRotation);
        break;
    case ROTATES_NECK:
        if (rs->c[1] == NODE_NECK_1)
            rotateNode(rs, petey.neckRotation);
        break;
    }
}

void PeteyPiranha::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

inline void PeteyPiranha::applyHitbox()
{
    activeCollider.config.rect.x = hitbox.x;
    activeCollider.config.rect.y = hitbox.y;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
}

inline void PeteyPiranha::followPlatforms()
{
    outerPlatform.follow();
    innerPlatform.follow();
    topPlatform.follow();
}

bool PeteyPiranha::updateMain()
{
    updateState(ARG_NONE);
    updateBlinking();
    if (blinkTimer != 0 || isInState(&PeteyPiranha::defeatedState) || isBeaten()) {
        activeCollider.unlink();
        unlinkPlatforms();
    } else if (isInState(&PeteyPiranha::sleepState)) {
        linkOuterPlatform(headPosition.x - position.x + FX32(20), FX32(14), -PLATFORM_ANGLE);
        linkInnerPlatform(headPosition.x - position.x - FX32(28), FX32(14), PLATFORM_ANGLE);
        hitbox.x = navelPosition.x - position.x + FX32(32);
        hitbox.y = navelPosition.y - position.y;
        hitbox.halfWidth = FX32(44);
        hitbox.halfHeight = FX32(16);
        applyHitbox();
        followPlatforms();
    } else if (pose == POSE_ON_BACK) {
        if (direction == RIGHT) {
            fx32 x = headPosition.x - position.x - FX32(20);
            linkOuterPlatform(x, FX32(24), PLATFORM_ANGLE);
            linkTopPlatform(x + FX32(26), FX32(38));
            linkInnerPlatform(headPosition.x - position.x + FX32(32), FX32(24), -PLATFORM_ANGLE);
            hitbox.x = navelPosition.x - position.x - FX32(32);
        } else {
            linkOuterPlatform(headPosition.x - position.x + FX32(20), FX32(24), -PLATFORM_ANGLE);
            fx32 x = headPosition.x - position.x - FX32(32);
            linkInnerPlatform(x, FX32(24), PLATFORM_ANGLE);
            linkTopPlatform(x + FX32(26), FX32(38));
            hitbox.x = navelPosition.x - position.x + FX32(32);
        }
        hitbox.y = navelPosition.y - position.y;
        if (isInState(&PeteyPiranha::slipState)) {
            hitbox.x = navelPosition.x - position.x;
            hitbox.halfWidth = FX32(16);
        } else {
            hitbox.halfWidth = FX32(44);
        }
        hitbox.halfHeight = FX32(16);
        applyHitbox();
        followPlatforms();
    } else {
        hitbox.x = navelPosition.x - position.x;
        hitbox.y = navelPosition.y - position.y + FX32(4);
        hitbox.halfWidth = FX32(16);
        hitbox.halfHeight = FX32(18);
        applyHitbox();
        unlinkPlatforms();
    }
    outOfView = skipRender();
    destroyInactive(0);
    Vec3 head = headPosition;
    Game::setPlayerLookAtPosition(head);
    Game::setPlayerLookingAtTarget(true);
    if (hitCooldown != 0)
        hitCooldown--;
    return true;
}

void PeteyPiranha::linkTopPlatform(fx32 x, fx32 y)
{
    y += headPosition.y - position.y;
    topPlatform.init(this, x, y, PLATFORM_HEIGHT, TOP_PLATFORM_WIDTH, -TOP_PLATFORM_WIDTH, 0, 0, NULL);
    topPlatform.flags = Platform::ONLY_PLAYERS;
    topPlatform.link();
}

void PeteyPiranha::linkInnerPlatform(fx32 x, fx32 y, s16 angle)
{
    y += headPosition.y - position.y;
    innerPlatform.init(this, x, y, PLATFORM_HEIGHT, PLATFORM_WIDTH, -PLATFORM_WIDTH, angle, 0, NULL);
    innerPlatform.flags = Platform::ONLY_PLAYERS;
    innerPlatform.link();
}

void PeteyPiranha::linkOuterPlatform(fx32 x, fx32 y, s16 angle)
{
    y += headPosition.y - position.y;
    outerPlatform.init(this, x, y, PLATFORM_HEIGHT, PLATFORM_WIDTH, -PLATFORM_WIDTH, angle, 0, NULL);
    outerPlatform.flags = Platform::ONLY_PLAYERS;
    outerPlatform.link();
}

void PeteyPiranha::updateBlinking()
{
    if (flashStep != BossFlash::OFF || blinkTimer <= 0)
        return;
    blinkTimer--;
    if ((blinkTimer & 3) == 0)
        whiteFlag ^= 1;
    if (blinkTimer == 0) {
        activeCollider.link();
        whiteFlag = false;
    }
}

bool PeteyPiranha::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    return model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0);
}

bool PeteyPiranha::loadResources()
{
    FS::Cache::loadFileToOverlay(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    BossKey::loadResources();
    return true;
}

s32 PeteyPiranha::onDestroy()
{
    activeCollider.unlink();
    unlinkPlatforms();
    return 1;
}

void PeteyPiranha::onCleanupResources()
{
    activeCollider.unlink();
    unlinkPlatforms();
}

Object* PeteyPiranha::construct()
{
    return new PeteyPiranha;
}
