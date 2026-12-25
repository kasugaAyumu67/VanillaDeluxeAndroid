// ov020
#include "Actors/SpikedBoxLift.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Nitro/Fx.hpp"
#include "Nitro/G3d.hpp"
#include "Player/Player.hpp"
#include "System/Heap.hpp"

#define PIXEL FX32(1)
#define SPIKES_FROM_EDGE FX32(9)            // from the outer edge of the tile they are in to the colliders' middle
#define SPIKES_ABOVE_X FX32(5)
#define SPIKES_WARP_DEPTH FX32(4)

enum { PAUSE_UNIT = 16 };

static inline fx32 toNearestPixel(fx32 value) { return (value + FX32(0.5)) & ~0xFFF; }

const u8 SpikedBoxLift::pictureSpikes[8] = {
    0,
    BoxPicture::SPIKES_ABOVE,
    BoxPicture::SPIKES_BELOW,
    BoxPicture::SPIKES_ABOVE | BoxPicture::SPIKES_BELOW,
    BoxPicture::SPIKES_RIGHT,
    BoxPicture::SPIKES_LEFT,
    BoxPicture::SPIKES_RIGHT | BoxPicture::SPIKES_LEFT,
    0
};
const SpikedBoxLift::Speed SpikedBoxLift::speeds[SPEED_COUNT] = {
    { FX32(0.25), 0x10, 64, 64 },
    { FX32(0.5), 0x40, 32, 32 },
    { FX32(1), 0x100, 16, 16 },
    { FX32(2), 0x400, 8, 8 }
};
const AcConfig SpikedBoxLift::spikesAboveAcConfig = {
    { 0, 0, FX32(4), FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_FIREBALL), 0, 0,
    spikesCallback
};
const AcConfig SpikedBoxLift::spikesBelowAcConfig = {
    { 0, 0, 0, FX32(8) }, GROUP_ENTITY, ATTACK_NONE, AC_BIT(GROUP_PLAYER) | AC_BIT(GROUP_FIREBALL), 0, 0,
    spikesCallback
};

const ActorProfile SpikedBoxLift::profile = { SpikedBoxLift::construct, 0xA8, 0xCF, SpikedBoxLift::loadResources };

SpikedBoxLift::~SpikedBoxLift()
{
}

fx32 SpikedBoxLift::getRight()
{
    return position.x + corners[CORNER_BOTTOM_RIGHT].x + (horizontal ? offset : 0);
}

fx32 SpikedBoxLift::getLeft()
{
    return position.x + corners[CORNER_TOP_LEFT].x + (horizontal ? offset : 0);
}

bool SpikedBoxLift::skipRender()
{
    if (forceRender || updateStateID == UPDATE_CARRIED)
        return false;
    Vec3 place = position;
    if (horizontal)
        place.x += offset;
    else
        place.y += offset;
    return Stage::isOutsideCamera(place, viewBox, Game::localPlayerID);
}

s32 SpikedBoxLift::onDestroy()
{
    collider.unlink();
    unlinkSpikeColliders();
    unlinkPlatforms();
    return 1;
}

s32 SpikedBoxLift::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place = position;
    wrapPosition(place, NULL, true);
    if (horizontal)
        place.x += offset;
    else
        place.y += offset;
    place.x = toNearestPixel(place.x + pictureOffset.x);
    place.y = toNearestPixel(place.y + pictureOffset.y);
    place.z += FX32(0.5);
    picture.render(place);
    return 1;
}

bool SpikedBoxLift::updateMain()
{
    if (!Stage::hasSetting(STAGE_WRAP_AROUND) && destroyInactive(0))
        return true;
    updateState(NULL);
    if (offset < minOffset)
        offset = minOffset;
    else if (offset > maxOffset)
        offset = maxOffset;
    moveSpikeColliders();
    movePlatforms();
    updatePlatforms();

    // The collider moves within the object.
    Vec2 origin = collider.originPoint;
    Vec2 end = collider.endPoint;
    if (horizontal) {
        origin.x = offset + corners[CORNER_TOP_LEFT].x;
        end.x = offset + corners[CORNER_BOTTOM_RIGHT].x;
    } else {
        origin.y = offset + corners[CORNER_TOP_LEFT].y;
        end.y = offset + corners[CORNER_BOTTOM_RIGHT].y;
    }
    collider.initRect(origin, end, NULL);
    collider.updatePosition();
    return true;
}

s32 SpikedBoxLift::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    collisionType = COLLISION_UNK1;
    position.z = 0;
    acceleration = 0;
    speed = 0;
    offset = 0;
    u32 bits = settings;
    u32 isHorizontal = (bits & SETTING_HORIZONTAL) >> 28;
    u32 kind = (bits & SETTING_SPIKES) >> 24;
    horizontal = isHorizontal;
    spikes = kind;

    // The spikes take a tile of it on each side, and the box between them has a least size too.
    u32 tilesX = (bits & SETTING_WIDTH) + 1;
    u32 minTiles;
    switch (kind) {
    case SPIKES_RIGHT:
    case SPIKES_LEFT:
        minTiles = 3;
        break;
    case SPIKES_LEFT_AND_RIGHT:
        minTiles = 4;
        break;
    default:
        minTiles = 2;
        break;
    }
    if (tilesX < minTiles)
        tilesX = minTiles;
    width = tilesX * TILE_SIZE;
    u32 tilesY = ((bits & SETTING_HEIGHT) >> 4) + 1;
    switch (kind) {
    case SPIKES_ABOVE:
    case SPIKES_BELOW:
        minTiles = 2;
        break;
    case SPIKES_ABOVE_AND_BELOW:
        minTiles = 3;
        break;
    default:
        minTiles = 1;
        break;
    }
    if (tilesY < minTiles)
        tilesY = minTiles;
    fx32 height = tilesY * TILE_SIZE;

    initSpikeColliders(tilesX, tilesY);
    moveSpikeColliders();
    linkSpikeColliders(kind);
    initPlatforms(tilesX);
    movePlatforms();
    linkPlatforms(kind);
    initCorners(kind, tilesX, tilesY);

    // The picture's corners are a tile wide and half a tile high.
    s32 innerX = tilesX - 2;
    s32 innerY = tilesY - 1;
    switch (kind) {
    case SPIKES_ABOVE:
    case SPIKES_BELOW:
        innerY -= 1;
        break;
    case SPIKES_ABOVE_AND_BELOW:
        innerY -= 2;
        break;
    case SPIKES_RIGHT:
    case SPIKES_LEFT:
        innerX -= 1;
        break;
    case SPIKES_LEFT_AND_RIGHT:
        innerX -= 2;
        break;
    }
    picture.setup(innerX, innerY, pictureSpikes[kind & 7]);
    pictureOffset.x = tilesX * (TILE_SIZE / 2);
    pictureOffset.y = -(s32)tilesY * (TILE_SIZE / 2);
    switch (kind) {
    case SPIKES_ABOVE:
        pictureOffset.y -= TILE_SIZE / 2;
        break;
    case SPIKES_BELOW:
        pictureOffset.y += TILE_SIZE / 2;
        break;
    case SPIKES_RIGHT:
        pictureOffset.x -= TILE_SIZE / 2;
        break;
    case SPIKES_LEFT:
        pictureOffset.x += TILE_SIZE / 2;
        break;
    }

    u32 distance = (bits & SETTING_DISTANCE) >> 12;
    fx32 target = distance * TILE_SIZE;
    if (bits & SETTING_BACKWARD) {
        target = -target;
        minOffset = target;
        maxOffset = 0;
    } else {
        minOffset = 0;
        maxOffset = target;
    }
    moves[1].target = 0;
    moves[0].target = target;
    u32 pauseForward = (bits & SETTING_PAUSE_FORWARD) >> 16;
    u32 pauseBackward = (bits & SETTING_PAUSE_BACKWARD) >> 20;
    if (target < 0) {
        moves[0].pause = (pauseBackward + 1) * PAUSE_UNIT;
        moves[1].pause = (pauseForward + 1) * PAUSE_UNIT;
    } else {
        moves[0].pause = (pauseForward + 1) * PAUSE_UNIT;
        moves[1].pause = (pauseBackward + 1) * PAUSE_UNIT;
    }
    const Speed& chosen = speeds[(bits & SETTING_SPEED) >> 8];
    targetVelocity.x = 0;
    targetVelocity.y = -chosen.speed;
    targetVelocity.z = 0;
    if (target < 0) {
        moves[0].speed = -chosen.speed;
        moves[0].acceleration = -chosen.acceleration;
        moves[1].speed = chosen.speed;
        moves[1].acceleration = chosen.acceleration;
    } else {
        moves[0].speed = chosen.speed;
        moves[0].acceleration = chosen.acceleration;
        moves[1].speed = -chosen.speed;
        moves[1].acceleration = -chosen.acceleration;
    }
    cruiseTime = (distance - 1) * chosen.cruiseTime;
    accelerationTime = chosen.accelerationTime;
    timer = 0;
    setMove(0);
    updateFunction = NULL;
    if (distance != 0)
        startCycle();
    else
        switchState(&SpikedBoxLift::stillState, NULL);

    viewBox.x = width >> 1;
    viewBox.y = -height >> 1;
    viewBox.halfWidth = width >> 1;
    viewBox.halfHeight = height >> 1;
    if (horizontal) {
        renderSize.x = distance * 32 + 256;
        renderSize.y = 256;
    } else {
        renderSize.x = 256;
        renderSize.y = distance * 32 + 256;
    }
    if (isHorizontal) {
        collider.initEx(this, offset + corners[CORNER_TOP_LEFT].x, corners[CORNER_TOP_LEFT].y,
                        offset + corners[CORNER_BOTTOM_RIGHT].x, corners[CORNER_BOTTOM_RIGHT].y, topCallback,
                        bottomCallback, sideCallback, 0, LAYER_ANY, NULL);
    } else {
        collider.initEx(this, corners[CORNER_TOP_LEFT].x, offset + corners[CORNER_TOP_LEFT].y,
                        corners[CORNER_BOTTOM_RIGHT].x, offset + corners[CORNER_BOTTOM_RIGHT].y, topCallback,
                        bottomCallback, sideCallback, 0, LAYER_ANY, NULL);
    }
    u32 solid = (bits & SETTING_SOLID) >> 29;
    collider.optionFlag = Collider::MOVE_WITH_SIZE;
    if (solid == SOLID_ONLY_BELOW)
        collider.updateFlag = Collider::SKIP_TOP | Collider::SKIP_SIDES;
    else if (solid == SOLID_NOT_BELOW)
        collider.updateFlag = Collider::SKIP_BOTTOM;
    collider.link();
    return 1;
}

// Goes on in the middle of a move when that much of it is over. Takes the time off that it needs without the pause.
inline bool SpikedBoxLift::startMove(u32& time)
{
    s16 change = move->acceleration;
    if (time < accelerationTime) {
        timer = accelerationTime - time;
        speed = change * time;
        offset += (s32)(time * speed) >> 1;
        switchState(&SpikedBoxLift::speedUpState, NULL);
        return true;
    }
    time -= accelerationTime;
    fx32 distance = accelerationTime * (change * accelerationTime) >> 1;
    if (time < cruiseTime) {
        timer = cruiseTime - time;
        offset += move->speed * time + distance;
        switchState(&SpikedBoxLift::cruiseState, NULL);
        return true;
    }
    time -= cruiseTime;
    distance += move->speed * cruiseTime;
    if (time < accelerationTime) {
        timer = accelerationTime - time;
        fx32 lost = change * time;
        speed = move->speed - lost;
        offset += move->speed * time - ((s32)(time * lost) >> 1) + distance;
        switchState(&SpikedBoxLift::slowDownState, NULL);
        return true;
    }
    time -= accelerationTime;
    return false;
}

void SpikedBoxLift::startCycle()
{
    s32 cycleTime = cruiseTime * 2 + accelerationTime * 4 + moves[0].pause + moves[1].pause;
    u32 time = 0;
    if (cycleTime != 0)
        time = FX_ModS32(Game::actorTimer & 0x7FFFFFFF, cycleTime);

    if (startMove(time))
        return;
    if (time < move->pause) {
        timer = move->pause - time;
        switchState(&SpikedBoxLift::waitState, NULL);
        return;
    }
    time -= move->pause;
    offset = move->target;
    setMove(1);
    if (startMove(time))
        return;
    u32 rest = move->pause - time;
    if (rest == 0)
        rest = 1;
    timer = rest;
    switchState(&SpikedBoxLift::waitState, NULL);
}

bool SpikedBoxLift::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        speed = 0;
        offset = move->target;
    } else if (updateStep == -1) {
        setMove((moveIndex + 1) & 1);
    } else {
        timer--;
        if (timer == 0) {
            timer = accelerationTime;
            switchState(&SpikedBoxLift::speedUpState, NULL);
        }
    }
    return true;
}

bool SpikedBoxLift::slowDownState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        acceleration = -move->acceleration;
    } else if (updateStep != -1) {
        speed += acceleration;
        offset += speed;
        timer--;
        if (timer == 0) {
            timer = move->pause;
            switchState(&SpikedBoxLift::waitState, NULL);
        }
    }
    return true;
}

bool SpikedBoxLift::cruiseState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        speed = move->speed;
        acceleration = 0;
    } else if (updateStep != -1) {
        offset += speed;
        timer--;
        if (timer == 0) {
            timer = accelerationTime;
            switchState(&SpikedBoxLift::slowDownState, NULL);
        }
    }
    return true;
}

bool SpikedBoxLift::speedUpState(void*)
{
    if (updateStep == 0) {
        updateStep++;
        acceleration = move->acceleration;
    } else if (updateStep != -1) {
        speed += acceleration;
        offset += speed;
        timer--;
        if (timer == 0) {
            if (cruiseTime != 0) {
                timer = cruiseTime;
                switchState(&SpikedBoxLift::cruiseState, NULL);
            } else {
                timer = accelerationTime;
                switchState(&SpikedBoxLift::slowDownState, NULL);
            }
        }
    }
    return true;
}

bool SpikedBoxLift::stillState(void*)
{
    if (updateStep == 0)
        updateStep++;
    return true;
}

static inline void hurtPlayer(SpikedBoxLift& lift, Player& player)
{
    if (!player.isUnhurtable() && player.getShellState() != SHELL_IDLE)
        player.dealDamage(lift, 0, FX32(4), DAMAGE_HIT);
}

void SpikedBoxLift::sideCallback(StageActor& self, StageActor& other)
{
    SpikedBoxLift& lift = (SpikedBoxLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        if (other.position.x < lift.getMiddle())
            other.sidesPushed |= StageActor::PUSHED_FROM_RIGHT;
        else
            other.sidesPushed |= StageActor::PUSHED_FROM_LEFT;
    } else if (other.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)other;
        fx32 middle = lift.getMiddle();
        fx32 x = player.position.x;
        if (x < middle) {
            if (lift.spikes == SPIKES_LEFT || lift.spikes == SPIKES_LEFT_AND_RIGHT)
                hurtPlayer(lift, player);
        } else {
            if (lift.spikes == SPIKES_RIGHT || lift.spikes == SPIKES_LEFT_AND_RIGHT)
                hurtPlayer(lift, player);
        }
        if (!lift.horizontal)
            return;
        if (x < middle) {
            if (lift.speed < 0)
                player.sidesPushed |= Player::PUSHED_LEFT;
        } else {
            if (lift.speed > 0)
                player.sidesPushed |= Player::PUSHED_RIGHT;
        }
    }
}

void SpikedBoxLift::bottomCallback(StageActor& self, StageActor& other)
{
    SpikedBoxLift& lift = (SpikedBoxLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= StageActor::PUSHED_FROM_ABOVE;
    } else if (other.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)other;
        if (lift.spikes == SPIKES_BELOW || lift.spikes == SPIKES_ABOVE_AND_BELOW)
            hurtPlayer(lift, player);
        if (!lift.horizontal && lift.speed < 0)
            player.sidesPushed |= Player::PUSHED_DOWN;
    }
}

void SpikedBoxLift::topCallback(StageActor& self, StageActor& other)
{
    SpikedBoxLift& lift = (SpikedBoxLift&)self;
    if (Stage::endFlags & Stage::END_ANY_PLAYER)
        return;
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        other.sidesPushed |= StageActor::PUSHED_FROM_BELOW;
    } else if (other.actorType == ACTOR_PLAYER) {
        Player& player = (Player&)other;
        if (lift.spikes == SPIKES_ABOVE || lift.spikes == SPIKES_ABOVE_AND_BELOW)
            hurtPlayer(lift, player);
        if (!lift.horizontal && lift.speed > 0)
            player.sidesPushed |= Player::PUSHED_UP;
    }
}

void SpikedBoxLift::initCorners(u32 kind, s32 tilesX, s32 tilesY)
{
    corners[CORNER_TOP_LEFT].x = PIXEL;
    corners[CORNER_TOP_LEFT].y = 0;
    corners[CORNER_BOTTOM_RIGHT].x = tilesX * TILE_SIZE - 2 * PIXEL;
    corners[CORNER_BOTTOM_RIGHT].y = -tilesY * TILE_SIZE + PIXEL;
    if (kind == SPIKES_ABOVE || kind == SPIKES_ABOVE_AND_BELOW)
        corners[CORNER_TOP_LEFT].y -= PIXEL;
    if (kind == SPIKES_BELOW || kind == SPIKES_ABOVE_AND_BELOW)
        corners[CORNER_BOTTOM_RIGHT].y += TILE_SIZE;
}

void SpikedBoxLift::unlinkSpikeColliders()
{
    for (ActiveCollider* spike = spikeColliders; spike < spikeColliders + COLLIDER_COUNT; spike++)
        spike->unlink();
}

void SpikedBoxLift::moveSpikeColliders()
{
    Vec2 shift;
    if (horizontal) {
        shift.x = offset;
        shift.y = 0;
    } else {
        shift.x = 0;
        shift.y = offset;
    }
    for (s32 i = 0; i < COLLIDER_COUNT; i++) {
        Vec2 place = shift.add(spikePositions[i]);
        spikeColliders[i].config.rect.x = place.x;
        spikeColliders[i].config.rect.y = place.y;
    }
}

void SpikedBoxLift::unlinkPlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + PLATFORM_COUNT; platform++)
        platform->unlink();
}

void SpikedBoxLift::updatePlatforms()
{
    for (RotatingPlatform* platform = platforms; platform < platforms + PLATFORM_COUNT; platform++)
        platform->follow();
}

void SpikedBoxLift::movePlatforms()
{
    fx32 x;
    fx32 y;
    if (horizontal) {
        x = offset;
        y = 0;
    } else {
        x = 0;
        y = offset;
    }
    platforms[PLATFORM_LEFT].center.x = x + PIXEL;
    platforms[PLATFORM_LEFT].center.y = y;
    platforms[PLATFORM_RIGHT].center.x = x + rightPlatformX;
    platforms[PLATFORM_RIGHT].center.y = y;
}

void SpikedBoxLift::linkPlatforms(u32 kind)
{
    if (kind == SPIKES_LEFT || kind == SPIKES_LEFT_AND_RIGHT)
        platforms[PLATFORM_LEFT].link();
    if (kind == SPIKES_RIGHT || kind == SPIKES_LEFT_AND_RIGHT)
        platforms[PLATFORM_RIGHT].link();
}

void SpikedBoxLift::initPlatforms(s32 tilesX)
{
    setRightPlatformX(tilesX);
    platforms[PLATFORM_LEFT].init(this, PIXEL, 0, 0, 0, FX32(-8), 0, LAYER_FRONT, NULL);
    platforms[PLATFORM_RIGHT].init(this, rightPlatformX, 0, 0, FX32(8), 0, 0, LAYER_FRONT, NULL);
}

void SpikedBoxLift::setRightPlatformX(s32 tilesX)
{
    rightPlatformX = tilesX * TILE_SIZE - PIXEL;
}

void SpikedBoxLift::linkSpikeColliders(u32 kind)
{
    if (kind == SPIKES_ABOVE || kind == SPIKES_ABOVE_AND_BELOW) {
        spikeColliders[COLLIDER_ABOVE_LEFT].link();
        spikeColliders[COLLIDER_ABOVE_RIGHT].link();
    }
    if (kind == SPIKES_BELOW || kind == SPIKES_ABOVE_AND_BELOW)
        spikeColliders[COLLIDER_BELOW].link();
}

void SpikedBoxLift::initSpikeColliders(s32 tilesX, s32 tilesY)
{
    setSpikePositions(tilesX, tilesY);
    spikeColliders[COLLIDER_ABOVE_LEFT].init(this, spikesAboveAcConfig, LAYER_FRONT);
    spikeColliders[COLLIDER_ABOVE_RIGHT].init(this, spikesAboveAcConfig, LAYER_FRONT);
    AcConfig config = spikesBelowAcConfig;
    config.rect.halfWidth = tilesX * (TILE_SIZE / 2);
    spikeColliders[COLLIDER_BELOW].init(this, config, LAYER_FRONT);
}

void SpikedBoxLift::setSpikePositions(s32 tilesX, s32 tilesY)
{
    spikePositions[COLLIDER_ABOVE_LEFT].x = SPIKES_ABOVE_X;
    spikePositions[COLLIDER_ABOVE_LEFT].y = -SPIKES_FROM_EDGE;
    spikePositions[COLLIDER_ABOVE_RIGHT].x = tilesX * TILE_SIZE - SPIKES_ABOVE_X - PIXEL;
    spikePositions[COLLIDER_ABOVE_RIGHT].y = -SPIKES_FROM_EDGE;
    spikePositions[COLLIDER_BELOW].x = tilesX * (TILE_SIZE / 2);
    spikePositions[COLLIDER_BELOW].y = -tilesY * TILE_SIZE + SPIKES_FROM_EDGE;
}

// Only players that came in deep enough get hurt, others are moved out to the side.
void SpikedBoxLift::spikesCallback(ActiveCollider& self, ActiveCollider& other)
{
    Player& player = (Player&)*other.owner;
    StageEntity& lift = (StageEntity&)*self.owner;
    if (player.actorType != ACTOR_PLAYER)
        return;
    if (lift.playerCollision(self, other))
        return;
    fx32 dx = self.intersectionDistX[GROUP_PLAYER];
    if (dx > SPIKES_WARP_DEPTH || dx < -SPIKES_WARP_DEPTH) {
        lift.damagePlayer(self, player);
        return;
    }
    player.limitedHorizontalWarp(-dx * 2);
    player.velH = 0;
}

bool SpikedBoxLift::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

void SpikedBoxLift::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
}

bool SpikedBoxLift::onPrepareResources()
{
    return picture.load();
}

bool SpikedBoxLift::loadResources()
{
    BoxPicture::loadFiles();
    return true;
}

Object* SpikedBoxLift::construct()
{
    return new SpikedBoxLift;
}
