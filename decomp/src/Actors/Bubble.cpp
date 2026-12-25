// ov110
#include "Actors/Bubble.hpp"
#include "Actors/Timer.hpp"
#include "Game/Stage.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Matrix.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_MODEL = 0x5F4 };
enum { SFX_PUSH = 0x15E };

#define SCALE_STEP FX32(0.25)

#define SLOW_WOBBLE FX32(0.0078125)
#define FAST_WOBBLE FX32(0.0625)
#define SMALL_WOBBLE FX32(1.125)
#define BIG_WOBBLE FX32(1.1875)

#define PUSH_SPEED FX32(1.4375)

enum {
    PUSH_TIME = 4,
    WOBBLE_TIME = 64,
    KEYS_BACK_TIME = 16                     // of WOBBLE_TIME is left when the players can steer again
};

const AcConfig Bubble::acConfig = {
    { 0, FX32(-2), FX32(28), FX32(28) }, GROUP_ENTITY, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_FIREBALL),
    AC_BIT(ATTACK_FIREBALL) | AC_BIT(ATTACK_STARMAN) | AC_BIT(ATTACK_ENTITY), 0, damagePlayerCallback
};

const Bubble::StateFunction Bubble::mainFunction = &Bubble::mainState;
const Bubble::StateFunction Bubble::growFunction = &Bubble::growState;
const Bubble::StateFunction Bubble::hiddenFunction = &Bubble::hiddenState;
const Bubble::StateFunction Bubble::shrinkFunction = &Bubble::shrinkState;

const ActorProfile Bubble::profile = { Bubble::construct, 0x7C, 0x8F, Bubble::loadResources };

s32 Bubble::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wiggleScale = scale;
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateY(Game::modelMatrix, angle.y);
    MTX::rotateX(Game::modelMatrix, angle.x);
    MTX::rotateZ(Game::modelMatrix, angle.z);
    model.drawAt(Game::modelMatrix, &wiggleScale);
    return 1;
}

bool Bubble::updateMain()
{
    updateState();
    destroyInactive(0);
    return true;
}

s32 Bubble::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    position.z = FX32(128);
    s32 shift = (settings & SETTING_SHIFT) >> 4;
    if (shift != 0) {
        if (settings & SETTING_RIGHT)
            position.x += shift * FX32(2);
        else
            position.x -= shift * FX32(2);
    }
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    activeCollider.init(this, acConfig, 0);
    activeCollider.shape = ActiveCollider::ROUND;
    activeCollider.link();
    rotationTranslation.x = 0;
    rotationTranslation.y = 0;
    renderOffset.x = 0;
    renderOffset.y = 0;
    alpha = 255;
    fogFlag = false;
    centerOffset.x = 0;
    centerOffset.y = 0;
    centerOffset.z = 0;
    touchingPlayers[0] = -1;
    touchingPlayers[1] = -1;
    if ((Stage::eventData[0] != 0 || Stage::eventData[1] != 0) && (Stage::spawningEvents & Stage::events) != 0)
        switchState(&hiddenFunction);
    else
        switchState(&mainFunction);
    return 1;
}

bool Bubble::onPrepareResources()
{
    return model.create(FS::Cache::getFile(FILE_MODEL), 0, 0);
}

bool Bubble::growState()
{
    if (updateStep == 0) {
        updateStep++;
        visible = true;
        scale.x = 0;
        scale.y = 0;
        scale.z = 0;
    } else if (updateStep == -1) {
        activeCollider.link();
    } else {
        scale.x += SCALE_STEP;
        if (scale.x >= FX32(1)) {
            scale.x = FX32(1);
            switchState(&mainFunction);
        }
        scale.y = scale.x;
        scale.z = scale.x;
    }
    return true;
}

bool Bubble::hiddenState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (hasEvents() && (eventMask & Stage::events) == 0)
            switchState(&growFunction);
    }
    return true;
}

bool Bubble::shrinkState()
{
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
    } else if (updateStep == -1) {
        visible = false;
    } else {
        scale.x -= SCALE_STEP;
        if (scale.x <= 0) {
            scale.x = 0;
            switchState(&hiddenFunction);
        }
        scale.y = scale.x;
        scale.z = scale.x;
    }
    return true;
}

bool Bubble::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        touched = false;
        wobbleTimer = 0;
        pushedPlayers[0] = -1;
        pushedPlayers[1] = -1;
        pushTimers[0] = 0;
        pushTimers[1] = 0;
        wobbleStep = Net::getRandomBelow(WOBBLE_STEP_COUNT);
        if (wobbleStep == WOBBLE_TALL_BACK) {
            scale.y = FX32(1.0625);
            scale.x = FX32(0.96875);
        }
        if (wobbleStep == WOBBLE_WIDE_BACK) {
            scale.y = FX32(0.96875);
            scale.x = FX32(1.0625);
        }
    } else if (updateStep != -1) {
        pushPlayers();
        if (touched) {
            countDown(wobbleTimer);
            if (wobbleTimer == 0) {
                touched = false;
                touchingPlayers[0] = -1;
                touchingPlayers[1] = -1;
                wobble(false);
            } else {
                wobble(true);
                if (wobbleTimer >= KEYS_BACK_TIME) {
                    if (touchingPlayers[0] >= 0)
                        Game::getPlayer(0)->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
                    if (touchingPlayers[1] >= 0)
                        Game::getPlayer(1)->subActionFlag |= PlayerBase::SUB_ACTION_RELEASE_KEYS;
                }
            }
        } else {
            wobble(false);
        }
        if (hasEvents() && (eventMask & Stage::events) != 0)
            switchState(&shrinkFunction);
    }
    return true;
}

// Gets taller and back, then wider and back.
void Bubble::wobble(BOOL fast)
{
    if (fast) {
        wobbleSpeed = FAST_WOBBLE;
    } else {
        if (wobbleSize > SMALL_WOBBLE)
            wobbleSize -= 8;
        else
            wobbleSize = SMALL_WOBBLE;
        if (wobbleSpeed > SLOW_WOBBLE)
            wobbleSpeed -= 4;
        else
            wobbleSpeed = SLOW_WOBBLE;
    }
    fx32 size = wobbleSize;
    if (wobbleStep == WOBBLE_TALLER) {
        scale.y += wobbleSpeed;
        scale.x -= wobbleSpeed >> 1;
        if (scale.y >= size)
            nextWobbleStep();
    } else if (wobbleStep == WOBBLE_TALL_BACK) {
        scale.y -= wobbleSpeed;
        scale.x += wobbleSpeed >> 1;
        if (scale.y <= FX32(1))
            nextWobbleStep();
    } else if (wobbleStep == WOBBLE_WIDER) {
        scale.x += wobbleSpeed;
        scale.y -= wobbleSpeed >> 1;
        if (scale.x >= size)
            nextWobbleStep();
    } else {
        scale.x -= wobbleSpeed;
        scale.y += wobbleSpeed >> 1;
        if (scale.x <= FX32(1)) {
            scale.x = FX32(1);
            scale.y = FX32(1);
            nextWobbleStep();
        }
    }
}

void Bubble::pushPlayers()
{
    if (pushedPlayers[0] >= 0)
        pushPlayer(0);
    if (pushedPlayers[1] >= 0)
        pushPlayer(1);
}

void Bubble::pushPlayer(s32 playerID)
{
    countDown(pushTimers[playerID]);
    if (pushTimers[playerID] == 0) {
        pushedPlayers[playerID] = -1;
        pushTimers[playerID] = 0;
        return;
    }
    Player* player = Game::getPlayer(pushedPlayers[playerID]);
    player->velH = pushVelocities[playerID].x;
    player->velocity.y = pushVelocities[playerID].y;
    touchingPlayers[playerID] = playerID;
    SND::playSFX(SFX_PUSH, &position);
}

void Bubble::onStarmanHit()
{
}

void Bubble::onFireballHit()
{
}

void Bubble::onBlockHit()
{
}

void Bubble::onStomped()
{
}

void Bubble::onMegaHit()
{
    Particle::Handler::createBigSmokePuff(Vec3(position));
    StageEntity::onMegaHit();
}

void Bubble::damagePlayer(ActiveCollider& self, Player& player)
{
    const StageActor& owner = *self.owner;
    Vec3 place(owner.position);
    Vec3 playerPlace(player.position);
    Vec3 playerCenter(player.centerOffset);
    Vec3 center(owner.centerOffset);
    Vec3 step = Vec3::sub(Vec3::add(place, center), Vec3::add(playerPlace, playerCenter));
    step.z = 0;
    step = normalizeSafe(step);
    step *= PUSH_SPEED;
    s8 playerID = player.linkedPlayerID;
    pushedPlayers[playerID] = playerID;
    pushTimers[playerID] = PUSH_TIME;
    pushVelocities[playerID].x = -step.x;
    pushVelocities[playerID].y = -step.y;
    touched = true;
    unk4D0 = 0;
    wobbleTimer = WOBBLE_TIME;
    wobbleSize = BIG_WOBBLE;
    unk4C4 = FAST_WOBBLE;
}

void Bubble::updateState()
{
    if (updateFunction == NULL)
        switchState(&mainFunction);
    (this->**updateFunction)();
}

bool Bubble::switchState(const StateFunction* function)
{
    if (updateFunction == function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

bool Bubble::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Object* Bubble::construct()
{
    return new Bubble;
}
