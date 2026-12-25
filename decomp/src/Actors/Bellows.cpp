// ov059
#include "Actors/Bellows.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_BELLOWS_MODEL = 0x5A0 };

enum {
    SFX_BELLOWS_PRESSED = 0x1BF,
    SFX_BELLOWS_RISE = 0x1C0
};

enum {                                      // of the model
    NODE_MIDDLE = 2,
    NODE_TOP
};

#define BELLOWS_HEIGHT FX32(32)
#define PRESSED_HEIGHT FX32(16)
#define HALF_WIDTH FX32(15)
#define ENDS_HEIGHT FX32(8)                 // what doesn't get lower

#define MIN_SPEED FX32(0.125)               // they move by a part of what is left and this
#define MAX_SPEED FX32(2)

const ActorProfile Bellows::profile = { Bellows::construct, 0xCB, 0xFA, Bellows::loadResources };

void Bellows::setModelCallback(NNSG3dSbcCallBackFunc function)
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
void Bellows::modelCallback(NNSG3dRS* rs)
{
    if (rs->c[1] == NODE_MIDDLE) {
        Bellows* bellows = (Bellows*)rs->pRenderObj->ptrUser;
        if (bellows != NULL)
            scaleNode(rs, bellows->heightScale);
    }
    // Its scale is undone for what is in it.
    if (rs->c[1] == NODE_TOP) {
        Bellows* bellows = (Bellows*)rs->pRenderObj->ptrUser;
        if (bellows != NULL)
            scaleNode(rs, bellows->heightScaleInv);
    }
}

void Bellows::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

s32 Bellows::onDestroy()
{
    Particle::Handler::createBigSmokePuff(Vec3(position.x, position.y + FX32(8), position.z));
    collider.unlink();
    return 1;
}

s32 Bellows::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

bool Bellows::updateMain()
{
    updateLoad();
    updateState();
    collider.updatePosition();
    return true;
}

s32 Bellows::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    viewOffset.x = 0;
    viewOffset.y = 16;
    activeSize.x = 32;
    activeSize.y = 32;
    renderSize.x = 32;
    renderSize.y = 32;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    collider.initEx(this, -HALF_WIDTH, BELLOWS_HEIGHT, HALF_WIDTH, 0, NULL, NULL, NULL, TILE_EMPTY, LAYER_FRONT, NULL);
    collider.link();
    pumpFlags = 0;
    load = LOAD_NONE;
    heightScale = FX32(1);
    heightScaleInv = FX32(1);
    setModelCallback(modelCallback);
    setModelOwner(this);
    updateFunction = NULL;
    switchState(&Bellows::startState, NULL);
    return 1;
}

bool Bellows::riseState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        SND::playSFX(SFX_BELLOWS_RISE, &position);
    } else if (updateStep != -1) {
        fx32 height = collider.originPoint.y;
        height += Math::atMost(((BELLOWS_HEIGHT - height) >> 2) + MIN_SPEED, MAX_SPEED);
        height = Math::atMost(height, BELLOWS_HEIGHT);
        setHeight(height);
        if (height == BELLOWS_HEIGHT)
            switchState(&Bellows::waitState, NULL);
    }
    return true;
}

bool Bellows::pressedState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        SND::playSFX(SFX_BELLOWS_PRESSED, &position);
    } else if (updateStep != -1) {
        fx32 height = collider.originPoint.y;
        height += Math::atLeast(((PRESSED_HEIGHT - height) >> pressSlowness) - MIN_SPEED, -MAX_SPEED);
        height = Math::atLeast(height, PRESSED_HEIGHT);
        setHeight(height);
        if (height == PRESSED_HEIGHT && load == LOAD_NONE)
            switchState(&Bellows::riseState, NULL);
    }
    return true;
}

bool Bellows::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        setHeight(BELLOWS_HEIGHT);
    } else if (updateStep != -1) {
        switch (load) {
        case LOAD_PLAYER:
            pumpFlags |= PUMPED;
            pressSlowness = 2;
            switchState(&Bellows::pressedState, NULL);
            break;
        case LOAD_GROUND_POUND:
            pumpFlags |= PUMPED_HARD;
            pressSlowness = 0;
            switchState(&Bellows::pressedState, NULL);
            break;
        }
    }
    return true;
}

bool Bellows::startState(void*)
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        switchState(&Bellows::waitState, NULL);
    return true;
}

void Bellows::setHeight(fx32 height)
{
    Vec2 topLeft(collider.originPoint.x, height);
    Vec2 bottomRight(collider.endPoint.x, collider.endPoint.y);
    collider.initRect(topLeft, bottomRight, NULL);
    updateHeightScale(height);
}

void Bellows::updateHeightScale(fx32 height)
{
    heightScale = FX_Mul(Math::atLeast(height - ENDS_HEIGHT, FX32(1)), FX32(1) / 24);
    heightScaleInv = FX_Inv(heightScale);
}

Bellows::Load Bellows::updateLoad()
{
    Load newLoad = LOAD_NONE;
    for (const CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL;
            manager = manager->next[Collider::SIDE_TOP]) {
        if (manager->owner == NULL || manager->owner->actorType != ACTOR_PLAYER)
            continue;
        const Player* player = static_cast<const Player*>(manager->owner);
        if (player->actionFlag & Player::ACTION_GROUND_POUNDING) {
            newLoad = LOAD_GROUND_POUND;
            break;
        }
        newLoad = LOAD_PLAYER;
    }
    load = newLoad;
    return newLoad;
}

bool Bellows::updateState()
{
    return (this->*updateFunction)(NULL);
}

bool Bellows::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool Bellows::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_BELLOWS_MODEL), 0, 0);
}

bool Bellows::loadResources()
{
    FS::Cache::loadFile(FILE_BELLOWS_MODEL, false);
    return true;
}

Object* Bellows::construct()
{
    return new Bellows;
}
