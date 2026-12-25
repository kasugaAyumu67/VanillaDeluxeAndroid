// ov100
#include "Actors/FlipFence.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Player/PlayerSounds.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_LARGE_FRAME = 0x52E,
    FILE_SMALL_FRAME = 0x545,
    FILE_SMALL_PANEL = 0x55A
};

enum {
    OBJECT_LARGE_FLIP_FENCE = 0x30,
    OBJECT_FENCE_KOOPA = 0x60,
    OBJECT_AMP = 0x6E
};

enum { SFX_FENCE_TURN_LARGE = 0xF4 };

const s16 FlipFence::largeSpeeds[2] = { 0x200, -0x200 };
const s16 FlipFence::smallSpeeds[2] = { 0x600, -0x600 };
const fx32 FlipFence::entityDepths[2] = { FX32(7), FX32(20) };
const AcConfig FlipFence::smallCollider = {
    { 0, FX32(-4), FX32(18), FX32(18) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY), 0, 0,
    FlipFence::activeCallback
};
const AcConfig FlipFence::largeCollider = {
    { 0, 0, FX32(96), FX32(32) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY), 0, 0,
    FlipFence::activeCallback
};
const ActorProfile LargeFlipFence::profile = {
    LargeFlipFence::construct, OBJECT_LARGE_FLIP_FENCE, 0x3E, FlipFence::loadResources
};
const ActorProfile FlipFence::profile = { FlipFence::construct, 0x2F, 0x3D, FlipFence::loadResources };

const FlipFence::StateFunction FlipFence::sWaitState = &FlipFence::waitState;
const FlipFence::StateFunction FlipFence::sTurnState = &FlipFence::turnState;

static inline s16 getSize(s16 angle) { return angle < 0 ? -angle : angle; }

// The stage's pictures are a pixel off while the zoom changes.
inline Vec3 FlipFence::getPicturePosition(const Vec3& position, s32 playerID)
{
    Vec3 place = position;
    if (Stage::cameraZoom[playerID] != Stage::lastCameraZoom[playerID]) {
        place.x += FX32(1);
        place.y -= FX32(1);
    }
    return place;
}

inline void FlipFence::addTurn(s16 speed)
{
    angle += speed;
    rotation.y += speed;
    turned += getSize(speed);
}

inline bool FlipFence::hasTurned() const
{
    if (isLarge)
        return (u16)getSize(angle) >= 0x8000;
    return (u32)turned >= 0x8000;
}

inline void FlipFence::updatePlayer(s32 playerID)
{
    if (!playerTurns[playerID])
        return;
    if (isLarge) {
        Vec3 seen;
        largePanel.transformPosition(Vec3(playerX[playerID], playerY[playerID], playerZ[playerID]), seen);
        seen.x += center.x;
        seen.y += center.y;
        seen.z += center.z;
        Player* player = Game::getPlayer(playerID);
        player->setPerspectivePosition(angle, getPerspectiveScale(playerX[playerID], rotation.y), seen);
    } else {
        Player* player = Game::getPlayer(playerID);
        player->rotateWithFence(angle, getPerspectiveScale(playerX[playerID], rotation.y), 0);
    }
}

s32 FlipFence::onDestroy()
{
    return 1;
}

void FlipFence::onCleanupResources()
{
}

s32 FlipFence::onRender()
{
    s8 playerID = Game::getLocalPlayer()->linkedPlayerID;
    if (isLarge) {
        largePanel.render(position);
    } else {
        Vec3 place = getPicturePosition(position, playerID);
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateY(Game::modelMatrix, rotation.y);
        MTX::rotateZ(Game::modelMatrix, rotation.z);
        panel.matrix = Game::modelMatrix;
        panel.draw(&scale);
    }
    Vec3 place = getPicturePosition(framePosition, playerID);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    frame.matrix = Game::modelMatrix;
    frame.draw(&scale);
    return 1;
}

s32 FlipFence::onUpdate()
{
    updateState();
    if (isLarge)
        largePanel.computeVertices();
    destroyInactive(0);
    playerTouches[0] = -1;
    playerTouches[1] = -1;
    for (s32 i = 0; i < MAX_ENTITIES; i++)
        touchingGUIDs[i] = 0;
    touchingCount = 0;
    return 1;
}

s32 FlipFence::onCreate()
{
    isLarge = id == OBJECT_LARGE_FLIP_FENCE;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!isLarge) {
        activeCollider.init(this, smallCollider, LAYER_ANY);
    } else {
        largePanel.init(0);
        activeCollider.init(this, largeCollider, LAYER_ANY);
    }
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = 0;
    framePosition = position;
    framePosition.z -= FX32(4);
    playerTouches[0] = -1;
    playerTouches[1] = -1;
    playerTurns[0] = false;
    playerTurns[1] = false;
    turning = false;
    touchingCount = 0;
    activeCollider.link();
    switchState(sWaitState);
    return 1;
}

bool FlipFence::onPrepareResources()
{
    if (!isLarge) {
        if (!panel.create(FS::Cache::getFile(FILE_SMALL_PANEL), 0, 0))
            return false;
        return frame.create(FS::Cache::getFile(FILE_SMALL_FRAME), 0, 0);
    }
    if (!frame.create(FS::Cache::getFile(FILE_LARGE_FRAME), 0, 0))
        return false;
    return largePanel.setupTexture();
}

bool FlipFence::turnState()
{
    if (updateStep == 0) {
        updateStep++;
        angle = 0;
        turned = 0;
        if (isLarge)
            SND::playSFX(SFX_FENCE_TURN_LARGE, &position);
        else
            SND::playSFX(SFX_FENCE_TURN_SMALL, &position);
    } else if (updateStep != -1) {
        addTurn(isLarge ? largeSpeeds[turnDirection] : smallSpeeds[turnDirection]);
        if (isLarge)
            largePanel.rotation = angle;
        updatePlayers();
        updateEntities(angle);
        if (hasTurned()) {
            angle = 0x8000;
            turned = 0;
            endPlayerTurns();
            endEntityTurns(angle);
            rotation.y = getSize(rotation.y) >= 0x4000 ? 0x8000 : 0;
            switchState(sWaitState);
        }
    }
    return true;
}

void FlipFence::endPlayerTurns()
{
    if (playerTurns[0])
        Game::getPlayer(0)->endFenceTurn(angle);
    if (playerTurns[1])
        Game::getPlayer(1)->endFenceTurn(angle);
}

void FlipFence::updatePlayers()
{
    updatePlayer(0);
    updatePlayer(1);
}

void FlipFence::endEntityTurns(s16 angle)
{
    for (s32 i = 0; i < MAX_ENTITIES; i++) {
        if (turningGUIDs[i] != 0) {
            StageEntity* entity = (StageEntity*)ProcessManager::getObjectByID(turningGUIDs[i]);
            if (entity != NULL) {
                entity->rotation.y = angle + entityRotationY[i];
                entity->switchFenceLayer();
            }
        }
    }
    Stage::fenceFreezeFlag = false;
}

void FlipFence::updateEntities(s16 angle)
{
    for (s32 i = 0; i < MAX_ENTITIES; i++) {
        if (turningGUIDs[i] == 0)
            return;
        updateEntity(angle, i);
    }
}

void FlipFence::updateEntity(s16 angle, s32 index)
{
    StageEntity* entity = (StageEntity*)ProcessManager::getObjectByID(turningGUIDs[index]);
    if (entity == NULL)
        return;
    entity->rotation.y = angle + entityRotationY[index];
    if (isLarge) {
        Vec3 seen;
        largePanel.transformPosition(Vec3(entityX[index], entityY[index], entityZ[index]), seen);
        entity->position.x = center.x + seen.x;
        entity->position.y = center.y + seen.y;
        entity->position.z = center.z + seen.z;
    } else {
        fx32 sine = FX_Sin(angle);
        fx32 cosine = FX_Cos(angle);
        entity->position.x = center.x + (FX_Mul(cosine, entityX[index]) + FX_Mul(sine, entityZ[index]));
        entity->position.z = center.z + (FX_Mul(cosine, entityZ[index]) - FX_Mul(sine, entityX[index]));
    }
    fx32 size = getPerspectiveScale(entityX[index], rotation.y);
    entity->scale.x = size;
    entity->scale.y = size;
    entity->scale.z = size;
}

bool FlipFence::waitState()
{
    if (updateStep == 0) {
        updateStep++;
        turning = false;
        playerTurns[0] = false;
        playerTurns[1] = false;
    } else if (updateStep != -1) {
        beginTurn();
    }
    return true;
}

fx32 FlipFence::getPerspectiveScale(fx32 x, s16 angle)
{
    fx32 depth = FX_Mul(x, FX_Sin(-angle));
    fx32 factor = (depth >> 8) + FX32(1);
    if (factor > FX32(1))
        factor = (depth >> 7) + FX32(1);
    return factor;
}

void FlipFence::beginTurn()
{
    if (!turning)
        return;
    if (playerTouches[0] != -1)
        holdPlayer(0);
    if (playerTouches[1] != -1)
        holdPlayer(1);

    for (s32 i = 0; i < MAX_ENTITIES; i++)
        turningGUIDs[i] = 0;
    s32 count = 0;
    for (s32 i = 0; i < MAX_ENTITIES; i++) {
        if (touchingGUIDs[i] == 0)
            continue;
        StageEntity* entity = (StageEntity*)ProcessManager::getObjectByID(touchingGUIDs[i]);
        if (entity == NULL)
            continue;
        turningGUIDs[count] = touchingGUIDs[i];
        bool isAmp = entity->id == OBJECT_AMP;
        entity->position.z = entity->backLayer ? -entityDepths[isAmp] : entityDepths[isAmp];
        entityX[count] = entity->position.x - position.x;
        entityY[count] = entity->position.y - position.y;
        entityZ[count] = entity->position.z - position.z;
        entityRotationY[count] = entity->rotation.y;
        entity->fenceTurning();
        count++;
    }
    center = position;
    switchState(sTurnState);
}

void FlipFence::holdPlayer(s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    player->holdTurningFence(position);
    playerX[playerID] = player->position.x - position.x;
    playerY[playerID] = player->position.y - position.y;
    playerZ[playerID] = player->position.z - position.z;
    playerTurns[playerID] = true;
}

bool FlipFence::updateState()
{
    if (updateFunction == NULL)
        switchState(sWaitState);
    return (this->**updateFunction)();
}

bool FlipFence::switchState(const StateFunction& function)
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

bool FlipFence::loadResources()
{
    FS::Cache::loadFile(FILE_SMALL_PANEL, false);
    FS::Cache::loadFile(FILE_SMALL_FRAME, false);
    FS::Cache::loadFile(FILE_LARGE_FRAME, false);
    LargeFlipFenceRenderer::loadTexture();
    return true;
}

void FlipFence::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    FlipFence* fence = (FlipFence*)self.owner;
    StageActor* actor = other.owner;
    if (actor->actorType == ACTOR_PLAYER) {
        Player* player = (Player*)actor;
        if (!self.checkRectIntersection(player->activeCollider))
            return;
        fence->playerTouches[player->linkedPlayerID] = player->linkedPlayerID;
        if (fence->turning || !player->touchTurningFence())
            return;
        fx32 x = player->position.x - fence->position.x;
        if (!player->isInFrontOfFence())
            fence->turnDirection = x >= 0 ? TURNS_LEFT : TURNS_RIGHT;
        else
            fence->turnDirection = x >= 0 ? TURNS_RIGHT : TURNS_LEFT;
        fence->turning = true;
        Stage::fenceFreezeFlag = true;
    } else if (actor->actorType == ACTOR_STAGE_ENTITY) {
        if (!self.checkRectIntersection(other))
            return;
        if (other.owner->id == OBJECT_FENCE_KOOPA || other.owner->id == OBJECT_AMP) {
            fence->touchingGUIDs[fence->touchingCount] = other.owner->guid;
            fence->touchingCount++;
        }
    }
}

bool FlipFence::preUpdate()
{
    // It forgets the enemies on it when it doesn't move in this frame.
    if (!StageActor::preUpdate() || ((Stage::freezeFlag || freezeFlag) && !forceUpdate))
        touchingCount = 0;
    return StageEntity::preUpdate();
}

Object* LargeFlipFence::construct()
{
    return new LargeFlipFence;
}

Object* FlipFence::construct()
{
    return new FlipFence;
}
