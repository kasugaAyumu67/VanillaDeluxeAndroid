// ov118
#include "Actors/Turntable.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Math/Matrix.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum { FILE_MODEL = 0x608 };

enum {
    NODE_2 = 2,
    NODE_3 = 3
};

enum {
    TURN_SPEED = 0x200,
    TURN_TIME = 0x8000 / TURN_SPEED,
    NODE_2_ANGLE = -0x4000,
    SINK_SPEED = 0x100,
    SINK_ANGLE = 0x400,
    RISE_SPEED = 0x200,
    SUNK_TIME = 2
};

enum { STANDS_STILL = 0x5A };               // any step but 0 does

const Turntable::StateFunction Turntable::updateFunctions[STATE_COUNT] = {
    &Turntable::updateFront, &Turntable::updateTurn, &Turntable::updateBack, &Turntable::updateTurn
};
const Turntable::StateFunction Turntable::startFunctions[STATE_COUNT] = {
    &Turntable::startFront, &Turntable::startTurn, &Turntable::startBack, &Turntable::startTurn
};

const s16 Turntable::turnSpeeds[2] = { TURN_SPEED, -TURN_SPEED };
const VecFx32 Turntable::platformOffset = { FX32(-16), FX32(10), 0 };
const s16 Turntable::startAngles[2] = { 0, -0x8000 };
const ActorProfile Turntable::profile = { construct, 0xD2, 0x100, loadResources };

s32 Turntable::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    setModelCallback(modelCallback);
    setModelOwner(this);
    node2Rotation.x = 0;
    node2Rotation.y = 0;
    node2Rotation.z = NODE_2_ANGLE;
    node3Rotation.x = 0;
    node3Rotation.y = 0;
    node3Rotation.z = 0;
    position.z = FX32(192);
    u32 settings = this->settings;
    hasBeenEmpty = true;
    setState(STATE_FRONT);
    position.x += HALF_TILE;
    direction = settings >> SETTING_DIRECTION_SHIFT & 1;
    rotation.y = startAngles[direction];
    rotation.z = 0;
    platform.init(this, 0, FX32(1), 0, FX32(8), FX32(-8), 0, 0, &scale);
    platform.link();
    collisionType = COLLISION_UNK1;
    activeSize.x = 512;
    activeSize.y = 512;
    renderSize.x = 512;
    renderSize.y = 512;
    return true;
}

s32 Turntable::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotate(Game::modelMatrix, angle.x, angle.y, angle.z);
    model.drawAt(Game::modelMatrix, &scale);
    updatePlatformPlace();
    return true;
}

void Turntable::updatePlatformPlace()
{
    MtxFx43 matrix;
    model.getNodeMatrix(NODE_3, &matrix);
    VecFx32 offset = platformOffset;
    MTX_MultVec43(&offset, &matrix, &platformPlace);
}

void Turntable::setModelCallback(NNSG3dSbcCallBackFunc function)
{
    model.setCommandCallback(function, NULL, NNS_G3D_SBC_NODEDESC, NNS_G3D_SBC_CALLBACK_TIMING_B);
}

static inline void rotateNode(NNSG3dRS* rs, const Vec3s& angles)
{
    rs->pJntAnmResult->flag &= ~NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO;
    MTX::setRotationZ(Game::modelMatrix, angles.z);
    MTX::rotateY(Game::modelMatrix, angles.y);
    MTX::rotateX(Game::modelMatrix, angles.x);
    MTX::getRotation(Game::modelMatrix, rs->pJntAnmResult->rot);
}

void Turntable::modelCallback(NNSG3dRS* rs)
{
    const Turntable& turntable = *(const Turntable*)rs->pRenderObj->ptrUser;
    if (rs->c[1] == NODE_2)
        rotateNode(rs, turntable.node2Rotation);
    if (rs->c[1] == NODE_3)
        rotateNode(rs, turntable.node3Rotation);
}

void Turntable::setModelOwner(void* owner)
{
    model.setOwner(owner);
}

bool Turntable::loadResources()
{
    FS::Cache::loadFile(FILE_MODEL, false);
    return true;
}

Player* Turntable::getPlayerOnIt(fx32* distance)
{
    for (PlatformMgr* rider = platform.managers; rider != NULL; rider = rider->next) {
        StageActor* actor = rider->owner;
        if (actor->actorType != ACTOR_PLAYER)
            continue;
        if (!measuresFromMiddle) {
            if (distance != NULL)
                *distance = rider->distance;
        } else if (distance != NULL) {
            Vec3 place(actor->position);
            *distance = Vec2(place.x - position.x, place.y - position.y).length();
        }
        return static_cast<Player*>(actor);
    }
    return NULL;
}

// Larger in front, and smaller, but by less, behind.
fx32 Turntable::getPerspectiveScale(fx32 depth, s16 angle)
{
    s16 fromFront = angle - 0x4000;
    if (fromFront >= -0x4000 && fromFront <= 0x4000)
        return (FX_Mul(depth, FX_Cos(fromFront)) >> 7) + FX32(1);
    fx32 scale = (FX_Mul(depth, FX_Cos(fromFront)) >> 8) + FX32(1);
    if (scale < FX32(0.5))
        scale = FX32(0.5);
    return scale;
}

void Turntable::updateState()
{
    if (stateIsNew) {
        (this->*startFunctions[state])();
        stateIsNew = false;
    }
    (this->*updateFunction)();
    u64 event = 1ULL << (events.second - 1);
    if (Stage::events & event)
        Stage::events &= ~event;
}

void Turntable::setState(s32 state)
{
    this->state = state;
    updateFunction = updateFunctions[state];
    stateIsNew = true;
}

inline void Turntable::takePlayer(Player& player, fx32 distance, bool behind)
{
    this->player = &player;
    if (!measuresFromMiddle)
        playerDistance = direction & 1 ? -(platform.left + distance) : distance;
    else
        playerDistance = (getHorizontalDirectionToPlayer(position) != 0) == behind ? distance : -distance;
    playerPosition = player.position;
    playerRotation = player.rotation;
}

void Turntable::updateBack()
{
    fx32 distance;
    bool startsWithPlayer = false;
    if (turnStep == 0) {
        Player* player = getPlayerOnIt(&distance);
        setState(STATE_TURN_BACK);
        platform.unlink();
        if (player != NULL) {
            if (hasBeenEmpty) {
                takePlayer(*player, distance, true);
                ride = RIDE_BACK;
            }
            startsWithPlayer = true;
        } else {
            ride = RIDE_NOBODY;
        }
    } else if (getPlayerOnIt(&distance) == NULL) {
        turnStep = 0;
    }
    hasBeenEmpty = !startsWithPlayer;
}

void Turntable::startBack()
{
    turnStep = STANDS_STILL;
}

inline void Turntable::finishTurn()
{
    direction ^= 1;
    rotation.y = startAngles[direction];
    if (ride >= 0) {
        player->direction ^= 1;
        player->leaveTransition();
    }
    if (ride == RIDE_THERE) {
        Stage::requests |= Stage::REQUEST_UNLOCK_PLAYER_0;
        actorCategory |= 1 << ACTOR_STAGE_ENTITY;
        setState(STATE_BACK);
    } else {
        setState(STATE_FRONT);
        platform.link();
    }
}

inline void Turntable::movePlayer()
{
    playerPosition.y = platformPlace.y;
    playerPosition.x = platformPlace.x;
    playerPosition.z = FX_Mul(playerDistance, FX_Cos(rotation.y)) + FX32(256);
    player->setPerspectiveTransform(getPerspectiveScale(FX32(32), rotation.y), playerRotation, playerPosition);
}

void Turntable::updateTurn()
{
    if (turnStep == STEP_STOP_PLAYER) {
        Player* turned = player;
        if (getPlayerOnIt(NULL) == turned) {
            if (turned->doTurntableTransition() == true) {
                turnStep = STEP_SINK;
                platform.unlink();
            }
        } else if (ride >= 0) {
            setState(STATE_FRONT);
        }
    } else if (turnStep == STEP_SINK) {
        playerPosition.y = platformPlace.y;
        node2Rotation.z += SINK_SPEED;
        node3Rotation.z -= SINK_SPEED;
        if (node3Rotation.z == -SINK_ANGLE) {
            node3Rotation.z += SINK_SPEED;
            stepTimer = SUNK_TIME;
            turnStep = STEP_SUNK;
        }
    } else if (turnStep == STEP_SUNK) {
        playerPosition.y = platformPlace.y;
        stepTimer--;
        if (stepTimer == 0) {
            SND::playSFX(SFX_CLACK, &position);
            turnStep = STEP_TURN;
        }
    } else if (turnStep == STEP_RISE) {
        node2Rotation.z -= RISE_SPEED;
        node3Rotation.z += RISE_SPEED;
        if (node3Rotation.z == SINK_SPEED) {
            node2Rotation.z = NODE_2_ANGLE;
            node3Rotation.z = 0;
            SND::playSFX(SFX_CLACK, &position);
            turnStep = STEP_TURN;
        }
    } else {
        if (ride >= 0)
            playerRotation.y += turnSpeeds[direction];
        rotation.y += turnSpeeds[direction];
        turnTimer--;
        if (turnTimer == 0)
            finishTurn();
        if (turnStep != 0 && ride >= 0)
            movePlayer();
    }
}

void Turntable::startTurn()
{
    if (ride >= 0) {
        turnStep = STEP_STOP_PLAYER;
    } else {
        platform.unlink();
        turnStep = STEP_RISE;
    }
    turnTimer = TURN_TIME;
}

void Turntable::updateFront()
{
    fx32 distance;
    bool hasPlayer = false;
    Player* player = getPlayerOnIt(&distance);
    if (player != NULL) {
        if (hasBeenEmpty) {
            // Everything stands still but the player and this object.
            Stage::requests |= Stage::REQUEST_LOCK_PLAYER_0;
            actorCategory &= ~(1 << ACTOR_STAGE_ENTITY);
            setState(STATE_TURN_THERE);
            takePlayer(*player, distance, false);
        }
        hasPlayer = true;
    }
    hasBeenEmpty = !hasPlayer;
}

void Turntable::startFront()
{
    ride = RIDE_THERE;
}

bool Turntable::updateMain()
{
    updateState();
    fx32 x = platformPlace.x - position.x;
    fx32 y = platformPlace.y - position.y;
    if (state != STATE_TURN_BACK) {
        platform.init(this, x, y, FX32(-1), FX32(16), FX32(-16), 0, 0, NULL);
        platform.link();
        platform.follow();
    } else {
        platform.unlink();
    }
    destroyInactive(0);
    return true;
}

s32 Turntable::onDestroy()
{
    platform.unlink();
    return true;
}

bool Turntable::onPrepareResources()
{
    if (!model.create(FS::Cache::getFile(FILE_MODEL), 0, 0))
        return false;
    return true;
}

Object* Turntable::construct()
{
    return new Turntable;
}
