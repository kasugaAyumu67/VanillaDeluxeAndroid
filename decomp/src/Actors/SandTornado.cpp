// ov086
#include "Actors/SandTornado.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_ANIMATION = 0x5CD,
    FILE_MODEL = 0x5CE,
    FILE_TEXTURE_ANIMATION = 0x5CF
};

enum { SFX_TORNADO = 0x67 };

enum { RISE_DELAY = 10 };                   // frames a player only goes around first

#define TILT 0x800
#define RISE_VELOCITY FX32(1)
#define EXIT_VELOCITY FX32(0.5)             // to the side the player goes to

const AcConfig SandTornado::acConfig = {
    { 0, FX32(56), FX32(64), FX32(56) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER), 0, 0, touchCallback
};

const ActorProfile SandTornado::profile = { SandTornado::construct, 0xE1, 0xBC, SandTornado::loadResources };

bool SandTornado::standState(void*)
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

bool SandTornado::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&SandTornado::standState, NULL);
    return (this->*updateFunction)(arg);
}

bool SandTornado::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    prevUpdateFunction = updateFunction;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool SandTornado::updateMain()
{
    updateState(NULL);
    model.update();
    textureAnimation.update();
    destroyInactive(0);
    Vec3 place(position.x, position.y + FX32(96), position.z);
    SND::playSFXContinuous(SFX_TORNADO, &place);
    return true;
}

s32 SandTornado::onRender()
{
    MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    MTX::rotateX(Game::modelMatrix, rotation.x + TILT);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    model.drawAt(Game::modelMatrix, &scale);
    return 1;
}

s32 SandTornado::onCreate()
{
    if (!prepareResourcesSafe(0x80, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    position.z = FX32(256);
    unk4D8[0] = 0;
    unk4D8[1] = 0;
    NNS_G3dMdlSetMdlPolygonID(model.data, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(model.data, 1, 6);
    model.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    textureAnimation.init(0, FrameCtrl::LOOPING, FX32(0.5), 0);
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    return 1;
}

bool SandTornado::onPrepareResources()
{
    void* modelFile = FS::Cache::getFile(FILE_MODEL);
    if (!model.create(modelFile, FS::Cache::getFile(FILE_ANIMATION), 0, 0, 0))
        return false;
    return textureAnimation.createCtrl(&model.renderObj, FS::Cache::getFile(FILE_TEXTURE_ANIMATION), 0, model.texture);
}

SandTornado::~SandTornado()
{
}

SandTornado::SandTornado()
{
}

void SandTornado::touchCallback(ActiveCollider& self, ActiveCollider& other)
{
    if (other.owner->actorType != ACTOR_PLAYER)
        return;
    Player& player = *(Player*)other.owner;
    if (player.isMega())
        return;
    if (!player.isControllable() && player.constrainedMovement != PlayerBase::CONSTRAINED_TORNADO)
        return;

    // Seen from the side: spin.radius is how far the circle goes to the left and right.
    const Vec3& place = self.owner->position;
    SpinState& spin = player.spinState;
    spin.enable = true;
    if (!spin.spinning) {
        fx32 distance = player.position.x - place.x;
        spin.spinning = true;
        spin.radius = distance;
        spin.rotationTimer = 0;
        spin.unk1E = RISE_DELAY;
        spin.position = place;
        spin.direction = distance < 0 ? 1 : 0;
        player.doTornadoWhirl();
    } else {
        spin.rotationTimer += 0x800;
        Math::lerpFx32(spin.radius, 0, FX32(0.5), FX32(0.0625), FX32(2));
    }
    fx32 lastX = player.position.x;
    player.position.x = place.x + FX_Mul(spin.radius, FX_Cos(spin.rotationTimer));
    spin.exitVelocity = player.position.x - lastX < 0 ? -EXIT_VELOCITY : EXIT_VELOCITY;
    if (Math::tick(spin.unk1E) == 0)
        player.velocity.y = RISE_VELOCITY;
}

bool SandTornado::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    FS::Cache::loadFile(FILE_ANIMATION, false);
    FS::Cache::loadFile(FILE_TEXTURE_ANIMATION, false);
    return true;
}

Object* SandTornado::construct()
{
    return new SandTornado;
}
