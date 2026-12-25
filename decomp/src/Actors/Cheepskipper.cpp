// ov018
#include "Actors/Cheepskipper.hpp"
#include "Actors/BossKey.hpp"
#include "Actors/CheepskipperChild.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"


enum { OBJECT_CHILD = 0x88 };
enum { CHILD_SETTING_HAS_BOSS = 0x10 };     // the others are its number

enum {
    FILE_ANIMATION = 0x4DE,
    FILE_MODEL = 0x4DF,
    FILE_PATTERN = 0x4E0
};

enum { NODE_BODY = 1 };

enum {
    FIRST_CHILD_DELAY = 60,
    CHILD_DELAY = 80,
    LAST_CHILD_DELAY = 120,
    FIRST_JUMP_DELAY = 20,
    JUMP_DELAY_RANGE = 60                   // at random, on top of jumpDelays
};

#define SIZE FX32(1.2998046875)
#define CHILD_Z FX32(128)

const s32 Cheepskipper::jumpDelays[3] = { 120, 60, 30 };
const CollisionMgr::PointSensor Cheepskipper::bottomSensor(0, 0, FX32(-16));
const VecFx32 Cheepskipper::bodyOffset = { 0, FX32(-4), 0 };
const fx32 Cheepskipper::swimVelocities[3][2] = {
    { FX32(2.5), FX32(-2.5) }, { FX32(3.5), FX32(-3.5) }, { FX32(4.5), FX32(-4.5) }
};
const AcConfig Cheepskipper::acConfig = {
    { FX32(-4), 0, FX32(16), FX32(10) }, GROUP_CHASER, ATTACK_NONE, 0x93, 0xFFFE, 0, StageEntity::damagePlayerCallback
};
const u8 Cheepskipper::jumpOrders[8][JUMPER_COUNT] = {
    { 0, 2, 1, 3 }, { 1, 3, 2, 0 }, { 3, 2, 1, 0 }, { 2, 0, 3, 1 },
    { 1, 3, 0, 2 }, { 2, 1, 0, 3 }, { 0, 2, 3, 1 }, { 3, 0, 1, 2 }
};

const ActorProfile Cheepskipper::profile = { Cheepskipper::construct, 0x87, 0x99, Cheepskipper::loadResources };

s32 Cheepskipper::onDestroy()
{
    activeCollider.unlink();
    return 1;
}

void Cheepskipper::onCleanupResources()
{
    activeCollider.unlink();
}

s32 Cheepskipper::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    if (!squashed)
        applyFireballWiggle();
    model.matrix = Game::modelMatrix;
    if (whiteFlag) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, true);
        model.draw(&wiggleScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(model.data, false);
    } else {
        model.draw(&wiggleScale);
    }
    updateBodyPosition();
    return 1;
}

void Cheepskipper::updateBodyPosition()
{
    MtxFx43 matrix;
    model.getNodeMatrix(NODE_BODY, &matrix);
    VecFx32 offset = bodyOffset;
    MTX_MultVec43(&offset, &matrix, &bodyPosition);
}

void Cheepskipper::updateBlinking()
{
    if (flashStep != BossFlash::OFF || blinkTimer <= 0)
        return;
    blinkTimer--;
    if ((blinkTimer & 3) == 0)
        whiteFlag ^= 1;
    if (blinkTimer == 0) {
        if (!isInState(&Cheepskipper::defeatedState))
            activeCollider.link();
        whiteFlag = false;
    }
}

s32 Cheepskipper::onCreate()
{
    if (!prepareResourcesSafe(0xA0, Memory::gameHeapPtr))
        return 0;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    direction = getHorizontalDirectionToPlayer(position);
    rotation.y = directionalRotationY[direction];
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    hitbox.halfWidth = FX32(16);
    hitbox.halfHeight = FX32(10);
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
    unk578 = 0;
    submerged = false;
    velocity.x = swimVelocities[getStage()][direction];
    targetVelocity.x = velocity.x;
    children[0] = NULL;
    children[1] = NULL;
    children[1] = NULL;                     // meant to be the last one
    childGUIDs[0] = 0;
    childGUIDs[1] = 0;
    childGUIDs[2] = 0;
    spawnPhase = 0;
    spawnTimer = FIRST_CHILD_DELAY;
    jumpTimer = FIRST_JUMP_DELAY;
    turn = 0;
    for (s32 i = 0; i < JUMPER_COUNT; i++) {
        jumping[i] = true;
        childSpawned[i] = false;
    }
    squashed = false;
    squash.x = FX32(1);
    squash.y = FX32(1);
    squash.z = FX32(1);
    flashStep = BossFlash::OFF;
    bumpCooldown = 0;
    switchState(&Cheepskipper::waitState, NULL);
    collisionType = COLLISION_UNK1;
    return 1;
}

bool Cheepskipper::updateMain()
{
    updateState(NULL);
    hitbox.x = bodyPosition.x - position.x + FX32(direction != RIGHT ? -4 : 4);
    hitbox.y = bodyPosition.y - position.y;
    activeCollider.config.rect.x = hitbox.x;
    activeCollider.config.rect.y = hitbox.y;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
    updateChildren();
    updateBlinking();
    if (!isInState(&Cheepskipper::waitState)) {
        Vec3 place(bodyPosition);
        Game::setPlayerLookAtPosition(place);
        Game::setPlayerLookingAtTarget(true);
    }
    if (bumpCooldown != 0)
        bumpCooldown--;
    return true;
}

void Cheepskipper::updateChildren()
{
    if (spawnPhase == 0)
        return;
    if (spawnTimer != 0) {
        spawnTimer--;
        return;
    }
    Actor* child = NULL;
    for (s32 i = 0; i < CHILD_COUNT; i++) {
        if (children[i] != NULL || childSpawned[i])
            continue;
        child = spawnChild(i);
        childGUIDs[i] = child->guid;
        children[i] = ProcessManager::getObjectByID(childGUIDs[i]);
        childSpawned[i] = true;
        if (i == CHILD_COUNT - 1)
            spawnPhase = 0;
        break;
    }
    if (child == NULL)
        return;
    ((CheepskipperChild*)child)->bossGUID = guid;
    if (spawnPhase < 4) {
        spawnPhase++;
        spawnTimer = CHILD_DELAY;
    } else {
        spawnTimer = LAST_CHILD_DELAY;
    }
}

void Cheepskipper::endJump(s32 jumper)
{
    jumping[jumper] = false;
    if (turn < JUMPER_COUNT)
        return;
    const u8* order = jumpOrders[Net::getRandom() & 7];
    for (s32 i = 0; i < JUMPER_COUNT; i++)
        jumpOrder[i] = order[i];
    turn = 0;
    s32 delay = jumpDelays[getStage()];
    jumpTimer = Net::getRandom() % JUMP_DELAY_RANGE + delay;
}

bool Cheepskipper::waitsForTurn(s32 jumper)
{
    if (jumpTimer != 0) {
        jumpTimer--;
        return true;
    }
    if (jumper == jumpOrder[turn]) {
        bool busy = false;
        for (s32 i = 0; i < JUMPER_COUNT; i++) {
            if (i != jumper && jumping[i])
                busy = true;
        }
        if (!busy) {
            jumping[jumper] = true;
            turn++;
        }
        return busy;
    }
    // The turn of one that is gone is left out.
    s32 next = jumpOrder[turn];
    if (next < CHILD_COUNT && children[next] == NULL && childSpawned[next])
        turn++;
    if (turn >= JUMPER_COUNT)
        endJump(jumpOrder[turn]);           // past the end of the list
    return true;
}

void Cheepskipper::onChildGone(s32 child)
{
    if (child >= 0 && child < CHILD_COUNT) {
        childGUIDs[child] = 0;
        children[child] = NULL;
    }
    if (spawnPhase >= 4)
        spawnTimer = LAST_CHILD_DELAY;
}

Actor* Cheepskipper::spawnChild(s32 child)
{
    Vec3 place(spawnPosition.x, spawnPosition.y, CHILD_Z);
    Actor* actor = spawnActor(OBJECT_CHILD, child | CHILD_SETTING_HAS_BOSS, &place, NULL, NULL, NULL);
    jumping[child] = false;
    return actor;
}

bool Cheepskipper::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool Cheepskipper::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return patternAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_PATTERN), 0, model.texture);
}

bool Cheepskipper::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_PATTERN, false);
    CheepskipperChild::loadResources();
    BossKey::loadResources();
    return true;
}

Object* Cheepskipper::construct()
{
    return new Cheepskipper;
}
