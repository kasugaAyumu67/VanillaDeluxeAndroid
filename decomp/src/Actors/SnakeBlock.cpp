// ov109
#include "Actors/SnakeBlock.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Graphics/OAM.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_PLAYER = 0x15 };
enum { SFX_CREEP = 0x85 };
enum { SPRITE_BLOCK = 14 };                 // in Stage::anmTilesOamTable
enum { TILE_BLOCK = 0xD };                  // for changeTile()

#define BLOCK_SIZE FX32(16)

#define CREEP_STEP FX32(2)                  // of the blocks behind one that falls: a tile while the next one waits
#define FALL_ACCELERATION FX32(0.1875)
#define FALL_SPEED FX32(2)

enum {
    SHAKE_TIME = 48,
    FALL_TIME = 360,
    PIECE_TIME = 240,
    PIECE_INTERVAL = 8                      // a power of two
};

const fx32 SnakeBlock::speeds[2] = { FX32(1), FX32(0.5) };
const s32 SnakeBlock::stepsX[STEP_COUNT] = { 0, 0, 0, -1, 1 };
const s32 SnakeBlock::stepsY[STEP_COUNT] = { 0, 1, -1, 0, 0 };

const ActorProfile SnakeBlock::profile = { SnakeBlock::construct, 0xD6, 0x114, SnakeBlock::loadResources };

const ColliderInfo SnakeBlockEnd::colliderInfo = {
    0, 0, BLOCK_SIZE, -BLOCK_SIZE, SnakeBlock::topCallback, NULL, SnakeBlock::sideCallback
};
const ColliderInfo SnakeBlockPiece::colliderInfo = { 0, 0, BLOCK_SIZE, -BLOCK_SIZE, NULL, NULL, NULL };

s8 SnakeBlock::count;

bool SnakeBlock::skipRender()
{
    return false;
}

void SnakeBlock::onStomped()
{
    destroy(true);
}

s32 SnakeBlock::onDestroy()
{
    if (solid == true)
        removeTiles();
    ends[0].unlinkCollider();
    ends[1].unlinkCollider();
    return 1;
}

void SnakeBlock::onCleanupResources()
{
}

void SnakeBlock::drawBlock(const Vec3& position)
{
    Vec2 size(FX32(1), FX32(1));
    OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_BLOCK], position.x + BLOCK_SIZE / 2, position.y - BLOCK_SIZE / 2,
                    OAM::PRIORITY_1, 0, 0, &size, 0, NULL, OAM::SETTINGS_NONE);
}

void SnakeBlock::drawBlock(const Vec2& position)
{
    Vec2 size(FX32(1), FX32(1));
    OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_BLOCK], position.x + BLOCK_SIZE / 2, position.y - BLOCK_SIZE / 2,
                    OAM::PRIORITY_1, 0, 0, &size, 0, NULL, OAM::SETTINGS_NONE);
}

void SnakeBlock::renderPieces()
{
    SnakeBlockPiece* piece = pieces;
    for (s32 i = 0; i < length + END_COUNT; i++, piece++) {
        if (piece->isActive())
            piece->render();
    }
}

void SnakeBlock::renderFalling()
{
    renderPieces();
}

void SnakeBlock::renderCreeping()
{
    ends[0].render();
    ends[1].render();
}

s32 SnakeBlock::onRender()
{
    (this->*renderFunction)();
    return 1;
}

bool SnakeBlock::updateMain()
{
    ends[0].updateCollider();
    ends[1].updateCollider();
    updateState(0);
    return true;
}

// The steps from tile to tile along the path. Where it goes aslant, sideways steps take turns with those up or down.
void SnakeBlock::createSteps()
{
    StagePath path = *Stage::getPath(settings >> SETTING_PATH_SHIFT & 0xF);
    s32 firstNode = settings >> SETTING_NODE_SHIFT & 0xFF;
    const StagePathNode* nodes = &Stage::stageBlocks.pathNodes[path.nodeOffset];

    s32 total = 0;
    for (s32 i = firstNode; i < path.nodeCount - 1; i++)
        total += MATH_ABS((nodes[i + 1].x >> 4) - (nodes[i].x >> 4)) + MATH_ABS((nodes[i + 1].y >> 4) - (nodes[i].y >> 4));
    stepCount = total;
    steps = new s8[total + 2];

    s32 place = 1;
    for (s32 i = firstNode; i < path.nodeCount - 1; i++) {
        s32 dx = (nodes[i + 1].x >> 4) - (nodes[i].x >> 4);
        s32 dy = (nodes[i + 1].y >> 4) - (nodes[i].y >> 4);
        s32 width = MATH_ABS(dx);
        s32 height = MATH_ABS(dy);
        s8 stepX = STEP_NONE;
        s8 stepY = STEP_NONE;
        if (dx > 0)
            stepX = STEP_RIGHT;
        else if (dx < 0)
            stepX = STEP_LEFT;
        if (dy < 0)
            stepY = STEP_UP;
        else if (dy > 0)
            stepY = STEP_DOWN;

        s32 made = 0;
        if (width > height) {
            for (s32 j = 0; j < height; j++) {
                steps[place + made++] = stepX;
                steps[place + made++] = stepY;
            }
            for (s32 j = 0; j < width - height; j++)
                steps[place + made++] = stepX;
        } else {
            for (s32 j = 0; j < width; j++) {
                steps[place + made++] = stepX;
                steps[place + made++] = stepY;
            }
            for (s32 j = 0; j < height - width; j++)
                steps[place + made++] = stepY;
        }
        place += made;
    }
    steps[0] = STEP_NONE;
    steps[total + 1] = STEP_NONE;
}

void SnakeBlock::removeTiles()
{
    if (length == 0 || tiles == NULL)
        return;
    s32 tileCount = length + END_COUNT;
    for (s32 i = 0; i < tileCount; i++)
        Stage::stageLayout->changeTile(TILE_PIXEL(tiles[i].x), TILE_PIXEL(-tiles[i].y), StageLayout::REPLACE_WITH_NOTHING);
}

void SnakeBlock::placeTiles()
{
    if (length == 0 || tiles == NULL)
        return;
    s32 tileCount = length + 1;
    const Vec2& left = tiles[tileCount];
    Stage::stageLayout->changeTile(TILE_PIXEL(left.x), TILE_PIXEL(-left.y), StageLayout::REPLACE_WITH_NOTHING);
    for (s32 i = 0; i < tileCount; i++)
        Stage::stageLayout->changeTile(TILE_PIXEL(tiles[i].x), TILE_PIXEL(-tiles[i].y), TILE_BLOCK);
}

void SnakeBlock::moveTiles()
{
    if (length == 0 || tiles == NULL)
        return;
    s32 tileCount = length + 1;
    for (s32 i = 0; i < tileCount; i++)
        tiles[tileCount - i] = tiles[tileCount - 1 - i];
    const Vec3& head = getHead().position;
    tiles[0].x = head.x;
    tiles[0].y = head.y;
}

void SnakeBlock::createTiles()
{
    if (length == 0)
        return;
    s32 tileCount = length + 1;
    tiles = new Vec2[length + END_COUNT];
    if (!backward) {
        fx32 x = ends[0].position.x;
        fx32 y = ends[0].position.y;
        for (s32 i = 0; i < tileCount; i++) {
            tiles[i].x = x;
            tiles[i].y = y;
            x -= BLOCK_SIZE;
        }
    } else {
        fx32 x = ends[1].position.x;
        fx32 y = ends[1].position.y;
        for (s32 i = 0; i < tileCount; i++) {
            tiles[i].x = x;
            tiles[i].y = y;
            x += BLOCK_SIZE;
        }
    }
}

// It lies to the right of the path's first node.
void SnakeBlock::createEnds()
{
    const StagePath* path = Stage::getPath(settings >> SETTING_PATH_SHIFT & 0xF);
    const StagePathNode& node = Stage::stageBlocks.pathNodes[path->nodeOffset + (settings >> SETTING_NODE_SHIFT & 0xFF)];
    Vec3 start(FX32(node.x) & -BLOCK_SIZE, FX32(-node.y) & -BLOCK_SIZE, position.z);
    Vec3 right(start.x + (length + 1) * BLOCK_SIZE, start.y, start.z);
    Vec3 left(start.x, start.y, start.z);
    s32 firstStep = length + 2;
    s32 lastStep = stepCount;
    ends[0].init(this, right, length + 2, firstStep, lastStep);
    firstStep = 1;
    lastStep = stepCount - (length + 1);
    ends[1].init(this, left, 1, firstStep, lastStep);
    ends[0].linkCollider();
    ends[1].linkCollider();
}

void SnakeBlock::initEndFunction()
{
    static const EndFunction functions[END_ACTION_COUNT] = {
        &SnakeBlock::stay, &SnakeBlock::beginFallInRow, &SnakeBlock::turnBack, &SnakeBlock::beginFall,
        &SnakeBlock::beginFallInRow
    };
    endFunction = functions[settings >> SETTING_END_SHIFT & 7];
}

void SnakeBlock::initSpeed()
{
    speed = speeds[settings >> SETTING_SPEED_SHIFT & 1];
}

s32 SnakeBlock::onCreate()
{
    if ((settings >> SETTING_NODE_SHIFT & 0xFF) && count > 1)
        return 0;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    initSpeed();
    length = (settings >> SETTING_LENGTH_SHIFT & 0xF) + 1;
    blockCount = (settings >> SETTING_LENGTH_SHIFT & 0xF) + 1 + END_COUNT;
    unk3F6 = length;
    createSteps();
    createEnds();
    pieces = NULL;
    unk3FE = 0xFF;
    createTiles();
    placeTiles();
    solid = true;
    initEndFunction();
    renderFunction = &SnakeBlock::renderCreeping;
    switchState(&SnakeBlock::waitState, 0);
    return 1;
}

// From the head on, or rather from the first end, they fall one after the other while the rest waits.
bool SnakeBlock::fallInRowState(s32 arg)
{
    if (updateStep == 0) {
        fallingPieces = 0;
        updateStep++;
    } else if (updateStep != -1) {
        if (pieces[length + 1].isOver()) {
            collisionType |= COLLISION_STOMP;
            return true;
        }
        fallTimer++;
        fallTimer &= PIECE_INTERVAL - 1;
        if (fallTimer == 0 && fallingPieces < length + 1)
            fallingPieces++;
        SnakeBlockPiece* piece = pieces;
        for (s32 i = 0; i < length + END_COUNT; i++, piece++) {
            if (!piece->isActive())
                continue;
            piece->timer--;
            if (piece->isOver()) {
                piece->unlinkCollider();
                piece->active = false;
                continue;
            }
            if (i <= fallingPieces)
                piece->fall();
            piece->updateCollider();
            piece->keepPosition();
        }
    }
    return true;
}

// The head falls at the end of the path, and the others when they get there.
bool SnakeBlock::fallBehindHeadState(s32 arg)
{
    if (updateStep == 0) {
        fallingPieces = 0;
        fallingPieces = -1;
        fallTimer = -1;
        updateStep++;
    } else if (updateStep != -1) {
        if (pieces[length + 1].isOver()) {
            collisionType |= COLLISION_STOMP;
            return true;
        }
        if (fallingPieces < length + 1) {
            fallTimer++;
            fallTimer &= PIECE_INTERVAL - 1;
            if (fallTimer == 0) {
                if (fallingPieces < length + 1)
                    fallingPieces++;
                pieces[fallingPieces].unlinkCollider();
                pieces[fallingPieces].linkPlatform();
            }
        }
        s32 step = stepCount;
        SnakeBlockPiece* piece = pieces;
        for (s32 i = 0; i < length + END_COUNT; i++, piece++) {
            if (!piece->isActive())
                continue;
            piece->timer--;
            if (piece->isOver()) {
                piece->unlinkPlatform();
                piece->active = false;
                continue;
            }
            if (i <= fallingPieces) {
                if (steps[stepCount] == STEP_UP || steps[stepCount] == STEP_DOWN)
                    piece->velocity.x = FX32(0.5);
                piece->fall();
                piece->updatePlatform();
            } else {
                s8 way = steps[step--];
                piece->moveBy(stepsX[way] * CREEP_STEP, stepsY[way] * CREEP_STEP);
                piece->updateCollider();
            }
            piece->keepPosition();
        }
    }
    return true;
}

inline void SnakeBlockPiece::init(SnakeBlock* snake, fx32 x, fx32 y)
{
    position.x = x;
    position.y = y;
    keepPosition();
    velocity.x = 0;
    velocity.y = 0;
    timer = PIECE_TIME;
    setOwner(snake);
    linkCollider();
    active = true;
}

void SnakeBlock::createPieces()
{
    if (length == 0)
        return;
    pieces = new SnakeBlockPiece[length + END_COUNT];
    pieces[0].init(this, ends[0].position.x, ends[0].position.y);
    pieces[length + 1].init(this, ends[1].position.x, ends[1].position.y);
    for (s32 i = 0; i < length; i++)
        pieces[i + 1].init(this, tiles[i + 1].x, tiles[i + 1].y);
}

SnakeBlockPiece::~SnakeBlockPiece()
{
    unlinkCollider();
}

SnakeBlockPiece::SnakeBlockPiece()
{
    active = false;
    owner = NULL;
}

bool SnakeBlock::fallState(s32 arg)
{
    if (updateStep == 0) {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = 0;
        targetVelocity.y = -FALL_SPEED;
        targetVelocity.z = 0;
        accelV = -FALL_ACCELERATION;
        timer = FALL_TIME;
        updateStep++;
    } else if (updateStep != -1) {
        timer--;
        if (timer < 0) {
            collisionType |= COLLISION_STOMP;
            return true;
        }
        updateVerticalVelocity();
        for (s32 i = 0; i < length + END_COUNT; i++) {
            pieces[i].moveBy(velocity.x, -velocity.y);
            pieces[i].updateCollider();
            pieces[i].keepPosition();
        }
    }
    return true;
}

bool SnakeBlock::shakeState(s32 arg)
{
    if (updateStep == 0) {
        velocity.x = FX32(1);
        velocity.y = 0;
        velocity.z = 0;
        timer = SHAKE_TIME;
        updateStep++;
    } else if (updateStep != -1) {
        timer--;
        if (timer < 0) {
            if (fallMode == FALLS_BEHIND_HEAD)
                switchState(&SnakeBlock::fallBehindHeadState, 1);
            else if (fallMode == FALLS_ONE_BY_ONE)
                switchState(&SnakeBlock::fallInRowState, 1);
            else if (fallMode == FALLS_AT_ONCE)
                switchState(&SnakeBlock::fallState, 1);
            return true;
        }
        if (timer & 1)
            velocity.x = -velocity.x;
        for (s32 i = 0; i < length + END_COUNT; i++) {
            pieces[i].moveBy(velocity.x, velocity.y);
            pieces[i].updateCollider();
            pieces[i].keepPosition();
        }
    }
    return true;
}

bool SnakeBlock::isPlayerOnIt() const
{
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType == ACTOR_PLAYER)
            return true;
    }
    return false;
}

void SnakeBlock::linkPlatform()
{
    Vec3 right(ends[0].position);
    Vec3 left(ends[1].position);
    fx32 width = MATH_ABS(right.x + BLOCK_SIZE - left.x);
    position = Vec3(left.x + (width >> 1), left.y + FX32(2), left.z);
    platform.init(this, 0, 0, 0, width >> 1, -(width >> 1), 0, 0, NULL);
    platform.link();
}

bool SnakeBlock::waitState(s32 arg)
{
    if (updateStep == 0) {
        linkPlatform();
        updateStep++;
    } else if (updateStep == -1) {
        platform.unlink();
    } else if (isPlayerOnIt()) {
        switchState(&SnakeBlock::creepState, 0);
    }
    return true;
}

void SnakeBlock::beginFallInRow()
{
    removeTiles();
    solid = false;
    createPieces();
    ends[0].unlinkCollider();
    ends[1].unlinkCollider();
    u32 action = settings >> SETTING_END_SHIFT & 7;
    if (action == END_FALLS_IN_ROW)
        fallMode = FALLS_BEHIND_HEAD;
    else if (action == END_FALLS_FROM_START)
        fallMode = FALLS_ONE_BY_ONE;
    renderFunction = &SnakeBlock::renderFalling;
    switchState(&SnakeBlock::shakeState, 1);
}

void SnakeBlock::turnBack()
{
    backward ^= 1;
    removeTiles();
    for (s32 i = 0; i < END_COUNT; i++)
        ends[i].step = backward ? ends[i].lastStep : ends[i].firstStep;
    if (length == 0 || tiles == NULL)
        return;
    s32 last = length;
    s32 first = 1;
    for (s32 i = 0; i < length >> 1; i++) {
        fx32 x = tiles[first].x;
        fx32 y = tiles[first].y;
        tiles[first].x = tiles[last].x;
        tiles[first].y = tiles[last].y;
        tiles[last].x = x;
        tiles[last].y = y;
        first++;
        last--;
    }
    Vec3 head(ends[backward].position);
    Vec3 tail(ends[backward + 1 & 1].position);
    tiles[0].x = head.x;
    tiles[0].y = head.y;
    tiles[length + 1].x = tail.x;
    tiles[length + 1].y = tail.y;
    placeTiles();
}

void SnakeBlock::beginFall()
{
    removeTiles();
    solid = false;
    createPieces();
    ends[0].unlinkCollider();
    ends[1].unlinkCollider();
    fallMode = FALLS_AT_ONCE;
    renderFunction = &SnakeBlock::renderFalling;
    switchState(&SnakeBlock::shakeState, 1);
}

// Its tiles are left behind, and it goes.
void SnakeBlock::stay()
{
    Vec3 place(ends[0].position);
    Stage::stageLayout->changeTile(TILE_PIXEL(place.x), TILE_PIXEL(-place.y), TILE_BLOCK);
    place = ends[1].position;
    Stage::stageLayout->changeTile(TILE_PIXEL(place.x), TILE_PIXEL(-place.y), TILE_BLOCK);
    solid = false;
    collisionType |= COLLISION_STOMP;
}

bool SnakeBlock::isAtEnd() const
{
    return steps[ends[backward].step] == STEP_NONE;
}

bool SnakeBlock::creepState(s32 arg)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isAtEnd()) {
            (this->*endFunction)();
        } else {
            ends[0].move();
            ends[1].move();
        }
    }
    return true;
}

bool SnakeBlock::updateState(s32 arg)
{
    if (!isSet(updateFunction))
        return true;
    return (this->*updateFunction)(arg);
}

void SnakeBlock::switchState(StateFunction function, s32 arg)
{
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    if (isSet(function))
        (this->*updateFunction)(arg);
}

void SnakeBlock::sideCallback(StageActor& self, StageActor& other)
{
    if (other.id != OBJECT_PLAYER)
        return;
    SnakeBlock& snake = static_cast<SnakeBlock&>(self);
    Player& player = static_cast<Player&>(other);
    const SnakeBlockEnd& end = snake.ends[0];
    s8 step = snake.steps[end.step];
    if (step == STEP_RIGHT) {
        if (player.position.x >= end.position.x + BLOCK_SIZE / 2)
            player.sidesPushed |= Player::PUSHED_RIGHT;
    } else if (step == STEP_LEFT) {
        if (player.position.x <= end.position.x - BLOCK_SIZE / 2)
            player.sidesPushed |= Player::PUSHED_LEFT;
    }
}

// Mega Mario gets small again rather than crushed.
void SnakeBlock::topCallback(StageActor& self, StageActor& other)
{
    if (other.id != OBJECT_PLAYER)
        return;
    SnakeBlock& snake = static_cast<SnakeBlock&>(self);
    Player& player = static_cast<Player&>(other);
    if (snake.steps[snake.ends[0].step] == STEP_UP && player.isMega()
            && (player.lastCollisionFlag & Player::TOUCHES_CEILING))
        player.tryDisableMegaPower();
}

bool SnakeBlock::onPrepareResources()
{
    return true;
}

bool SnakeBlock::loadResources()
{
    return true;
}

SnakeBlock::~SnakeBlock()
{
    if (steps != NULL) {
        delete[] steps;
        steps = NULL;
    }
    if (tiles != NULL) {
        delete[] tiles;
        tiles = NULL;
    }
    if (pieces != NULL) {
        delete[] pieces;
        pieces = NULL;
    }
    count--;
    if (count < 0)
        count = 0;
}

SnakeBlock::SnakeBlock()
{
    steps = NULL;
    tiles = NULL;
    pieces = NULL;
    count++;
}

// Colliders and platforms go by the position of their actor. So the snake takes the place of each block for a moment.

void SnakeBlockPiece::unlinkPlatform()
{
    Vec3 kept(owner->position);
    owner->position = Vec3(position.x, position.y, 0);
    platform.unlink();
    owner->position = kept;
}

void SnakeBlockPiece::updatePlatform()
{
    Vec3 kept(owner->position);
    Vec3 keptLast(owner->lastPosition);
    owner->position = Vec3(position.x, position.y, 0);
    owner->lastPosition = Vec3(lastPosition.x, lastPosition.y, 0);
    platform.follow();
    owner->position = kept;
    owner->lastPosition = keptLast;
}

void SnakeBlockPiece::linkPlatform()
{
    Vec3 kept(owner->position);
    owner->position = Vec3(position.x, position.y, 0);
    Vec3 size(FX32(1), FX32(1), FX32(1));
    platform.init(owner, BLOCK_SIZE / 2, 0, 0, BLOCK_SIZE / 2, -BLOCK_SIZE / 2, 0, 0, &size);
    platform.carryMode = Platform::CARRY_BY_STEP;
    platform.flags &= ~Platform::MOVE_SIDEWAYS_ONLY;
    platform.flags |= Platform::CATCH_DEEP;
    platform.link();
    owner->position = kept;
}

void SnakeBlockPiece::unlinkCollider()
{
    Vec3 kept(owner->position);
    owner->position = Vec3(position.x, position.y, 0);
    collider.unlink();
    owner->position = kept;
}

void SnakeBlockPiece::updateCollider()
{
    Vec3 kept(owner->position);
    Vec3 keptLast(owner->lastPosition);
    owner->position = Vec3(position.x, position.y, 0);
    owner->lastPosition = Vec3(lastPosition.x, lastPosition.y, 0);
    collider.updatePosition();
    owner->position = kept;
    owner->lastPosition = keptLast;
}

void SnakeBlockPiece::linkCollider()
{
    Vec3 kept(owner->position);
    owner->position = Vec3(position.x, position.y, 0);
    Vec3 size(FX32(1), FX32(1), FX32(1));
    collider.init(owner, colliderInfo, 0, 0, &size);
    collider.optionFlag = Collider::NO_CARRY_SIDEWAYS;
    collider.link();
    owner->position = kept;
}

void SnakeBlockPiece::render()
{
    SnakeBlock::drawBlock(position);
}

void SnakeBlockEnd::unlinkCollider()
{
    if (owner == NULL)
        return;
    Vec3 kept(owner->position);
    owner->position = position;
    collider.unlink();
    owner->position = kept;
}

void SnakeBlockEnd::updateCollider()
{
    if (owner == NULL)
        return;
    Vec3 kept(owner->position);
    Vec3 keptLast(owner->lastPosition);
    owner->position = position;
    owner->lastPosition = lastPosition;
    collider.updatePosition();
    owner->position = kept;
    owner->lastPosition = keptLast;
}

void SnakeBlockEnd::linkCollider()
{
    if (owner == NULL)
        return;
    Vec3 kept(owner->position);
    owner->position = position;
    Vec3 size(FX32(1), FX32(1), FX32(1));
    collider.init(owner, colliderInfo, 0, 0, &size);
    collider.optionFlag = Collider::NO_CARRY_SIDEWAYS;
    collider.link();
    owner->position = kept;
}

void SnakeBlockEnd::advanceStep()
{
    if (owner == NULL)
        return;
    if (!owner->backward)
        step++;
    else
        step--;
}

void SnakeBlockEnd::move()
{
    if (owner->steps == NULL)
        return;
    s8 way = owner->steps[step];
    if (way == SnakeBlock::STEP_NONE)
        return;
    lastPosition = position;
    if (!owner->backward) {
        position.x += owner->speed * SnakeBlock::stepsX[way];
        position.y += owner->speed * SnakeBlock::stepsY[way];
    } else {
        position.x -= owner->speed * SnakeBlock::stepsX[way];
        position.y -= owner->speed * SnakeBlock::stepsY[way];
    }
    bool sideways = way == SnakeBlock::STEP_LEFT || way == SnakeBlock::STEP_RIGHT;
    fx32 moved = sideways ? position.x - lastTile.x : position.y - lastTile.y;
    if (MATH_ABS(moved) < BLOCK_SIZE)
        return;
    if (this == &owner->ends[owner->backward]) {
        SND::playSFX(SFX_CREEP, &position);
        owner->moveTiles();
        owner->placeTiles();
    }
    advanceStep();
    lastTile.x = position.x;
    lastTile.y = position.y;
}

void SnakeBlockEnd::render()
{
    SnakeBlock::drawBlock(position);
}

void SnakeBlockEnd::init(SnakeBlock* owner, const Vec3& position, u16 step, const s32& firstStep, const s32& lastStep)
{
    this->position = position;
    lastPosition = position;
    lastTile.x = position.x;
    lastTile.y = position.y;
    setOwner(owner);
    this->step = step;
    this->firstStep = firstStep;
    this->lastStep = lastStep;
}

SnakeBlockEnd::~SnakeBlockEnd()
{
    setOwner(NULL);
}

SnakeBlockEnd::SnakeBlockEnd()
{
    setOwner(NULL);
}

Object* SnakeBlock::construct()
{
    return new SnakeBlock();
}
