// ov087
#include "Actors/Whirlpool.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x610,
    FILE_MODEL = 0x611,
    FILE_TEXTURE_ANIMATION = 0x612
};

enum { SFX_WHIRLPOOL = 0x9C };

enum {
    SPIN_TIME = 210,                        // once a player has seen it
    REST_TIME = 240
};

#define SIZE FX32(1.125)
#define SIZE_RESTING FX32(0.125)
#define ANIMATION_SPEED FX32(0.5)

// It pulls inside a funnel.
#define FUNNEL_HALF_WIDTH FX32(24)          // at the bottom
#define FUNNEL_SLOPE FX32(0.3125)
#define PULL_TO_CENTER FX32(0.875)
#define PULL_DOWN FX32(-1.6875)
#define PULL_DOWN_NEAR FX32(-3)
#define NEAR_HEIGHT FX32(16)

const FxRect Whirlpool::visibleBox = { 0, FX32(48), FX32(16), FX32(48) };
const AcConfig Whirlpool::acConfig = {
    { 0, FX32(80), FX32(80), FX32(144) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_CHASER), 0, 0,
    activeCallback
};

const ActorProfile Whirlpool::profile = { construct, 0xE2, 0xBD, loadResources };

bool Whirlpool::growState(void* arg)
{
    if (updateStep == -1)
        return true;
    if (updateStep == 0) {
        updateStep++;
        visible = true;
    } else {
        playSpinSFX();
        bool grown = Math::lerpFx32(scale.x, SIZE, FX32(0.125), FX32(1), 0x10) == 0;
        scale.z = scale.x;
        scale.y = scale.z;
        if (grown)
            switchState(&Whirlpool::spinState, NULL);
    }
    return true;
}

bool Whirlpool::restState(void* arg)
{
    if (updateStep == -1)
        return true;
    if (updateStep == 0) {
        updateStep++;
        activeCollider.unlink();
        timer = REST_TIME;
    } else if (updateStep == 1) {
        bool shrunk = Math::lerpFx32(scale.x, vanishes ? 0 : SIZE_RESTING, FX32(0.125), FX32(1), 0x10) == 0;
        scale.z = scale.x;
        scale.y = scale.z;
        if (shrunk) {
            updateStep++;
            if (vanishes)
                visible = false;
        }
    } else if (Math::tick(timer) == 0) {
        switchState(&Whirlpool::growState, NULL);
    }
    return true;
}

bool Whirlpool::spinState(void* arg)
{
    if (updateStep == -1)
        return true;
    if (updateStep == 0) {
        updateStep++;
        timer = SPIN_TIME;
        activeCollider.link();
        return true;
    }
    if (updateStep == 1) {
        bool hiddenFromMario = Stage::isOutsideCamera(position, visibleBox, 0);
        bool hiddenFromLuigi = Stage::isOutsideCamera(position, visibleBox, 1);
        if (!hiddenFromMario || !hiddenFromLuigi)
            updateStep++;
    } else if (Math::tick(timer) == 0) {
        switchState(&Whirlpool::restState, NULL);
        return true;
    }
    playSpinSFX();
    return true;
}

void Whirlpool::playSpinSFX() const
{
    Vec3 middle(position.x, position.y + FX32(96), position.z);
    SND::playSFXContinuous(SFX_WHIRLPOOL, &middle);
}

bool Whirlpool::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&Whirlpool::spinState, NULL);
    return (this->*updateFunction)(arg);
}

bool Whirlpool::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    lastUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool Whirlpool::updateMain()
{
    updateState(NULL);
    model.update();
    textureAnimation.update();
    destroyInactive(0);
    return true;
}

s32 Whirlpool::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x + 0x800);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return true;
}

s32 Whirlpool::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = SIZE;
    scale.y = SIZE;
    scale.z = SIZE;
    position.z = FX32(256);
    NNS_G3dMdlSetMdlPolygonID(model.data, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(model.data, 1, 6);
    model.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    textureAnimation.init(0, FrameCtrl::LOOPING, ANIMATION_SPEED, 0);
    vanishes = settings & SETTING_VANISHES;
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    return true;
}

bool Whirlpool::onPrepareResources()
{
    void* file = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(file, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return textureAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_TEXTURE_ANIMATION), 0, model.texture);
}

Whirlpool::~Whirlpool()
{
}

Whirlpool::Whirlpool() : updateFunction(NULL), lastUpdateFunction(NULL)
{
}

void Whirlpool::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    Player& player = *static_cast<Player*>(other.owner);
    if (player.isMega()) {
        self.collidedGroups &= ~AC_BIT(GROUP_PLAYER);
        return;
    }
    const Vec3& bottom = self.owner->position;
    fx32 distance = player.position.x - bottom.x;
    fx32 height = player.position.y - bottom.y;
    fx32 halfWidth = height > 0 ? FX_Mul(height, FUNNEL_SLOPE) + FUNNEL_HALF_WIDTH : FUNNEL_HALF_WIDTH;
    if (MATH_ABS(distance) > halfWidth) {
        self.collidedGroups &= ~AC_BIT(GROUP_PLAYER);
        return;
    }
    player.accel.x = player.position.x < bottom.x ? PULL_TO_CENTER : -PULL_TO_CENTER;
    player.accel.y = height < NEAR_HEIGHT ? PULL_DOWN_NEAR : PULL_DOWN;
    player.accel.z = 0;
}

bool Whirlpool::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_TEXTURE_ANIMATION, false);
    return true;
}

Object* Whirlpool::construct()
{
    return new Whirlpool;
}
