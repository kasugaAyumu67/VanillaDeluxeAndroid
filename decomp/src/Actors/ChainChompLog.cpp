// ov057
#include "Actors/ChainChompLog.hpp"
#include "Actors/ChainChomp.hpp"
#include "Actors/Coin.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectMemory.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"

enum { FILE_LOG_TEXTURE = 0x5FE };

enum {
    OBJECT_CHAIN_CHOMP = 0x2D,
    OBJECT_COIN = 0x42
};

#define SINK_SPEED FX32(2)

const ActorProfile ChainChompLog::profile = { construct, 0x2C, 0x3A, loadResources };

void ChainChompLogRenderer::render(const Vec3& position, fx32 height)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale);
    TextureHelper::bindTexture(texInfo);
    fx16 top = height >> 6;                             // vertices are in units of 64 pixels
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(FX32(-0.125), top, 0);
    G3_TexCoord(0, height);
    G3_VtxXY(FX32(-0.125), 0);
    G3_TexCoord(FX32(16), height);
    G3_VtxXY(FX32(0.125), 0);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(FX32(0.125), top);
    G3_End();
}

void ChainChompLogRenderer::create()
{
    TextureHelper::setupTexture(texture, texInfo, 0, 0, 0);
}

bool ChainChompLogRenderer::prepareTexture()
{
    return texture.load(FS::Cache::getFile(FILE_LOG_TEXTURE));
}

void ChainChompLogRenderer::loadTexture()
{
    FS::Cache::loadFile(FILE_LOG_TEXTURE, false);
}

ChainChompLog::~ChainChompLog()
{
}

s32 ChainChompLog::onDestroy()
{
    if (activeState == ACTIVE)
        despawnChainChomps();
    else if (activeState == DESTROYED)
        releaseChainChomps();
    collider.unlink();
    return true;
}

s32 ChainChompLog::onRender()
{
    Vec3 place(position);
    place.x &= ~(FX32(1) - 1);
    place.y &= ~(FX32(1) - 1);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    log.render(place, currentHeight);
    return true;
}

bool ChainChompLog::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState();
    collider.updatePosition();
    return true;
}

s32 ChainChompLog::onCreate()
{
    activeState = INACTIVE;
    u32 damage = ObjectMemory::load(position.x, position.y) & MEMORY_DAMAGE;
    if (damage >= GROUND_POUNDS)
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    activeState = ACTIVE;
    damageLevel = damage;
    activeSize.x = 248;
    activeSize.y = 140;
    viewOffset.x = 0;
    viewOffset.y = 54;
    renderSize.x = 16;
    renderSize.y = 108;
    u32 count = settings & SETTING_CHAIN_CHOMPS;
    if (count > CHAIN_CHOMP_MAX)
        OS_Terminate();
    spawnChainChomps(count);
    fx32 height = FX32(49) - FX32(16) * damage;
    currentHeight = height;
    targetHeight = height;
    log.create();
    collider.initEx(this, FX32(-7), height, FX32(6), FX32(-15), NULL, NULL, NULL, 0, LAYER_FRONT, NULL);
    collider.link();
    updateFunction = NULL;
    switchState(&ChainChompLog::mainState);
    return true;
}

bool ChainChompLog::poundedState()
{
    if (updateStep == 0) {
        updateStep++;
        if (damageType != DAMAGE_NORMAL)
            targetHeight = FX32(1);
        else
            targetHeight -= FX32(16);
    } else if (updateStep != -1) {
        currentHeight -= SINK_SPEED;
        updateColliderRect();
        if (currentHeight <= targetHeight) {
            currentHeight = targetHeight;
            updateColliderRect();
            u32 damage = damageType != DAMAGE_NORMAL ? GROUND_POUNDS : damageLevel + 1;
            damage &= MEMORY_DAMAGE;
            damageLevel = damage;
            ObjectMemory::store(position.x, position.y,
                                (u16)((ObjectMemory::load(position.x, position.y) & ~MEMORY_DAMAGE) | damage));
            if (damage < GROUND_POUNDS) {
                switchState(&ChainChompLog::mainState);
            } else {
                activeState = DESTROYED;
                for (s32 i = 0; i < 3; i++)
                    spawnActor(OBJECT_COIN, Coin::TYPE_JUMPING_HIGH, &position, NULL, NULL, NULL);
                Base::destroy();
                if (objectSpawnFlags != NULL)
                    *objectSpawnFlags = 0;
            }
        }
    }
    return true;
}

bool ChainChompLog::mainState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        switch (checkPlayerGroundPounding()) {
        case NORMAL_GROUND_POUND:
            damageType = DAMAGE_NORMAL;
            switchState(&ChainChompLog::poundedState);
            break;
        case MEGA_GROUND_POUND:
            damageType = DAMAGE_MEGA;
            switchState(&ChainChompLog::poundedState);
            break;
        default:
            break;
        }
    }
    return true;
}

void ChainChompLog::updateColliderRect()
{
    Vec2 topLeft(collider.originPoint.x, currentHeight);
    Vec2 bottomRight(collider.endPoint.x, collider.endPoint.y);
    collider.initRect(topLeft, bottomRight, NULL);
}

ChainChompLog::GroundPoundType ChainChompLog::checkPlayerGroundPounding() const
{
    for (const CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL;
            manager = manager->next[Collider::SIDE_TOP]) {
        if (manager->owner == NULL || manager->owner->actorType != ACTOR_PLAYER)
            continue;
        const Player& player = *static_cast<const Player*>(manager->owner);
        if (player.actionFlag & Player::ACTION_GROUND_POUNDING)
            return player.isMega() ? MEGA_GROUND_POUND : NORMAL_GROUND_POUND;
    }
    return NO_GROUND_POUND_HIT;
}

void ChainChompLog::releaseChainChomps()
{
    for (u32* guid = chainChompGUIDs; guid < chainChompGUIDs + chainChompCount; guid++) {
        if (*guid == 0)
            continue;
        ChainChomp* chainChomp = (ChainChomp*)ProcessManager::getObjectByID(*guid);
        if (chainChomp != NULL)
            chainChomp->release();
        *guid = 0;
    }
}

void ChainChompLog::despawnChainChomps()
{
    for (u32* guid = chainChompGUIDs; guid < chainChompGUIDs + chainChompCount; guid++) {
        if (*guid == 0)
            continue;
        ChainChomp* chainChomp = (ChainChomp*)ProcessManager::getObjectByID(*guid);
        if (chainChomp != NULL)
            chainChomp->despawn();
        *guid = 0;
    }
}

void ChainChompLog::spawnChainChomps(u32 count)
{
    chainChompCount = count;
    Vec3 place(position);
    place.z = FX32(129);
    for (u32* guid = chainChompGUIDs; guid < chainChompGUIDs + chainChompCount; guid++) {
        Actor* chainChomp = spawnActor(OBJECT_CHAIN_CHOMP, 0, &place, NULL, NULL, NULL);
        *guid = chainChomp != NULL ? chainChomp->guid : 0;
    }
}

void ChainChompLog::updateState()
{
    (this->*updateFunction)();
}

bool ChainChompLog::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

bool ChainChompLog::onPrepareResources()
{
    return log.prepareTexture();
}

bool ChainChompLog::loadResources()
{
    ChainChompLogRenderer::loadTexture();
    ChainChomp::loadResources();
    return true;
}

Object* ChainChompLog::construct()
{
    return new ChainChompLog;
}
