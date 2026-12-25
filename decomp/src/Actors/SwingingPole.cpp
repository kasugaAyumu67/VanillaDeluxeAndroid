// ov097
#include "Actors/SwingingPole.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Pad.hpp"
#include "System/Cache.hpp"
#include "System/Input.hpp"

enum {
    FILE_POLE_TEXTURE = 0x5F7,
    FILE_MODEL = 0x5FD
};

enum { WHEEL_NODE = 2 };

enum { TURN_TIME = 8 };

#define AMPLITUDE_MAX 0x3FFF
#define WHEEL_SPEED 0x400
#define POLE_TOP FX32(13)
#define POLE_END FX32(8)                    // the pole's picture is that much shorter: the rest is its lower end

const s16 SwingingPole::lineWheelSpeeds[2] = { -WHEEL_SPEED, WHEEL_SPEED };
const fx32 SwingingPole::lineSpeeds[2] = { FX32(0.5), FX32(-0.5) };

const ActorProfile SwingingPole::profile = { construct, 0xB8, 0xDF, loadResources };

void PoleRenderer::render(const Vec3& position, u16 angle)
{
    TextureHelper::beginRender(position, TextureHelper::vertexScale, angle);
    fx16 bottom = -length;
    TextureHelper::bindTexture(poleInfo);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(FX32(-0.0625), 0, 0);
    G3_DirectTexCoord(bottomLeftTexCoord);
    G3_VtxXY(FX32(-0.0625), bottom);
    G3_DirectTexCoord(bottomRightTexCoord);
    G3_VtxXY(FX32(0.0625), bottom);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(FX32(0.0625), 0);
    G3_End();

    fx16 end = bottom - FX32(0.125);
    TextureHelper::bindTexture(endInfo);
    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx(FX32(-0.0625), bottom, 0);
    G3_TexCoord(0, FX32(16));
    G3_VtxXY(FX32(-0.0625), end);
    G3_TexCoord(FX32(16), FX32(16));
    G3_VtxXY(FX32(0.0625), end);
    G3_TexCoord(FX32(16), 0);
    G3_VtxXY(FX32(0.0625), bottom);
    G3_End();
}

void PoleRenderer::create(fx32 length)
{
    setLength(length);
    setupTextures();
}

void PoleRenderer::setupTextures()
{
    TextureHelper::setupTexture(texture, poleInfo, GX_TEXREPEAT_T, 0, 0);
    TextureHelper::setupTexture(texture, endInfo, 0, 1, 1);
}

void PoleRenderer::setLength(fx32 length)
{
    u32 texCoordT = (u32)(u16)(length * 2 >> 8) << 16;
    this->length = length >> 6;
    bottomLeftTexCoord = texCoordT;
    bottomRightTexCoord = texCoordT | 16 << 4;
}

bool PoleRenderer::prepareTexture()
{
    return texture.load(FS::Cache::getFile(FILE_POLE_TEXTURE));
}

void PoleRenderer::loadTexture()
{
    FS::Cache::loadFile(FILE_POLE_TEXTURE, false);
}

SwingingPole::~SwingingPole()
{
}

s32 SwingingPole::onDestroy()
{
    pendulum.unlink();
    return true;
}

s32 SwingingPole::onRender()
{
    Vec3 wheelPlace(position);
    wheelPlace.x &= ~(FX32(1) - 1);
    wheelPlace.y &= ~(FX32(1) - 1);
    wheelPlace.z += FX32(0.25);
    MTX::setTranslation(Game::modelMatrix, wheelPlace.x, wheelPlace.y, wheelPlace.z);
    model.drawAt(Game::modelMatrix, &scale);

    Vec3 place(position);
    place.x &= ~(FX32(1) - 1);
    place.y &= ~(FX32(1) - 1);
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    renderer.render(place, rotation.z);
    return true;
}

bool SwingingPole::updateMain()
{
    if (pendulum.activeController == NULL && destroyInactive(0))
        return true;
    if (onLine) {
        lineController.update();
        Vec2 place = lineController.getPosition();
        position.x = place.x;
        position.y = place.y;
    }
    updateState();
    if (onLine && lineController.reachedEnd & 1) {
        lineController.reachedEnd &= ~1;
        lineController.stopped = true;
        wheelSpeed = -wheelSpeed;
        turnTimer = TURN_TIME;
    }
    if (turnTimer == 0) {
        wheelRotation.z += wheelSpeed;
    } else {
        turnTimer--;
        if (turnTimer == 0)
            lineController.stopped = false;
    }
    pendulum.unk1E = phase;
    pendulum.setAngle(rotation.z);
    pendulum.update();
    return true;
}

s32 SwingingPole::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    activeSize.x = 1024;
    activeSize.y = 1024;
    renderSize.x = 256;
    renderSize.y = 160;
    holderCount = 0;
    amplitude = 0;
    u32 settings = this->settings;
    u32 lengthSetting = settings & SETTING_LENGTH;
    s32 tiles = lengthSetting + 4;
    phaseSpeed = 0x200 - lengthSetting * 0x20;
    pushForce = FX_Div(FX32(0x200), FX32(tiles)) >> 12;
    stopForce = FX_Div(FX32(-0x800), FX32(tiles)) >> 12;
    dragForce = FX_Div(FX32(-0x200), FX32(tiles)) >> 12;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    position.z = FX32(256);
    length = tiles * FX32(16);
    pendulum.init(this, 0, 0, POLE_TOP, -FX32(8) - length, 0, 0, &scale, Pendulum::FLAG_1, 1);
    pendulum.link();
    u32 left = (settings & SETTING_LINE_LEFT) >> SETTING_LINE_LEFT_SHIFT;
    onLine = (settings & SETTING_ON_LINE) >> SETTING_ON_LINE_SHIFT;
    if (onLine) {
        lineController.create(Vec2(position.x, position.y), lineSpeeds[left], false);
        lineController.start();
    }
    setModelCallback(modelCallback);
    setModelOwner(this);
    wheelRotation.x = 0;
    wheelRotation.y = 0;
    wheelRotation.z = 0;
    renderer.create(length - POLE_END);
    wheelSpeed = onLine ? lineWheelSpeeds[left] : WHEEL_SPEED;
    turnTimer = 0;
    updateFunction = NULL;
    switchState(&SwingingPole::mainState);
    return true;
}

bool SwingingPole::mainState()
{
    if (updateStep == 0) {
        updateStep++;
        phase = 0;
        lastPhase = phase;
        rotation.z = 0;
    } else if (updateStep != -1) {
        s32 pushX;
        s32 pushes;
        s32 stops;
        s32 holders = getHolderKeys(pushX, pushes, stops);
        if (holders != 0 && holderCount == 0) {
            // Whoever jumps onto it gives it a push: it goes on from where it is now, but farther.
            s16 angle = rotation.z;
            fx32 push = pendulum.velocityX * FX_Cos(angle) >> 14;
            amplitude = MATH_ABS(angle) + MATH_ABS(push);
            phase = Math::arcSine(angle, amplitude);
            if (push < 0)
                phase = 0x8000 - phase;
        }
        if (amplitude < 0)
            amplitude = 0;
        else if (amplitude > AMPLITUDE_MAX)
            amplitude = AMPLITUDE_MAX;
        phase += phaseSpeed;
        s16 newPhase = phase;
        updateAngle();
        updateAmplitude(pushX, stops);
        if (amplitude <= 0) {               // at rest: a push begins to its side
            newPhase = pushX < 0 ? -0x8000 : 0;
            phase = newPhase;
        }
        holderCount = holders;
        lastPhase = newPhase;
    }
    return true;
}

// Most in the middle of the swing, not at all at its ends. A push counts when it goes that way already.
void SwingingPole::updateAmplitude(s32 pushX, s32 stopping)
{
    fx32 part = FX32(1) - FX_Sin(phase & 0x7FFF);
    AmplitudeChange change = SWING_OUT;
    if (stopping != 0)
        change = SWING_LESS;
    else if (pushX != 0)
        change = ((s16)(phase + 0x4000) ^ pushX) < 0 ? SWING_LESS : SWING_MORE;
    s32 step;
    switch (change) {
    case SWING_OUT:
        step = part * dragForce >> 12;
        break;
    case SWING_MORE:
        step = part * pushForce >> 12;
        break;
    default:
        step = part * stopForce >> 12;
        break;
    }
    s32 newAmplitude = amplitude + step;
    if (newAmplitude < 0)
        newAmplitude = 0;
    else if (newAmplitude > AMPLITUDE_MAX)
        newAmplitude = AMPLITUDE_MAX;
    amplitude = newAmplitude;
}

void SwingingPole::updateAngle()
{
    rotation.z = FX_Sin(phase) * amplitude >> 12;
}

s32 SwingingPole::getHolderKeys(s32& pushX, s32& pushes, s32& stops)
{
    s32 holders = 0;
    s32 x = 0;
    s32 pushCount = 0;
    s32 stopCount = 0;
    for (const PendulumController* controller = pendulum.activeController; controller != NULL;
            controller = controller->nextController) {
        s8 playerID = controller->owner->linkedPlayerID;
        if ((u32)playerID >= 2)
            continue;
        u16 keys = Input::playerKeysHeld[playerID];
        holders++;
        if (keys & PAD_KEY_LEFT) {
            pushCount++;
            x--;
        } else if (keys & PAD_KEY_RIGHT) {
            pushCount++;
            x++;
        } else if (keys & (PAD_KEY_UP | PAD_KEY_DOWN)) {
            stopCount++;
        }
    }
    pushX = x;
    pushes = pushCount;
    stops = stopCount;
    return holders;
}

void SwingingPole::updateState()
{
    (this->*updateFunction)();
}

bool SwingingPole::switchState(StateFunction function)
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

void SwingingPole::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

void SwingingPole::modelCallback(NNSG3dRS* rs)
{
    u8 node = rs->c[1];                     // what NODEDESC is for
    SwingingPole* pole = (SwingingPole*)rs->pRenderObj->ptrUser;
    if (node != WHEEL_NODE)
        return;
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationZ(Game::modelMatrix, pole->wheelRotation.z);
    MTX::rotateY(Game::modelMatrix, pole->wheelRotation.y);
    MTX::rotateX(Game::modelMatrix, pole->wheelRotation.x);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void SwingingPole::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool SwingingPole::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    return renderer.prepareTexture();
}

bool SwingingPole::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    PoleRenderer::loadTexture();
    return true;
}

Object* SwingingPole::construct()
{
    return new SwingingPole;
}
