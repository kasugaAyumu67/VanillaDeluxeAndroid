// ov008
#include "WorldMap/WorldSelectRing.hpp"
#include "Entity/Scene.hpp"
#include "Game/Game.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "WorldMap/WorldCamera.hpp"

#define SFX_TURNED 0x16
#define SFX_CHOSEN 0x2C

#define STEP_ANGLE (0x10000 / WORLD_COUNT)
#define TURN_FRAMES 32
#define TURN_SPEED (STEP_ANGLE / TURN_FRAMES)

WorldSelectRing::StateFunction WorldSelectRing::beginFunctions[STATE_COUNT] = {
    &WorldSelectRing::beginChoose,
    &WorldSelectRing::beginTurn
};

WorldSelectRing::StateFunction WorldSelectRing::updateFunctions[STATE_COUNT] = {
    &WorldSelectRing::updateChoose,
    &WorldSelectRing::updateTurn
};

const ActorProfile WorldSelectRing::profile = {
    WorldSelectRing::construct, 0x13D, 0x124, WorldSelectRing::loadResources
};

const u32 WorldSelectRing::modelFileIDs[WORLD_COUNT] = { 0x682, 0x683, 0x684, 0x685, 0x686, 0x687, 0x688, 0x689 };

WorldSelectRing::~WorldSelectRing()
{
}

bool WorldSelectRing::loadResources()
{
    for (s32 i = 0; i < WORLD_COUNT; i++)
        FS::Cache::loadFile(modelFileIDs[i], false);
    return true;
}

void WorldSelectRing::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*update)();
}

void WorldSelectRing::setState(u32 newState)
{
    state = newState;
    update = updateFunctions[newState];
    stateChanged = true;
}

void WorldSelectRing::updateTurn()
{
    if (turnsBack)
        angle -= TURN_SPEED;
    else
        angle += TURN_SPEED;
    if (--turnTimer != 0)
        return;
    SND::playSFX(SFX_TURNED, NULL);
    setState(STATE_CHOOSE);
    if (turnsBack)
        selected--;
    else
        selected++;
    selected %= WORLD_COUNT;
}

void WorldSelectRing::beginTurn()
{
    turnTimer = TURN_FRAMES;
}

void WorldSelectRing::updateChoose()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_BUTTON_A) {
        SND::playSFX(SFX_CHOSEN, NULL);
        Scene::switchScene(SCENE_WORLD_MAP, selected);
    }
    else if (keys & PAD_KEY_RIGHT) {
        turnsBack = false;
        setState(STATE_TURN);
    }
    else if (keys & PAD_KEY_LEFT) {
        turnsBack = true;
        setState(STATE_TURN);
    }
}

void WorldSelectRing::beginChoose()
{
}

s32 WorldSelectRing::onUpdate()
{
    updateState();
    u16 held = Input::getHeldKeys(Input::localConsoleID);
    if (held & (PAD_BUTTON_L | PAD_BUTTON_R)) {
        u16 keys = held & PAD_BUTTON_L ? Input::getPressedKeys(Input::localConsoleID) : held;
        if (keys & PAD_KEY_RIGHT)
            radius += FX32(0.5);
        else if (keys & PAD_KEY_LEFT)
            radius -= FX32(0.5);
    }
    return 1;
}

s32 WorldSelectRing::onRender()
{
    s16 pitch = ((WorldCamera*)GFX::camera)->rotation.x;
    for (s32 i = 0; i < WORLD_COUNT; i++) {
        Vec3 modelScale;
        if (i == (u16)angle / STEP_ANGLE && state == STATE_CHOOSE) {
            modelScale.x = FX32(1.5);
            modelScale.y = FX32(1.5);
            modelScale.z = FX32(1.5);
        }
        else {
            modelScale.x = FX32(1);
            modelScale.y = FX32(1);
            modelScale.z = FX32(1);
        }
        s16 modelAngle = i * STEP_ANGLE - angle;
        Vec3 place(FX_Mul(radius, FX_Sin(modelAngle)), 0, FX_Mul(radius, FX_Cos(modelAngle)));
        MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
        MTX::rotateX(Game::modelMatrix, pitch);
        models[i].matrix = Game::modelMatrix;
        models[i].render(&modelScale);
    }
    return 1;
}

void WorldSelectRing::onCleanupResources()
{
}

s32 WorldSelectRing::onDestroy()
{
    return 1;
}

bool WorldSelectRing::onPrepareResources()
{
    for (s32 i = 0; i < WORLD_COUNT; i++) {
        if (!models[i].create(FS::Cache::getFile(modelFileIDs[i]), 0, 0))
            return false;
    }
    return true;
}

s32 WorldSelectRing::onCreate()
{
    if (!prepareResourcesSafe(0, Memory::gameHeapPtr))
        return 0;
    position.x = 0;
    position.y = 0;
    position.z = 0;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    radius = FX32(48);
    angle = 0;
    selected = 0;
    setState(STATE_CHOOSE);
    return 1;
}

Object* WorldSelectRing::construct()
{
    return new WorldSelectRing;
}
