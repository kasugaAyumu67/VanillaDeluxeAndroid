// ov010
#include "Actors/HitBlock.hpp"
#include "Actors/Coin.hpp"
#include "Actors/Item.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Entrance.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageLayout.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Nitro/Fx.hpp"
#include "Physics/TileSensor.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum { OBJECT_ITEM = 0x1F, OBJECT_COIN = 0x42, OBJECT_HIT_BLOCK = 0xF0 };
enum { STAGE_OBJECT_SPRINGBOARD = 0x21, STAGE_OBJECT_BOO = 0x26 };

enum { SFX_BOO = 0xA2, SFX_ITEM_OUT = 0x174 };

enum { SWING_COIN_SETTINGS = 0xA, FLYING_COIN_SETTINGS = 7 };       // for the coin

#define JUMP_FORCE_EXTRA FX32(0.28125)
#define HIGHER_JUMP_FACTOR FX32(0.84375)
#define BLOCK_SPEED FX32(2)
#define BLOCK_GRAVITY FX32(0.28125)
#define BLOCK_MAX_SCALE FX32(1.28125)
#define BLOCK_SCALE_STEP FX32(0.0546875)
#define SWING_RADIUS FX32(32)
#define SWING_STEP 0x300
#define SWING_RELEASE_ANGLE 0x1000
#define SWING_MAX_ANGLE 0x1800
#define BLOCK_BEHAVIOR (TILE_SOLID | TILE_QUESTION_BLOCK | 0x2F)

const fx32 HitBlock::booOffsets[2] = { FX32(24), FX32(-12) };
const fx32 HitBlock::springboardEffectOffsets[2] = { FX32(24), FX32(-8) };
const fx32 HitBlock::springboardOffsets[2] = { FX32(16), FX32(-16) };
const fx32 HitBlock::swingCoinOffsets[2] = { 0, FX32(-12) };
const fx32 HitBlock::swingItemOffsets[2] = { FX32(6), FX32(-6) };
const fx32 HitBlock::booEffectOffsets[2] = { FX32(26), FX32(-10) };
const fx32 HitBlock::swingRadii[2] = { SWING_RADIUS, -SWING_RADIUS };
const CollisionMgr::PointSensor HitBlock::bottomSensor(CollisionMgr::SENSOR_ONLY_LOOK, 0, 0);
const CollisionMgr::PointSensor HitBlock::topSensor(CollisionMgr::SENSOR_ONLY_LOOK | CollisionMgr::SENSOR_THROUGH_BROKEN
    | CollisionMgr::SENSOR_BUMP_COINS, 0, FX32(16));
const u16 HitBlock::leftoverTiles[LEFTOVER_COUNT] = { 1, 2, 0, 0, 1, 1, 3, 5, 0x11 };
const AcConfig HitBlock::acConfig = {
    { 0, FX32(8), FX32(9), FX32(9) }, GROUP_ENTITY, ATTACK_NONE,
    AC_BIT(GROUP_ENTITY) | AC_BIT(GROUP_ITEM) | AC_BIT(GROUP_FIREBALL) | AC_BIT(GROUP_DEBRIS), 0, 0, HitBlock::activeCallback
};
const s32 HitBlock::frames[LEFTOVER_COUNT] = { ANIMATED, 5, 0, 0, 0, 0, 0, 0, 4 };

const ActorProfile HitBlock::profile = { HitBlock::construct, 0xF0, 0x2B, NULL };
const u8 HitBlock::fallsOut[32] = {
    1, 1, 1, 0, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 0, 1,
    0, 0, 0, 0, 0, 1, 0, 0,
    1, 1, 0, 1, 1, 0, 1, 0
};

HitBlock::State HitBlock::movesDown = { &HitBlock::downState };
HitBlock::State HitBlock::movesUp = { &HitBlock::upState };
HitBlock::State HitBlock::unk02129358 = { &HitBlock::unk020CFDF0State };
HitBlock::State HitBlock::swinging = { &HitBlock::swingState };

void HitBlockBase::reset()
{
    spriteScale.x = FX32(1);
    spriteScale.y = FX32(1);
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        playersThrown[i] = false;
        playersOnTop[i] = -1;
        playersBelow[i] = -1;
        playersAtSide[i] = -1;
        megaPlayers[i] = -1;
        megaDirections[i] = 0;
    }
    knocksOff = false;
    itemOnTop = false;
    megaHit = false;
    hit = HIT_NONE;
    pushedDown = false;
}

void HitBlockBase::throwPlayers()
{
    if (velocity.y <= 0 || pushedDown)
        return;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (!playersThrown[i] && playersOnTop[i] != -1)
            throwPlayer(playersOnTop[i]);
    }
}

void HitBlockBase::throwPlayer(s32 playerID)
{
    Player* player = Game::getPlayer(playerID);
    fx32 force = player->constants->jumpVelocity + JUMP_FORCE_EXTRA;
    if (player->getHigherJump())
        force = FX_Mul(force, HIGHER_JUMP_FACTOR);
    player->doJump(force, 0, true, true, 0);
    playersThrown[playerID] = true;
}

void HitBlockBase::bumpPlayers()
{
    if (velocity.y <= 0 || pushedDown)
        return;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        if (!playersThrown[i] && playersOnTop[i] != -1)
            bumpPlayer(playersOnTop[i]);
    }
}

void HitBlockBase::bumpPlayer(s32 playerID)
{
    if (!Game::isVS())
        return;
    Player* player = Game::getPlayer(playerID);
    u8 side = player->position.x - position.x < 0;
    player->doPlayerBump(Vec2(unitDirection[side] * FX32(0.75), FX32(3)), false);
    playersThrown[playerID] = true;
}

inline void HitBlockBase::noteMegaPlayer(const Player& player, Block::HitDirection direction)
{
    if (!player.isMega())
        return;
    if (Stage::actorFreezeFlag & ACTOR_CATEGORY_ENTITIES) {
        megaHit = false;
        return;
    }
    s8 playerID = player.linkedPlayerID;
    megaPlayers[playerID] = playerID;
    megaDirections[playerID] = direction;
    megaHit = true;
}

void HitBlockBase::sideCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    HitBlockBase& block = static_cast<HitBlockBase&>(self);
    s8 playerID = other.linkedPlayerID;
    bool toLeft = other.position.x - block.position.x < 0;
    block.playerSides[playerID] = toLeft ? SIDE_LEFT : SIDE_RIGHT;
    block.playersAtSide[playerID] = playerID;
    block.noteMegaPlayer(static_cast<Player&>(other), toLeft ? Block::RIGHTWARDS : Block::LEFTWARDS);
}

void HitBlockBase::bottomCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    HitBlockBase& block = static_cast<HitBlockBase&>(self);
    s8 playerID = other.linkedPlayerID;
    block.noteMegaPlayer(static_cast<Player&>(other), Block::UPWARDS);
    block.playersBelow[playerID] = playerID;
    block.hit = HIT_FROM_BELOW;
}

void HitBlockBase::bottomKnockCallback(StageActor& self, StageActor& other)
{
    if (other.actorType != ACTOR_PLAYER)
        return;
    HitBlockBase& block = static_cast<HitBlockBase&>(self);
    s8 playerID = other.linkedPlayerID;
    block.noteMegaPlayer(static_cast<Player&>(other), Block::UPWARDS);
    block.playersBelow[playerID] = playerID;
    block.knocksOff = true;
    block.hit = HIT_FROM_BELOW;
}

// What both of the callbacks for the top do with a player.
inline void HitBlockBase::notePlayerOnTop(const Player& player)
{
    s8 playerID = player.linkedPlayerID;
    noteMegaPlayer(player, Block::DOWNWARDS);
    playersOnTop[playerID] = playerID;
    playersStanding[playerID] = true;
    if (player.actionFlag & PlayerBase::ACTION_GROUND_POUNDING)
        hit = HIT_GROUND_POUND;
}

// A flower or a shell lies on it.
inline void HitBlockBase::noteItemOnTop(const StageEntity& entity)
{
    if (entity.id != OBJECT_ITEM)
        return;
    u16 type = static_cast<const Item&>(entity).type;
    if (type == Item::TYPE_BLUE_SHELL || type == Item::TYPE_FLOWER)
        itemOnTop = true;
}

inline void HitBlockBase::scoreKnock(StageEntity& entity)
{
    if (!(entity.properties & PROPERTY_1))
        return;
    entity.properties &= ~PROPERTY_1;
    u8 combo = scoreCombo;
    if (entity.scoreType != SCORE_NONE) {
        if (entity.scoreType == SCORE_REGULAR)
            getScorePointsRegular(combo, 0, FX32(24), 0);
        else
            getScorePointsEnhanced(combo, 0, FX32(24), 0);
    }
    if (combo < 8)
        combo++;
    scoreCombo = combo;
}

void HitBlockBase::topCallback(StageActor& self, StageActor& other)
{
    HitBlockBase& block = static_cast<HitBlockBase&>(self);
    if (other.actorType == ACTOR_PLAYER)
        block.notePlayerOnTop(static_cast<Player&>(other));
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& entity = static_cast<StageEntity&>(other);
        if (entity.updateStateID != UPDATE_CARRIED && !block.pushedDown && block.knocksOff)
            block.noteItemOnTop(entity);
    }
}

void HitBlockBase::topKnockCallback(StageActor& self, StageActor& other)
{
    HitBlockBase& block = static_cast<HitBlockBase&>(self);
    if (other.actorType == ACTOR_PLAYER)
        block.notePlayerOnTop(static_cast<Player&>(other));
    if (other.actorType == ACTOR_STAGE_ENTITY) {
        StageEntity& entity = static_cast<StageEntity&>(other);
        if (entity.updateStateID != UPDATE_CARRIED && !block.pushedDown && block.knocksOff) {
            block.scoreKnock(entity);
            entity.linkPlayer(block.linkedPlayerID);
            entity.collisionType |= COLLISION_BLOCK;
            entity.blockHitDirection = block.isInFrontOfTarget(entity);
            block.noteItemOnTop(entity);
        }
    }
}

s32 HitBlock::onDestroy()
{
    collider.unlink();
    return 1;
}

void HitBlock::onCleanupResources()
{
}

s32 HitBlock::onRender()
{
    Vec3 drawn = position;
    Vec3s turned = rotation;
    wrapPosition(drawn, &turned, true);
    s32 frame = frames[kind];
    if (frame == ANIMATED)
        frame = AnimatedTiles::questionBlockFrame;
    fx32 middle = swings == 1 ? FX32(8) : spriteScale.y * 8;
    OAM::Flags flags = swings == 1 ? OAM::PRIORITY_0 : OAM::PRIORITY_1;
    OAM::drawSprite(Stage::anmTilesOamTable[frame], drawn.x, drawn.y + middle, flags, 0, 0, &spriteScale, angle, NULL,
                    OAM::SETTINGS_NONE);
    return 1;
}

s32 HitBlock::onUpdate()
{
    if (collider.collisionResult & CollisionMgr::BLOCK_DESTROYED) {
        Base::destroy();
        return 1;
    }
    updateState();
    collider.updatePosition();
    hit = HIT_NONE;
    for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
        playersOnTop[i] = -1;
        playersBelow[i] = -1;
    }
    spawnFlyingCoin();
    simplePlayerCollisionResult = 0;
    return 1;
}

s32 HitBlock::onCreate()
{
    u32 bits = settings;
    startPosition = position;
    usedTile = 0;
    item = bits & Item::SETTING_ITEM;
    kind = bits >> SETTING_KIND_SHIFT & 7;
    swings = bits >> SETTING_SWINGS_SHIFT & 3;
    direction = settings >> SETTING_SIDE_SHIFT;
    multiCoinOver = bits & Block::MULTI_COIN_OVER;
    hitDirection = bits >> Item::SETTING_HIT_DIRECTION_SHIFT & 3;
    activeSize.x = 16;
    activeSize.y = 16;
    viewOffset.x = 0;
    viewOffset.y = 8;
    renderSize.x = 16;
    renderSize.y = 16;
    unk3D3 = bits >> SETTING_ACTOR_TYPE_SHIFT & 3;
    scoreCombo = 1;
    switchesAtHit = StageLayout::switches;
    playerID = bits >> SETTING_PLAYER_SHIFT & 3;
    linkedPlayerID = playerID;
    if (bits & SETTING_OTHER_LOOK)
        kind = KIND_OTHER_LOOK;
    playerToLeft = Game::getPlayer(playerID)->position.x - position.x < FX32(8);

    collisionMgr.init(this, NULL, &topSensor, NULL, NULL);
    collisionMgr.playerID = playerID;
    position.x += FX32(8);
    position.y -= FX32(16);
    restY = position.y;
    unk50B = 2;
    angle = 0;
    coinsLeft = 0;
    multiCoinUsedUp = false;
    blocked = false;
    reset();
    knocksOff = true;

    if (item == ITEM_COIN || item == ITEM_MULTI_COIN) {
        SND::playSFX(SFX_COIN, &position);
        spawnItem();
        if (item != ITEM_COIN)
            cooldownA = 8;
    } else if (item == ITEM_EMPTY) {
        openEmpty();
        item = ITEM_NONE;
    } else if (item == ITEM_FLYING_COINS) {
        coinsLeft = 5;
        item = ITEM_NONE;
    }

    if (fallsOut[item] && hitDirection == Block::DOWNWARDS) {
        collisionMgr.init(this, &bottomSensor, NULL, NULL, NULL);
        switchState(&movesDown);
    } else if (swings == 1) {
        switchState(&swinging);
    } else {
        switchState(&movesUp);
    }

    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    if (hitDirection == Block::DOWNWARDS)
        pushedDown = true;
    colliderScale = scale;
    colliderInfo.topCallback = topCallback;
    colliderInfo.bottomCallback = bottomCallback;
    colliderInfo.sideCallback = NULL;
    colliderInfo.left = FX32(-8);
    colliderInfo.top = FX32(16);
    colliderInfo.right = FX32(8);
    colliderInfo.bottom = 0;
    collider.init(this, colliderInfo, 0, 0, &colliderScale);
    collider.layerID = 0xFF;
    collider.tileType = BLOCK_BEHAVIOR;
    collider.link();
    activeCollider.init(this, acConfig, 0);
    activeCollider.link();
    HitBlock::onRender();
    return 1;
}

bool HitBlock::swingState()
{
    if (stateStep == 0) {
        stateStep++;
        pivot.x = position.x + swingRadii[direction];
        pivot.y = position.y;
        swingAngle = 0;
        swing = 0;
        swingStep = 0;
        placeOnCircle();
        knocksOff = false;
        itemReleased = false;
    } else if (stateStep != -1) {
        updatePlayers();
        if (swingStep == 0) {
            swing += SWING_STEP;
            if (swing >= SWING_RELEASE_ANGLE && !itemReleased) {
                itemReleased = true;
                if (item == ITEM_MUSHROOM_FLOWER)
                    spawnSwingItem();
                else
                    spawnSwingCoin();
            }
            if (swing >= SWING_MAX_ANGLE) {
                swing = SWING_MAX_ANGLE;
                swingStep++;
            }
        } else {
            swing -= SWING_STEP;
            if (swing < 0) {
                swing = 0;
                Stage::stageLayout->changeTile(TILE_PIXEL(position.x - FX32(8)), TILE_PIXEL_UP(restY + FX32(16)),
                                               leftoverTiles[LEFT_USED_BLOCK]);
                Base::destroy();
            }
        }
        placeOnCircle();
    }
    return true;
}

void HitBlock::placeOnCircle()
{
    if (direction != RIGHT) {
        swingAngle = swing;
        angle = -swing;
    } else {
        swingAngle = -0x8000 - swing;
        angle = swing;
    }
    position.x = pivot.x + FX_Mul(FX_Cos(swingAngle), SWING_RADIUS);
    position.y = pivot.y + FX_Mul(FX_Sin(swingAngle), SWING_RADIUS);
}

bool HitBlock::unk020CFDF0State()
{
    if (stateStep == 0)
        stateStep++;
    return true;
}

bool HitBlock::downState()
{
    if (stateStep == 0) {
        velocity.y = -BLOCK_SPEED;
        stateStep++;
        blocked = false;
    } else if (stateStep != -1) {
        velocity.y += BLOCK_GRAVITY;
        if (velocity.y >= BLOCK_SPEED)
            velocity.y = BLOCK_SPEED;
        if (velocity.y < 0) {
            spriteScale.x += BLOCK_SCALE_STEP;
            if (spriteScale.x >= BLOCK_MAX_SCALE)
                spriteScale.x = BLOCK_MAX_SCALE;
        } else {
            knocksOff = false;
            spriteScale.x -= BLOCK_SCALE_STEP;
            if (spriteScale.x <= FX32(1))
                spriteScale.x = FX32(1);
        }
        spriteScale.y = spriteScale.x;
        applyVelocity();
        updatePlayers();
        bool isBack = false;
        position.x = startPosition.x + FX32(8);
        if (position.y >= restY) {
            position.y = restY;
            spriteScale.x = FX32(1);
            spriteScale.y = FX32(1);
            finish();
            Base::destroy();
            isBack = true;
        }
        if (!isBack && collisionMgr.updateBottomSensor(false) != CollisionMgr::NOTHING)
            blocked = true;
    }
    return true;
}

bool HitBlock::upState()
{
    if (stateStep == 0) {
        velocity.y = BLOCK_SPEED;
        stateStep++;
    } else if (stateStep != -1) {
        velocity.y -= BLOCK_GRAVITY;
        if (velocity.y <= -BLOCK_SPEED)
            velocity.y = -BLOCK_SPEED;
        if (velocity.y > 0) {
            spriteScale.x += BLOCK_SCALE_STEP;
            if (spriteScale.x >= BLOCK_MAX_SCALE)
                spriteScale.x = BLOCK_MAX_SCALE;
        } else {
            knocksOff = false;
            spriteScale.x -= BLOCK_SCALE_STEP;
            if (spriteScale.x <= FX32(1))
                spriteScale.x = FX32(1);
        }
        spriteScale.y = spriteScale.x;
        applyVelocity();
        updatePlayers();
        collisionMgr.updateTopSensor(CollisionMgr::NOTHING);
        position.x = startPosition.x + FX32(8);
        if (position.y <= restY) {
            position.y = restY;
            spriteScale.x = FX32(1);
            spriteScale.y = FX32(1);
            finish();
            Base::destroy();
        }
    }
    return true;
}

// It is back in its place: a tile again, and the item comes out.
void HitBlock::finish()
{
    s32 leftover = kind;
    if (leftover == Block::BRICK) {
        if (item == ITEM_NONE && switchesAtHit != StageLayout::switches)
            leftover = LEFT_COIN;
        if (item == ITEM_MULTI_COIN) {
            if (multiCoinUsedUp) {
                Vec3 place = position;
                u32 bits = settings & ~(Item::SETTING_ITEM | Item::SETTING_DROP | 0xF << Item::SETTING_SPECIAL_DROP_SHIFT);
                Actor::spawnActor(OBJECT_ITEM, bits | ITEM_MULTI_COIN_MUSHROOM, &place, NULL, NULL, NULL);
            }
            item = ITEM_NONE;
            leftover = LEFT_COINS;
        } else if (item == ITEM_COIN) {
            item = ITEM_NONE;
            leftover = LEFT_USED_BLOCK;
        } else if (item != ITEM_NONE) {
            leftover = LEFT_USED_BLOCK;
        }
        if (multiCoinOver)
            leftover = LEFT_USED_BLOCK;
    }
    if (kind == KIND_OTHER_LOOK)
        leftover = LEFT_USED_BLOCK;
    Stage::stageLayout->changeTile(TILE_PIXEL(position.x - FX32(8)), TILE_PIXEL_UP(position.y + FX32(16)), leftoverTiles[leftover]);

    switch (item) {
    case ITEM_NONE:
    case ITEM_COIN:
        break;
    case ITEM_POOF:
        Stage::spawnActorEffect(*this, 0, FX32(32), 4);
        break;
    case ITEM_AREA_CONTROLLER:
        Entrance::reloadArea(true);
        break;
    case ITEM_SPRINGBOARD:
        spawnSpringboard();
        SND::playSFX(SFX_ITEM_OUT, &position);
        break;
    case ITEM_BOO:
        spawnBoo();
        break;
    default:
        if (!spawnItem())
            break;
        if (item == ITEM_MEGA_MUSHROOM)
            SND::playSFX(SFX_ITEM_MEGA, &position);
        else if (item != ITEM_VINE)
            SND::playSFX(SFX_ITEM_OUT, &position);
        break;
    }
}

void HitBlock::spawnSwingCoin()
{
    Vec3 place = position;
    place.y += FX32(28);
    place.x += swingCoinOffsets[direction];
    Actor::spawnActor(OBJECT_COIN, direction << Item::SETTING_BEHAVIOR_SHIFT | SWING_COIN_SETTINGS, &place, NULL, NULL, NULL);
}

void HitBlock::spawnSwingItem()
{
    Vec3 place = position;
    place.y += FX32(12);
    place.x += swingItemOffsets[direction];
    u32 bits = settings & ~(Item::SETTING_DROP | 0x7F << Item::SETTING_SPECIAL_DROP_SHIFT);
    bits |= Item::SPAWN_BIG_BOUNCE << Item::SETTING_BEHAVIOR_SHIFT;
    Actor::spawnActor(OBJECT_ITEM, bits, &place, NULL, NULL, NULL);
    SND::playSFXUnique(SFX_BOO, &position);
}

// This and the springboard's: 0 above, 1 below. Of a block that was hit from the side it reads beyond the tables.
void HitBlock::spawnBoo()
{
    Vec3 place = position;
    Vec3 effectPlace = position;
    u8 below = hitDirection - Block::UPWARDS;
    if ((s8)below < 0)
        hitDirection = Block::LEFTWARDS;
    effectPlace.y += booEffectOffsets[below];
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, effectPlace);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, effectPlace);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, effectPlace);
    place.y += booOffsets[below];
    Stage::spawnStageObject(STAGE_OBJECT_BOO, 0, &place);
    SND::playSFXUnique(SFX_BOO, &position);
}

// Five in a row, one each frame.
void HitBlock::spawnFlyingCoin()
{
    if (coinsLeft == 0)
        return;
    Vec3 place = startPosition;
    Actor* coin = Actor::spawnActor(OBJECT_COIN, (coinsLeft - 1) << 4 | FLYING_COIN_SETTINGS, &place, NULL, NULL, NULL);
    if (coin != NULL)
        static_cast<Coin*>(coin)->setOwnerBlock(guid);
    coinsLeft--;
}

void HitBlock::openEmpty()
{
}

void HitBlock::spawnSpringboard()
{
    Vec3 place = position;
    Vec3 effectPlace = position;
    u8 below = hitDirection - Block::UPWARDS;
    if ((s8)below < 0)
        hitDirection = Block::LEFTWARDS;
    effectPlace.y += springboardEffectOffsets[below];
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_1, effectPlace);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_2, effectPlace);
    Particle::Handler::createParticle(Particle::BIG_SMOKE_PUFF_3, effectPlace);
    place.y += springboardOffsets[below];
    Stage::spawnStageObject(STAGE_OBJECT_SPRINGBOARD, 0, &place);
}

// One more coin; true when that was all of them.
bool HitBlock::spawnMultiCoin(u16 hitterID)
{
    s32 hits = Block::hitMultiCoin(startPosition.x, startPosition.y);
    if (hits != 0 && (u8)hits >= Block::MULTI_COIN_ENOUGH) {
        multiCoinUsedUp = true;
        return true;
    }
    Vec3 place = position;
    Actor::spawnActor(OBJECT_ITEM, (settings & ~(3 << ITEM_PLAYER_SHIFT)) | hitterID << ITEM_PLAYER_SHIFT, &place, NULL, NULL,
                      NULL);
    return false;
}

// In a game for two nothing more comes out while a flower or a shell still lies on the block.
bool HitBlock::spawnItem()
{
    u32 bits = settings & ~(Item::SETTING_DROP | 0xF << Item::SETTING_SPECIAL_DROP_SHIFT);
    Vec3 place = position;
    if (Game::getPlayerCount() == 2 && itemOnTop) {
        u32 newItem = bits & Item::SETTING_ITEM;
        if (newItem == ITEM_FLOWER || newItem == ITEM_BLUE_SHELL)
            return false;
        if (newItem == ITEM_MUSHROOM_FLOWER) {
            s32 powerup = Game::getPlayer(bits >> ITEM_PLAYER_SHIFT & 3)->currentPowerup;
            if (powerup == POWERUP_SUPER || powerup == POWERUP_SHELL || powerup == POWERUP_FIRE)
                return false;
        }
    }
    if (blocked) {
        bits &= 1 << ITEM_DIRECTION_SHIFT | 3 << ITEM_PLAYER_SHIFT | Item::SETTING_ITEM;
        bits |= Item::SPAWN_THROWN << Item::SETTING_BEHAVIOR_SHIFT | ITEM_IN_FRONT;
    }
    Actor::spawnActor(OBJECT_ITEM, bits, &place, NULL, NULL, NULL);
    return true;
}

bool HitBlock::updatePlayers()
{
    if (hit == HIT_FROM_BELOW && cooldownA == 0 && item == ITEM_MULTI_COIN && !multiCoinUsedUp) {
        s8 hitterID = 0;
        for (s32 i = 0; i < Game::PLAYER_MAX; i++) {
            if (playersBelow[i] != -1)
                hitterID = playersBelow[i];
        }
        if (!spawnMultiCoin(hitterID)) {
            SND::playSFX(SFX_COIN, &position);
            cooldownA = 8;
            if (velocity.y < 0)
                velocity.y = -velocity.y;
        }
    }
    if (unk3D3 == ACTOR_STAGE_ENTITY)
        throwPlayers();
    else
        bumpPlayers();
    return false;
}

bool HitBlock::updateState()
{
    if (state == NULL)
        switchState(&movesUp);
    return (this->*state->update)();
}

bool HitBlock::switchState(State* newState)
{
    if (state != newState) {
        if (state != NULL) {
            stateStep = -1;
            (this->*state->update)();
        }
        state = newState;
        stateStep = 0;
        (this->*state->update)();
    }
    return true;
}

// What touches it while it moves up flies off.
void HitBlock::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    StageEntity& entity = *static_cast<StageEntity*>(other.owner);
    HitBlock& block = *static_cast<HitBlock*>(self.owner);
    if (entity.actorType != ACTOR_STAGE_ENTITY || entity.updateStateID == UPDATE_CARRIED || entity.id == OBJECT_HIT_BLOCK)
        return;
    if (entity.activeCollider.intersectionDistY[4] < 0)
        return;
    if (MATH_ABS(entity.activeCollider.intersectionDistX[4] * 2) < FX32(4) || entity.cooldownC != 0)
        return;
    block.scoreKnock(entity);
    entity.cooldownC = 8;
    entity.linkPlayer(block.linkedPlayerID);
    entity.collisionType |= COLLISION_BLOCK;
    entity.blockHitDirection = block.isInFrontOfTarget(entity);
}

HitBlock::~HitBlock()
{
}

Object* HitBlock::construct()
{
    return new HitBlock;
}
