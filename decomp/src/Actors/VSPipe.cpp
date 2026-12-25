// ov010
#include "Actors/VSPipe.hpp"
#include "Game/Game.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Player/PlayerSounds.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

#define PIPE_HEIGHT FX32(48)
#define PIPE_LEAVE_TIME 180
#define PIPE_BLINK_TIME 60

const ActorProfile VSPipe::profile = { VSPipe::construct, 0x10B, 0x110, VSPipe::loadResources };

bool VSPipe::leaveState(void* arg)
{
    switch (updateStep) {
    case 0:
        updateStep++;
        timer = PIPE_LEAVE_TIME;
        break;
    case -1:
        break;
    default:
        if (Math::tick(timer) == 0)
            destroy();
        if (timer < PIPE_BLINK_TIME)
            visible = !(timer & 2);
        break;
    }
    return true;
}

bool VSPipe::riseState(void* arg)
{
    switch (updateStep) {
    case 0:
        updateStep++;
        break;
    case -1:
        break;
    case 1:
        updateStep++;
        SND::playSFX(SFX_VS_PIPE, &position);
        // fall through
    default:
        height += FX32(1);
        if (height > PIPE_HEIGHT) {
            height = PIPE_HEIGHT;
            switchState(&VSPipe::waitState, NULL);
            Game::setPlayerVSPipeState(linkedPlayerID, Game::PIPE_RISEN);
        }
        collider.originPoint.y = height;
        pipe.length = height;
        break;
    }
    return true;
}

bool VSPipe::waitState(void* arg)
{
    switch (updateStep) {
    case 0:
        updateStep++;
        break;
    case -1:
        break;
    default:
        if (Game::getPlayerVSPipeState(linkedPlayerID) == Game::PIPE_PLAYER_OUT)
            switchState(&VSPipe::leaveState, NULL);
        break;
    }
    return true;
}

bool VSPipe::updateState(void* arg)
{
    if (!isSet(updateFunction))
        switchState(&VSPipe::waitState, NULL);
    return (this->*updateFunction)(arg);
}

bool VSPipe::switchState(StateFunction function, void* arg)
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

s32 VSPipe::onUpdate()
{
    updateState(NULL);
    collider.updatePosition();
    playerOnTop = false;
    return 1;
}

s32 VSPipe::onRender()
{
    if (height == 0)
        return 1;
    Vec3 middle(position.x, position.y + (height >> 1), position.z);
    Vec3s angles(rotation);
    StageActor::wrapPosition(middle, &angles, true);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    pipe.render(middle, 0);
    return 1;
}

s32 VSPipe::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    height = 0;
    playerOnTop = false;
    collider.initEx((StageActor*)this, -FX32(16), height, FX32(15), 0, topCallback, NULL, NULL, 0, 0, NULL);
    collider.link();
    pipe.setup(height, PipeRenderer::GREEN, 0, PipeRenderer::END_EXIT, PipeRenderer::END_NONE, false);
    switchState(&VSPipe::riseState, NULL);
    return 1;
}

bool VSPipe::onPrepareResources()
{
    return pipe.setupTextures();
}

VSPipe::~VSPipe()
{
}

VSPipe::VSPipe() : updateFunction(NULL), lastUpdateFunction(NULL)
{
}

bool VSPipe::loadResources()
{
    PipeRenderer::loadTextures();
    return true;
}

void VSPipe::topCallback(StageActor& self, StageActor& other)
{
    VSPipe& pipe = (VSPipe&)(Actor&)self;
    const StageActor* rider = &other;
    if (rider != NULL && rider->actorType == ACTOR_PLAYER && rider->linkedPlayerID == pipe.linkedPlayerID)
        pipe.playerOnTop = true;
}

Object* VSPipe::construct()
{
    return new VSPipe();
}
