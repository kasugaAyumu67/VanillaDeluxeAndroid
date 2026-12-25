// ov054
#include "Actors/DonutLift.hpp"
#include "Actors/Timer.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteList.hpp"
#include "Physics/CollisionMgr.hpp"

GXOamAttr DonutLift::sprite[] = {
    LAST_SPRITE(-8, -8, SPRITE_16X16 | SPRITE_256_COLORS, 0, 0)
};

static GXOamAttr pictureSprites[] = {
    LAST_SPRITE(-16, 0, SPRITE_32X16 | SPRITE_256_COLORS, 0, 3)
};

GXOamAttr* WideDonutLift::picture = pictureSprites;
GXOamAttr* DonutLift::picture = DonutLift::sprite;

#define REPLACE_WITH_DONUT 9                // StageLayout::Replacement

#define FALL_SPEED FX32(-2)
#define FALL_ACCEL FX32(-0.1875)

#define COUNTDOWN 112                       // frames
#define SHAKES_FROM 80
#define FALLS_AT 64
#define FRAMES_WITHOUT_PLAYER 4

#define WIDE_COUNTDOWN 11

const DonutLift::StateFunction DonutLift::sMain = &DonutLift::mainState;
const ActorProfile DonutLift::profile = { DonutLift::construct, 0x47, 0x53, NULL };
const ColliderInfo DonutLift::colliderInfo = {
    FX32(-8), FX32(16), FX32(8), FX32(8), DonutLift::topColliderCallback, NULL, NULL
};

const WideDonutLift::StateFunction WideDonutLift::sMain = &WideDonutLift::mainState;
const ActorProfile WideDonutLift::profile = { WideDonutLift::construct, 0x48, 0x54, NULL };
const ColliderInfo WideDonutLift::colliderInfo = { FX32(-16), FX32(16), FX32(16), FX32(8), NULL, NULL, NULL };

s32 DonutLift::onDestroy()
{
    collider.unlink();
    return 1;
}

void DonutLift::updateAnimation()
{
}

s32 DonutLift::onRender()
{
    OAM::drawSprite(picture, position.x + offsetX, position.y + FX32(8), OAM::PRIORITY_1, 0, 0, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
    return 1;
}

bool DonutLift::updateMain()
{
    countDown(fallCountdown);
    updateState();
    collider.updatePosition();
    topTouchPlayerID[0] = -1;
    topTouchPlayerID[1] = -1;
    destroyInactive(0);
    return true;
}

s32 DonutLift::onCreate()
{
    position.x += FX32(8);
    position.y -= FX32(16);
    lastPosition = position;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale = scale;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.updateFlag = Collider::SKIP_SIDES | Collider::SKIP_BOTTOM | Collider::TILES_FIRST;
    collider.link();
    topTouchPlayerID[0] = -1;
    topTouchPlayerID[1] = -1;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    accelV = 0;
    destroyCountdown = FRAMES_WITHOUT_PLAYER;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 16;
    renderSize.y = 16;
    switchState(sMain);
    DonutLift::onRender();                  // the tile is gone in this frame already
    return 1;
}

bool DonutLift::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        fallCountdown = COUNTDOWN;
        offsetX = 0;
    }
    else if (updateStep != -1) {
        tryTileSwap();
        updateVerticalVelocity();
        applyMovement();
        if (fallCountdown < SHAKES_FROM) {
            if (fallCountdown == FALLS_AT) {
                accelV = FALL_ACCEL;
                offsetX = 0;
            }
            if (accelV == 0) {
                if (Game::actorTimer & 2)
                    offsetX ^= FX32(1);
            }
            else {
                if (!updateLiquidPhysics(position, FALL_ACCEL))
                    targetVelocity.y = FALL_SPEED;
                checkLiquidCollision(position, lastPosition, liquidWaveLevel, true);
            }
        }
    }
    return true;
}

void DonutLift::tryTileSwap()
{
    if (topTouchPlayerID[0] >= 0 || topTouchPlayerID[1] >= 0)
        destroyCountdown = FRAMES_WITHOUT_PLAYER;
    if (topTouchPlayerID[0] != -1 || topTouchPlayerID[1] != -1 || accelV != 0)
        return;
    if (destroyCountdown != 0) {
        destroyCountdown--;
        return;
    }
    Stage::stageLayout->changeTile(TILE_PIXEL(position.x - FX32(8)), TILE_PIXEL_UP(position.y + FX32(16)), REPLACE_WITH_DONUT);
    Base::destroy();
}

void DonutLift::topColliderCallback(StageActor& self, StageActor& other)
{
    DonutLift& lift = (DonutLift&)self;
    if (other.actorType != ACTOR_PLAYER)
        return;
    lift.topTouchPlayerID[other.linkedPlayerID] = other.linkedPlayerID;
    lift.destroyCountdown = FRAMES_WITHOUT_PLAYER;
}

void DonutLift::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool DonutLift::switchState(const StateFunction& function)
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

Object* DonutLift::construct()
{
    return new DonutLift;
}

s32 WideDonutLift::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 WideDonutLift::onRender()
{
    OAM::drawSprite(picture, position.x + offsetX, position.y + FX32(16), OAM::PRIORITY_1, 0, 0, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
    return 1;
}

bool WideDonutLift::updateMain()
{
    countDown(fallCountdown);
    updateState();
    collider.updatePosition();
    topTouchPlayerID[0] = -1;
    topTouchPlayerID[1] = -1;
    destroyInactive(0);
    return true;
}

s32 WideDonutLift::onCreate()
{
    position.x += FX32(16);
    position.y -= FX32(16);
    lastPosition = position;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    colliderScale = scale;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.updateFlag = Collider::SKIP_SIDES | Collider::SKIP_BOTTOM;
    collider.link();
    activeSize.x = 32;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 32;
    renderSize.y = 16;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    targetVelocity.x = 0;
    targetVelocity.y = FALL_SPEED;
    targetVelocity.z = 0;
    accelV = 0;
    topTouchPlayerID[0] = -1;
    topTouchPlayerID[1] = -1;
    switchState(sMain);
    WideDonutLift::onRender();
    return 1;
}

bool WideDonutLift::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        offsetX = 0;
        fallCountdown = WIDE_COUNTDOWN;
    }
    else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        if (fallCountdown != 0) {
            if (fallCountdown == 1) {
                accelV = FALL_ACCEL;
                offsetX = 0;
            }
            else if (accelV == 0 && Game::actorTimer & 2) {
                offsetX ^= FX32(1);
            }
        }
        else {
            if (!updateLiquidPhysics(position, FALL_ACCEL))
                targetVelocity.y = FALL_SPEED;
            checkLiquidCollision(position, lastPosition, liquidWaveLevel, true);
        }
    }
    return true;
}

void WideDonutLift::updateState()
{
    if (updateFunction == NULL)
        switchState(sMain);
    (this->**updateFunction)();
}

bool WideDonutLift::switchState(const StateFunction& function)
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

Object* WideDonutLift::construct()
{
    return new WideDonutLift;
}
