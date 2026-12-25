// ov010
#include "Actors/PipeCannon.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/Particle.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"

enum { SFX_CANNON_TURNS = 0x116 };

enum { SETTLE_TIME = 16, SHOOT_TIME = 8, ZOOM_TIME = 128, ZOOM_LEAST_TIME = 30 };

#define UPWARD 0x4000
#define TURN_STEP 0x100
#define HEAP_SIZE 0x40

#define SEGMENT_LENGTH FX32(8)
#define END_LENGTH FX32(16)
#define PLAYER_DEPTH FX32(-128)             // behind the pipe
#define FRONT_DEPTH FX32(320)

const s32 PipeCannon::shootSFX[2] = { 0x45, 0x141 };
const PipeCannon::Target PipeCannon::targets[TARGET_COUNT] = {
    { FX32(8.3125), 0x2600, 0x4000, 6 },
    { FX32(8.3125), 0x5A00, -0x4000, 6 },
    { FX32(7.125), 0x3800, 0x4000, 8 },
    { FX32(7.125), 0x4800, -0x4000, 8 },
    { FX32(8), 0x4000, 0x4000, 48 },
    { FX32(10), 0x2000, 0x4000, 18 }
};
const ActorProfile PipeCannon::profile = { PipeCannon::construct, 0xCA, 0xF9, PipeCannon::loadResources };

s32 PipeCannonBase::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 PipeCannonBase::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place = position;
    if (Stage::cameraZoom[Game::localPlayerID] != FX32(1)) {
        place.y -= FX32(1);
        place.x += FX32(1);
    }
    place.z = StageLayout::modelTileKinds[Game::localPlayerID] != 0 ? FRONT_DEPTH : 0;
    pipe.render(place, segments, &segments[SEGMENT_COUNT], squash);
    return 1;
}

bool PipeCannonBase::updateMain()
{
    collider.updatePosition();
    return true;
}

s32 PipeCannonBase::onCreate()
{
    if (!prepareResourcesSafe(HEAP_SIZE, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = 0;
    angle = UPWARD;
    squash = 0;
    updateShape();
    collider.initEx(this, FX32(-16), FX32(64), FX32(16), 0, NULL, NULL, NULL, 0, 0, NULL);
    collider.link();
    return 1;
}

void PipeCannonBase::updateShape()
{
    fx32 turn = (s16)(angle - UPWARD) << 12;
    seat.x = 0;
    seat.y = 0;
    seat.z = PLAYER_DEPTH;
    fx32 finer = UPWARD << 12;                  // an angle too
    CannonPipe::Segment* segment = segments;
    for (; segment < &segments[SEGMENT_COUNT - 1]; segment++) {
        u16 segmentAngle = (u32)finer >> 12;
        segment->length = SEGMENT_LENGTH;
        segment->angle = segmentAngle;
        seat.x += FX_Mul(FX_Cos(segmentAngle), SEGMENT_LENGTH);
        seat.y += FX_Mul(FX_Sin(segmentAngle), SEGMENT_LENGTH);
        finer += turn / (SEGMENT_COUNT - 1);
    }
    u16 endAngle = (u32)finer >> 12;
    segment->length = END_LENGTH;
    segment->angle = endAngle;
    mouth.x = seat.x;
    mouth.y = seat.y;
    mouth.x += FX_Mul(FX_Cos(endAngle), END_LENGTH);
    mouth.y += FX_Mul(FX_Sin(endAngle), END_LENGTH);
    seat.x += FX_Mul(FX_Cos(endAngle), END_LENGTH / 2);
    seat.y += FX_Mul(FX_Sin(endAngle), END_LENGTH / 2);
    seat.y -= FX32(2);
}

void PipeCannonBase::updateTilt()
{
    s16 turn = angle - UPWARD;
    if (turn < 0)
        turn = -turn;
    tilt = turn;
}

bool PipeCannonBase::turnToTarget()
{
    s16 way = targetAngle - angle;
    if (way == 0)
        return true;
    u16 newAngle;
    if (way < 0) {
        newAngle = angle - TURN_STEP;
        if ((s16)(targetAngle - newAngle) >= 0) {
            angle = targetAngle;
            return true;
        }
    } else {
        newAngle = angle + TURN_STEP;
        if ((s16)(targetAngle - newAngle) <= 0) {
            angle = targetAngle;
            return true;
        }
    }
    angle = newAngle;
    return false;
}

bool PipeCannonBase::findPlayer()
{
    if (Stage::cameraX[(s8)Game::localPlayerID] + FX32(10) > position.x)
        return false;
    for (CollisionMgr* manager = collider.managers[Collider::SIDE_TOP]; manager != NULL; manager = manager->next[Collider::SIDE_TOP]) {
        StageActor* actor = manager->owner;
        if (actor == NULL || actor->actorType != ACTOR_PLAYER)
            continue;
        s8 id = manager->playerID;
        if ((u32)id >= Game::PLAYER_MAX)
            continue;
        fx32 x = actor->position.x;
        Vec3 feet;
        actor->collisionMgr.getBottomSensorSize(feet);
        if (x + feet.x > position.x - FX32(16) && x + feet.y < position.x + FX32(16)
            && static_cast<Player*>(actor)->getCannonTrigger()) {
            player = static_cast<Player*>(actor);
            playerID = id;
            return true;
        }
    }
    return false;
}

bool PipeCannonBase::onPrepareResources()
{
    return pipe.setupTextures();
}

bool PipeCannon::loadResources()
{
    StageTileRenderer::loadPipeTextures();
    return true;
}

bool PipeCannon::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(0);
    return PipeCannonBase::updateMain();
}

s32 PipeCannon::onCreate()
{
    if (!PipeCannonBase::onCreate())
        return 0;
    activeSize.x = 608;
    activeSize.y = Stage::hasSetting(STAGE_SHORT_PIPE_CANNONS) ? 480 : 608;
    viewOffset.x = 0;
    viewOffset.y = 32;
    renderSize.x = 128;
    renderSize.y = 96;
    updateFunction = NULL;
    switchState(&PipeCannon::waitState, 0);
    return 1;
}

void PipeCannon::setTarget()
{
    u32 number = settings & SETTING_TARGET;
    target = number < TARGET_COUNT ? &targets[number] : &targets[DEFAULT_TARGET];
}

// Keeps the player in its place in the pipe.
inline void PipeCannon::holdPlayer(s16 angle_)
{
    Vec3 place = seat;
    place.x += position.x;
    place.y += position.y;
    player->waitInCannon(*this, place, angle_, target->direction);
}

bool PipeCannon::turnBackState(s32)
{
    if (step == 0) {
        step++;
        targetAngle = UPWARD;
    } else if (step != -1) {
        if (turnToTarget())
            switchState(&PipeCannon::waitState, 0);
        updateShape();
    }
    return true;
}

bool PipeCannon::recoilState(s32)
{
    if (step == 0) {
        step++;
        timer = SHOOT_TIME;
    } else if (step == -1) {
        squash = 0;
    } else {
        squash -= FX32(1);
        timer--;
        if (timer == 0)
            switchState(&PipeCannon::turnBackState, 0);
    }
    return true;
}

bool PipeCannon::shootState(s32)
{
    if (step == 0) {
        step++;
        timer = SHOOT_TIME;
    } else if (step != -1) {
        updateShape();
        Vec3 place = seat;
        squash += FX32(1);
        timer--;
        if (timer == 0) {
            player->shootFromCannon(*this, target->velocity, tilt, target->direction, false, true, target->straightFrames);
            SND::playSFXUnique(shootSFX[Game::getPlayerCharacter(playerID)], &position);
            Vec3 smokePlace(position.x + mouth.x, position.y + mouth.y, position.z + FX32(1));
            VecFx16 axis;
            axis.x = FX_Cos(angle);
            axis.y = FX_Sin(angle);
            axis.z = 0;
            Particle::Handler::createParticleAxis(Particle::CANNON_SMOKE_1, smokePlace, &axis);
            Particle::Handler::createParticleAxis(Particle::CANNON_SMOKE_2, smokePlace, &axis);
            switchState(&PipeCannon::recoilState, 0);
        } else {
            place.x += position.x;
            place.y += position.y;
            if (tilt == 0)
                place.x -= FX32(8);
            player->waitInCannon(*this, place, tilt, target->direction);
        }
    }
    return true;
}

bool PipeCannon::zoomState(s32)
{
    if (step == 0) {
        step++;
        timer = ZOOM_TIME;
        Stage::cameraOffsetSpecial[playerID] = true;
        Stage::zoomRequests[playerID][Stage::ZOOM_FOR_CANNON]++;
    } else if (step != -1) {
        updateShape();
        timer--;
        bool zoomed = Stage::cameraZoom[playerID] == Stage::lastCameraZoom[playerID] || timer == 0;
        holdPlayer(tilt);
        if (zoomed && timer <= ZOOM_TIME - ZOOM_LEAST_TIME)
            switchState(&PipeCannon::shootState, 0);
    }
    return true;
}

bool PipeCannon::turnState(s32)
{
    if (step == 0) {
        step++;
        targetAngle = target->angle;
    } else if (step != -1) {
        bool done = turnToTarget();
        updateTilt();
        updateShape();
        if (done) {
            switchState(&PipeCannon::zoomState, 0);
        } else {
            holdPlayer(tilt);
            SND::playSFXContinuous(SFX_CANNON_TURNS, &position);
        }
    }
    return true;
}

bool PipeCannon::settleState(s32)
{
    if (step == 0) {
        step++;
        timer = SETTLE_TIME;
        setTarget();
    } else if (step != -1) {
        updateShape();
        holdPlayer(0);
        timer--;
        if (timer == 0)
            switchState(&PipeCannon::turnState, 0);
    }
    return true;
}

bool PipeCannon::enterState(s32)
{
    if (step == 0) {
        step++;
        Vec3 place = position;
        place.y += FX32(64);
        place.z = PLAYER_DEPTH;
        player->enterCannon(place);
    } else if (step != -1) {
        if (player->subActionFlag & PlayerBase::SUB_ACTION_IN_PIPE_CANNON)
            switchState(&PipeCannon::settleState, 0);
    }
    return true;
}

bool PipeCannon::waitState(s32)
{
    if (step == 0)
        step++;
    else if (step != -1 && findPlayer())
        switchState(&PipeCannon::enterState, 0);
    return true;
}

bool PipeCannon::updateState(s32 unused)
{
    return (this->*updateFunction)(unused);
}

bool PipeCannon::switchState(StateFunction function, s32 unused)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        step = -1;
        (this->*updateFunction)(unused);
    }
    updateFunction = function;
    step = 0;
    (this->*updateFunction)(unused);
    return true;
}

PipeCannon::~PipeCannon()
{
}

Object* PipeCannon::construct()
{
    return new PipeCannon;
}
