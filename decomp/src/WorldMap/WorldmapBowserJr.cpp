// ov008
#include "WorldMap/WorldmapBowserJr.hpp"
#include "Game/Game.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum {
    FILE_BOWSER_JR_ANIMATION = 0x61B,
    FILE_BOWSER_JR = 0x61C,
    FILE_PEACH_ANIMATION = 0x61D,
    FILE_PEACH = 0x61E,
    FILE_CURSOR = 0x629
};

enum { PARTICLE_JUMP = 0xD, PARTICLE_DUST = 0x15 };

#define HEAP_SIZE 0xA0
#define JUMP_SPEED FX32(1.0 / 256)
#define SCALE_SPEED FX32(1.0 / 64)      // while he goes into a building or comes out

WorldmapBowserJr::StateFunction WorldmapBowserJr::beginFunctions[STATE_COUNT] = {
    &WorldmapBowserJr::beginWait,
    &WorldmapBowserJr::beginWalk,
    &WorldmapBowserJr::beginStand,
    &WorldmapBowserJr::beginLeave
};

WorldmapBowserJr::StateFunction WorldmapBowserJr::updateFunctions[STATE_COUNT] = {
    &WorldmapBowserJr::updateWait,
    &WorldmapBowserJr::updateWalk,
    &WorldmapBowserJr::updateStand,
    &WorldmapBowserJr::updateLeave
};

const ActorProfile WorldmapBowserJr::profile = { WorldmapBowserJr::construct, 0x140, 0x127, WorldmapBowserJr::loadFiles };

const WorldmapBowserJr::Files WorldmapBowserJr::files[2] = {
    { FILE_BOWSER_JR, FILE_BOWSER_JR_ANIMATION },
    { FILE_PEACH, FILE_PEACH_ANIMATION }
};

inline void WorldmapBowserJr::startStep()
{
    fx32 speed = FX32(1);
    backwards = false;
    if (step->flags & WorldmapStep::STEP_BACKWARDS) {
        backwards = true;
        speed = -speed;
    }
    way.init(WorldMap::paths[step->path].animation, FrameCtrl::ONCE, speed, 0);
    if (backwards)
        way.setFrame(way.frameController.getFrameCount());
}

WorldmapBowserJr::~WorldmapBowserJr()
{
}

bool WorldmapBowserJr::loadFiles()
{
    FS::Cache::loadFile(FILE_BOWSER_JR, false);
    FS::Cache::loadFile(FILE_BOWSER_JR_ANIMATION, false);
    FS::Cache::loadFile(FILE_PEACH, false);
    FS::Cache::loadFile(FILE_PEACH_ANIMATION, false);
    return true;
}

void WorldmapBowserJr::updateState()
{
    if (stateChanged) {
        (this->*beginFunctions[state])();
        stateChanged = false;
    }
    (this->*update)();
}

void WorldmapBowserJr::setState(u32 newState)
{
    state = newState;
    update = updateFunctions[newState];
    stateChanged = true;
}

void WorldmapBowserJr::updateLeave()
{
    if (cameraDistance != 0)
        return;
    if (--timer == 0) {
        WorldMap::cameraTargetX = WorldMap::cameraFocus.x;
        destroy();
    }
}

void WorldmapBowserJr::beginLeave()
{
    if (route == 0)
        WorldMap::playerVisible = true;
    cameraDistance = 1;
    timer = 10;
}

void WorldmapBowserJr::updateStand()
{
    model.update();
    if (--timer != 0)
        return;
    shown = false;
    if (WorldMap::events & WorldMap::EVENT_UNLOCK_PATHS) {
        WorldMap::cameraTargetX = WorldMap::cameraFocus.x;
        WorldMap::cameraHeld = true;
        destroy();
        return;
    }
    setState(STATE_LEAVE);
}

void WorldmapBowserJr::beginStand()
{
    timer = 60;
}

void WorldmapBowserJr::updateWalk()
{
    if (step->flags & WorldmapStep::STEP_ENTERS) {
        if (scale.x != 0) {
            scale.x -= SCALE_SPEED;
            scale.y -= SCALE_SPEED;
            scale.z -= SCALE_SPEED;
        }
    } else if (step->flags & WorldmapStep::STEP_LEAVES) {
        if (scale.x < FX32(1)) {
            scale.x += SCALE_SPEED;
            scale.y += SCALE_SPEED;
            scale.z += SCALE_SPEED;
        }
    } else {
        fx32 climbed = lastY;
        lastY = place.y;
        climbed = lastY - climbed;
        if (jumps) {
            if (MATH_ABS(climbed) < JUMP_SPEED) {
                Particle::Handler::createParticle(PARTICLE_JUMP, place);
                jumps = false;
            }
        } else {
            if (climbed > JUMP_SPEED) {
                Particle::Handler::createParticle(PARTICLE_JUMP, place);
                jumps = true;
            } else {
                dustEmitter = Particle::Handler::runEmitter(dustEmitter, PARTICLE_DUST, place, NULL, NULL, NULL, NULL);
            }
            if (!withPeach && (model.frameController.passing(3) || model.frameController.passing(18)))
                SND::playSFX(0x1A);
        }
    }

    model.update();
    way.update();
    if (!way.finished())
        return;

    u8 flags = step->flags;
    if (flags & WorldmapStep::STEP_ENTERS) {
        WorldMap::bowserJrTower = flags & WorldmapStep::TOWER_MASK;
        WorldMap::events |= WorldMap::EVENT_BOWSER_JR_INSIDE;
    } else if (flags & WorldmapStep::STEP_LEAVES) {
        scale.x = FX32(1);
        scale.y = FX32(1);
        scale.z = FX32(1);
    }

    step++;
    if (step->flags & WorldmapStep::STEP_ENTERS && withPeach)
        SND::playSFX(0x1B);
    if (step->flags & WorldmapStep::STEP_SOUND && withPeach)
        SND::playSFX(0x27);
    if (step->path == WorldmapStep::END) {
        if (WorldMap::nodes[Save::mainSave.currentWorldmapNode].flags & WorldmapNode::NODE_NEXT_WORLD)
            destroy();
        else
            setState(STATE_STAND);
        return;
    }
    startStep();
}

void WorldmapBowserJr::beginWalk()
{
    dustEmitter = 0;
    lastY = place.y;
    jumps = false;
    if (step->flags & WorldmapStep::STEP_ENTERS)
        WorldMap::bowserJrTower = step->flags & WorldmapStep::TOWER_MASK;
}

void WorldmapBowserJr::updateWait()
{
    if (WorldMap::playerCanAct)
        setState(STATE_WALK);
}

void WorldmapBowserJr::beginWait()
{
}

s32 WorldmapBowserJr::onUpdate()
{
    if (WorldMap::paused)
        return true;
    if (WorldMap::events & WorldMap::EVENT_BOWSER_JR)
        updateState();
    return true;
}

s32 WorldmapBowserJr::onRender()
{
    if (!(WorldMap::events & WorldMap::EVENT_BOWSER_JR))
        return true;
    if (shown) {
        Vec3 wayScale(FX32(1), FX32(1), FX32(1));
        MTX::setTranslation(Game::modelMatrix, position.x, position.y, position.z);
        way.draw(Game::modelMatrix, &wayScale);
        way.getNodeMatrix(0, &Game::modelMatrix);
        place.x = Game::modelMatrix.m[3][0];
        place.y = Game::modelMatrix.m[3][1];
        place.z = Game::modelMatrix.m[3][2];
        if (WorldMap::events & WorldMap::EVENT_BOWSER_JR) {
            if (backwards)
                MTX::rotateY(Game::modelMatrix, -0x8000);
            MtxFx43 matrix = Game::modelMatrix;
            if (state == STATE_STAND) {         // towards the player
                matrix.m[0][0] = FX32(1);
                matrix.m[0][1] = 0;
                matrix.m[0][2] = 0;
                matrix.m[1][0] = 0;
                matrix.m[1][1] = FX32(1);
                matrix.m[1][2] = 0;
                matrix.m[2][0] = 0;
                matrix.m[2][1] = 0;
                matrix.m[2][2] = FX32(1);
            }
            model.draw(matrix, &scale);
        }
    } else {
        Vec3 player(WorldMap::cameraFocus);
        cameraDistance = Math::lerpFx32(place.x, player.x, FX32(0.125), FX32(16), FX32(4.25));
    }
    WorldMap::cameraFocus.x = place.x;
    WorldMap::cameraFocus.y = 0;
    WorldMap::cameraFocus.z = 0;
    return true;
}

void WorldmapBowserJr::onCleanupResources()
{
}

s32 WorldmapBowserJr::onDestroy()
{
    WorldMap::events |= WorldMap::EVENT_BOWSER_JR_OVER;
    return true;
}

bool WorldmapBowserJr::onPrepareResources()
{
    u32 world = Save::mainSave.currentWorld;
    withPeach = (settings & SETTING_PEACH) != 0;
    void* modelFile = FS::Cache::getFile(files[withPeach].model);
    if (!model.create(modelFile, FS::Cache::getFile(files[withPeach].animation), 0, 0, 0))
        return false;
    modelFile = FS::Cache::getFile(FILE_CURSOR);
    return way.create(modelFile, FS::Cache::getFile(WorldMap::getModelFile(world, WorldMap::FILE_MAP_MOVES)), 0, 0, 0);
}

s32 WorldmapBowserJr::onCreate()
{
    if (!prepareResourcesSafe(HEAP_SIZE, Memory::gameHeapPtr))
        return false;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    shown = true;
    model.init(0, FrameCtrl::LOOPING, FX32(1), 0);
    route = settings & ROUTE_MASK;
    step = WorldMap::routes[route];
    startStep();
    way.renderObj.flag |= NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW;
    if (step->flags & WorldmapStep::STEP_LEAVES) {
        fx32 size = FX32(1) - way.frameController.getFrameCount() * SCALE_SPEED;
        if (size < 0)
            size = 0;
        scale.x = size;
        scale.y = size;
        scale.z = size;
    }
    setState(STATE_WALK);
    return true;
}

Object* WorldmapBowserJr::construct()
{
    return new WorldmapBowserJr;
}
