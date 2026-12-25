// ov010
#include "Actors/Item.hpp"
#include "Actors/Timer.hpp"
#include "Game/Effect.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageHUD.hpp"
#include "Graphics/Particle.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Physics/TileSensor.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"

enum ItemFile {
    FILE_BLOCK_MODEL = 0xC50B0528,
    FILE_MEGA_MUSHROOM_ANIM = 0xC52E05A1,
    FILE_MEGA_MUSHROOM_MODEL = 0xC52F05A2
};

enum { SFX_CRUSHED = 0x7C, SFX_STARMAN = 0x163 };

enum { OBJECT_HIT_BLOCK = 0xF0 };

enum { TILE_VINE_STOP = 0x23 };         // a tile's behavior: vines don't grow beyond it

enum { SCREEN_FLAT_ITEMS = 5 };         // a background in front of which items don't mind the area's sprite priority

#define ITEM_GRAVITY -0x300
#define ITEM_DROP_GRAVITY -0x280
#define ITEM_FALL_SPEED FX32(-8)
#define FLOWER_STEP FX32(0.04004)

const u8 Item::starPalettes[2] = { 0, 1 };
const u16 Item::vineTiles[2] = { 7, 8 };
const u8 Item::prizePowerups[5] = {
    STORED_MUSHROOM, STORED_FLOWER, STORED_BLUE_SHELL, STORED_MINI_MUSHROOM, STORED_MEGA_MUSHROOM
};
const u16 Item::vineFrames[4] = { 8, 10, 9, 10 };
const fx32 Item::velocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 Item::bounceVelocitiesX[2] = { FX32(1.375), FX32(-1.375) };
const u16 Item::coinFrames[4] = { 15, 16, 17, 18 };
const fx32 Item::mushroomVelocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 Item::vineTipOffsets[4] = { FX32(8), FX32(8), FX32(16), 0 };
const u16 Item::blockPaletteOffsets[4] = { 0, 0x20, 0x40, 0x60 };
const CollisionMgr::PointSensor Item::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Item::tallTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(16));
const CollisionMgr::PointSensor Item::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(15));
const CollisionMgr::PointSensor Item::megaTopSensor(CollisionMgr::SENSOR_POINT, 0, FX32(24));
const CollisionMgr::LineSensorV Item::sideSensor(CollisionMgr::SENSOR_LINE, FX32(2), FX32(13), FX32(8));
const CollisionMgr::LineSensorV Item::megaSideSensor(CollisionMgr::SENSOR_LINE, FX32(2), FX32(22), FX32(18));
const fx32 Item::cardVelocitiesX[3][2] = {
    { FX32(1.375), FX32(-1.375) },
    { FX32(1), FX32(-1) },
    { FX32(1.25), FX32(-1.25) }
};
const AcConfig Item::acConfig = {
    { 0, FX32(8), FX32(7), FX32(8) }, GROUP_ITEM, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY), 0, AC_NO_BOUNCE,
    Item::activeCallback
};
const u16 Item::typeFrames[23] = { 0, 2, 1, 0, 3, 4, 14, 0, 4, 6, 7, 19, 3, 20, 0, 1, 2, 3, 0, 1, 2, 3, 4 };
const fx32 Item::sparkleOffsetsX[15] = {
    0, 0, 0, 0, 0, FX32(4), FX32(4), FX32(4), FX32(4), FX32(4), FX32(-4), FX32(-4), FX32(-4), FX32(-4), FX32(-4)
};
const fx32 Item::sparkleOffsetsY[15] = {
    0, FX32(8), FX32(-8), FX32(4), FX32(-4), 0, FX32(8), FX32(-8), FX32(4), FX32(-4), 0, FX32(8), FX32(-8), FX32(4), FX32(-4)
};

const ActorProfile Item::profile = { Item::construct, 0x1F, 0x2C, Item::loadResources };
const ActorProfile CardItem::profile = { CardItem::construct, 0x20, 0x2D, Item::loadResources };

u16 Item::blockPaletteBase;

// By turns for the lower and the upper one of a map tile's pair, so that the vine's leaves alternate.
static inline void placeVineTile(fx32 x, fx32 y)
{
    Stage::stageLayout->changeTile(TILE_PIXEL(x), TILE_PIXEL_UP(y + TILE_SIZE), Item::vineTiles[y >> 16 & 1]);
}

inline void Item::updateFrame(u8 time)
{
    if (frameTimer == 0) {
        frame = (frame + 1) & 3;
        frameTimer = time;
    }
}

// What it does from now on, on its own.
inline void Item::startMovingState()
{
    startDespawnTimer();
    if (isMushroom()) {
        switchState(&Item::mushroomState);
    } else if (type == TYPE_STAR) {
        switchState(&Item::starState);
    } else if (type == TYPE_MEGA_MUSHROOM) {
        switchState(&Item::megaMushroomState);
        phase = MEGA_MOVING;
        itemModel.init(ANIM_WALK, FrameCtrl::LOOPING, FX32(1), 0);
    } else {
        switchState(&Item::lyingState);
    }
}

inline bool Item::updateThrown()
{
    if (updateStep == 0) {
        updateStep++;
        linkTimer = 8;
    } else {
        updateVerticalVelocity();
        applyMovement();
        updateLiquids(ITEM_GRAVITY);
        updateFlowerScale();
        countDown(linkTimer);
        if (linkTimer == 0) {
            startMoving();
            activeCollider.link();
        }
        if (type == TYPE_MEGA_MUSHROOM)
            itemModel.update();
    }
    return true;
}

bool Item::onPrepareResources()
{
    if (spawnItem == ITEM_VINE)
        return blockModel.create(FS::Cache::getFile(FILE_BLOCK_MODEL), 0, 0);
    void* model = FS::Cache::getFile(FILE_MEGA_MUSHROOM_MODEL);
    if (!itemModel.create(model, FS::Cache::getFile(FILE_MEGA_MUSHROOM_ANIM), 0, 0, 0))
        return false;
    return blockModel.create(FS::Cache::getFile(FILE_BLOCK_MODEL), 0, 0);
}

bool Item::waitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (triggered) {
        startMoving();
        activeCollider.link();
    }
    return true;
}

bool Item::vineState()
{
    if (updateStep == VINE_BEGINS) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = FX32(8);
        targetVelocity.z = 0;
        accelV = ITEM_GRAVITY;
        if (hitDirection == Block::DOWNWARDS) {
            velocity.y = FX32(-1);
            targetY = position.y - TILE_SIZE;
        } else {
            velocity.y = FX32(1);
            targetY = position.y + TILE_SIZE;
        }
        SND::playSFX(SFX_VINE, &position);
        return true;
    }
    if (updateStep == VINE_STANDS) {
        targetY = position.y;
        return true;
    }
    if (updateStep == VINE_COMPLETE) {
        updateFrame(6);
        return true;
    }

    applyVelocity();
    updateFrame(6);
    u32 tile = Stage::stageLayout->getTileBehavior(TILE_PIXEL(position.x), TILE_PIXEL(-(position.y + vineTipOffsets[hitDirection])),
                                                   Game::localPlayerID);
    if (hitDirection == Block::DOWNWARDS) {
        if (position.y <= FX32(-4096) || tile == TILE_VINE_STOP) {
            Base::destroy();
            spawnVineSmoke(true);
            return true;
        }
        if (position.y <= targetY) {
            fx32 y = position.y & -TILE_SIZE;
            placeVineTile(position.x, y);
            targetY = y - TILE_SIZE;
            renderBlock = false;
            spriteFlags = OAM::PRIORITY_1;
            if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
                spawnVineSmoke(true);
                Base::destroy();
            }
        }
    } else {
        if (isEntranceVine) {
            if (position.y >= blockPosition.y) {
                position.y = blockPosition.y;
                updateStep = VINE_COMPLETE;
                return true;
            }
        } else if (position.y >= 0 || tile == TILE_VINE_STOP) {
            spawnVineSmoke(false);
            Base::destroy();
            return true;
        }
        if (position.y >= targetY) {
            fx32 y = position.y & -TILE_SIZE;
            placeVineTile(position.x, y);
            targetY = y + TILE_SIZE;
            renderBlock = false;
            spriteFlags = OAM::PRIORITY_1;
        }
        if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING) != CollisionMgr::NOTHING) {
            spawnVineSmoke(false);
            Base::destroy();
        }
    }
    return true;
}

void Item::spawnVineSmoke(s32 direction)
{
    Vec3 tip = position;
    tip.y += vineTipOffsets[direction];
    Particle::Handler::createParticle(Particle::SMOKE_PUFF_1, tip);
    Particle::Handler::createParticle(Particle::SMOKE_PUFF_2, tip);
}

bool Item::coinState()
{
    if (updateStep == 0) {
        updateStep++;
        if (hitDirection == Block::DOWNWARDS) {
            velocity.y = 0;
            position.y -= FX32(32);
            activeSize.x = 16;
            activeSize.y = 16;
            viewOffset.x = 0;
            viewOffset.y = 16;
            renderSize.x = 0;
            renderSize.y = 32;
        } else {
            velocity.y = FX32(3);
            timer = 28;
            accelV = ITEM_GRAVITY;
            targetVelocity.x = FX32(1);
            targetVelocity.y = ITEM_FALL_SPEED;
            targetVelocity.z = 0;
        }
        updateLiquids(ITEM_GRAVITY);
        spriteFlags = getItemFlags();
        liquidFlag = false;
        if (hitDirection == Block::DOWNWARDS) {
            accelV = FX32(-0.0625);
            targetVelocity.x = FX32(1);
            targetVelocity.y = FX32(-2);
            targetVelocity.z = 0;
            timer = 28;
        }
        return true;
    }

    updateVerticalVelocity();
    applyMovement();
    updateFrame(3);
    bool over = false;
    if (timer != 0) {
        timer--;
    } else {
        over = true;
        if (hitDirection == Block::DOWNWARDS)
            position.y += FX32(12);
    }
    if (over) {
        Game::addPlayerCoin((s8)playerID);
        if (Game::getPlayerCount() == 1) {
            getScorePointsRegular(0, 0, 0, playerID);
        } else {
            s32 coins = Game::getPlayerCoins((s8)playerID) - 1;
            if (coins < 0)
                coins = 7;                  // that was the eighth: they are a star now
            Effects::spawn(Effects::EFFECT_RED_COINS, position, 0, 0, playerID, coins);
        }
        Base::destroy();
    }
    return true;
}

bool Item::fallState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = ITEM_FALL_SPEED;
        targetVelocity.z = 0;
        accelV = ITEM_GRAVITY;
        phase = 0;
        linkTimer = 0;
        dropState = DROP_FIRST_LOOK;
        dropSensor.flags = CollisionMgr::SENSOR_DONT_MOVE | CollisionMgr::SENSOR_CEILING_SLOPES;
        dropSensor.x = 0;
        dropSensor.y = 0;
        collisionMgr.init(this, &dropSensor, &tallTopSensor, &sideSensor, NULL);
        collisionMgr.lastPosition.x = position.x;
    } else {
        if (linkTimer == 0)
            checkConsume();
        updateVerticalVelocity();
        applyMovement();
        if (velocity.y <= 0) {
            if (linkTimer == 0) {
                activeCollider.link();
                linkTimer = 1;
            }
            updateDrop();
        }
    }
    return true;
}

bool Item::thrownDownState()
{
    return updateThrown();
}

bool Item::thrownUpState()
{
    return updateThrown();
}

bool Item::megaMushroomState()
{
    if (updateStep == 0) {
        collisionMgr.init(this, &bottomSensor, &megaTopSensor, &megaSideSensor, NULL);
        collisionMgr.lastPosition.x = position.x;
        if (movementState == MOVES) {
            velocity.x = velocitiesX[direction];
            velocity.y = FX32(2);
        } else {
            velocity.x = 0;
            velocity.y = 0;
        }
        updateLiquids(ITEM_GRAVITY);
        phase = MEGA_GROWING;
        updateStep++;
        itemModel.init(ANIM_GROW, FrameCtrl::ONCE, FX32(1), 0);
        return true;
    }

    if (phase == MEGA_GROWING) {
        if (((itemModel.frameController.currentFrame + FX32(1)) & ~0xFFF) == FX32(70))
            activeCollider.link();
        if (itemModel.finished()) {
            position.z = FX32(192);
            renderBlock = false;
            phase = MEGA_GROWN;
            frameTimer = 20;
            itemModel.init(ANIM_WALK, FrameCtrl::LOOPING, FX32(1), 0);
            activeCollider.link();
        }
    } else if (phase == MEGA_GROWN) {
        if (frameTimer == 0)
            phase = MEGA_MOVING;
    } else {
        updateVerticalVelocity();
        applyMovement();
        if (spawnBehavior == SPAWN_THROWN && velocity.y <= 0) {
            activeCollider.link();
            spawnBehavior = SPAWN_BOUNCE;
        }
        CollisionResponse touched = updateCollisionSensors();
        if (checkCrushed()) {
            crush();
            return true;
        }
        if ((touched & TOUCHES_BOTTOM) != 0) {
            if (!quicksandFlag) {
                velocity.y = FX32(2);
                direction = getHorizontalDirectionToPlayer(position) ^ 1;
                velocity.x = velocitiesX[direction];
            }
            if (movementState == WAITS_FOR_GROUND) {
                velocity.x = velocitiesX[direction];
                movementState = MOVES_AFTER_GROUND;
            }
        }
        if ((touched & TOUCHES_TOP) != 0)
            velocity.y = FX32(-1);
        if ((touched & TOUCHES_SIDES) != 0) {
            direction ^= 1;
            velocity.x = -velocity.x;
        }
        updateLiquids(ITEM_GRAVITY);
        if (!checkConsume())
            checkInWall();
    }
    itemModel.update();
    return true;
}

bool Item::starState()
{
    if (updateStep == 0) {
        if (movementState == MOVES) {
            velocity.x = velocitiesX[direction];
            velocity.y = FX32(4);
        } else {
            velocity.x = 0;
            velocity.y = 0;
        }
        updateLiquids(ITEM_GRAVITY);
        updateStep++;
        return true;
    }

    updateVerticalVelocity();
    applyMovement();
    CollisionResponse touched = updateCollisionSensors();
    if ((touched & TOUCHES_BOTTOM) != 0) {
        if (!quicksandFlag)
            velocity.y = FX32(4);
        if (movementState == WAITS_FOR_GROUND) {
            velocity.x = velocitiesX[direction];
            movementState = MOVES_AFTER_GROUND;
        }
    }
    if ((touched & TOUCHES_TOP) != 0)
        velocity.y = FX32(-2);
    if ((touched & TOUCHES_SIDES) != 0) {
        direction ^= 1;
        velocity.x = -velocity.x;
    }
    updateLiquids(ITEM_GRAVITY);
    if (checkCrushed()) {
        crush();
        return true;
    }
    spriteFlags = getItemFlags();
    if (!checkConsume())
        checkInWall();
    if (starTimer == 0) {
        starPalette = (starPalette + 1) & 1;
        starTimer = 8;
    }
    return true;
}

bool Item::mushroomState()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.x = movementState == MOVES ? mushroomVelocitiesX[direction] : 0;
        return true;
    }

    updateVerticalVelocity();
    applyMovement();
    updateBigBounce();
    if (!bigBounces) {
        CollisionResponse touched = updateCollisionSensors();
        if ((touched & TOUCHES_BOTTOM) != 0) {
            if (spawnBehavior == SPAWN_BIG_BOUNCE || specialDrop == DROPPED_STILL)
                velocity.x = velocitiesX[direction];
            if (movementState == WAITS_FOR_GROUND) {
                velocity.x = mushroomVelocitiesX[direction];
                movementState = MOVES_AFTER_GROUND;
            }
        }
        if ((touched & TOUCHES_SIDES) != 0) {
            direction ^= 1;
            velocity.x = -velocity.x;
        }
        if ((touched & TOUCHES_TOP) != 0)
            velocity.y = FX32(-1);
        updateLiquids(ITEM_GRAVITY);
        if (checkCrushed()) {
            crush();
            return true;
        }
    }
    spriteFlags = getItemFlags();
    if (spawnBehavior == SPAWN_THROWN && velocity.y <= 0) {
        activeCollider.link();
        spawnBehavior = SPAWN_BOUNCE;
    }
    if (!checkConsume())
        checkInWall();
    bounceToMusic();

    if (isMushroom()) {
        switch (wobbleStep) {
        case 0:
            scale.y += FX32(0.03125);
            if (scale.y >= FX32(1.25)) {
                scale.y = FX32(1.25);
                wobbleStep++;
            }
            break;
        case 1:
            scale.y -= FX32(0.03125);
            if (scale.y <= FX32(1)) {
                scale.y = FX32(1);
                wobbleStep++;
            }
            break;
        case 2:
            scale.x += FX32(0.046875);
            if (scale.x >= FX32(1.1875)) {
                scale.x = FX32(1.1875);
                wobbleStep++;
            }
            break;
        default:
            scale.x -= FX32(0.046875);
            if (scale.x <= FX32(1)) {
                scale.x = FX32(1);
                wobbleStep++;
            }
            break;
        }
        wobbleStep &= 3;
    }
    return true;
}

bool Item::lyingState()
{
    if (updateStep == 0) {
        updateStep++;
        return true;
    }

    updateVerticalVelocity();
    applyMovement();
    updateBigBounce();
    if (!bigBounces) {
        CollisionResponse touched = updateCollisionSensors();
        if ((touched & TOUCHES_BOTTOM) != 0) {
            velocity.y = 0;
            velocity.x = 0;
        }
        if ((touched & TOUCHES_TOP) != 0)
            velocity.y = FX32(-1);
        updateLiquids(ITEM_GRAVITY);
        if (checkCrushed()) {
            crush();
            return true;
        }
    }
    spriteFlags = getItemFlags();
    if (spawnBehavior == SPAWN_THROWN) {
        if (!fromEnemy) {
            if (velocity.y <= 0) {
                activeCollider.link();
                spawnBehavior = SPAWN_BOUNCE;
            }
        } else {
            countDown(timer);
            if (timer == 1) {
                activeCollider.link();
                spawnBehavior = SPAWN_BOUNCE;
            }
        }
    }
    updateFlowerScale();
    bounceToMusic();
    if (!checkConsume())
        checkInWall();
    return true;
}

void Item::crush()
{
    Vec3 middle = position;
    middle.y += FX32(8);
    middle.z = FX32(512);
    spawnSmoke(middle);
    SND::playSFX(SFX_CRUSHED, &position);
    Base::destroy();
}

bool Item::fallFromAboveState()
{
    if (updateStep == 0) {
        updateStep++;
        targetVelocity.x = 0;
        targetVelocity.y = ITEM_FALL_SPEED;
        targetVelocity.z = 0;
        accelV = ITEM_DROP_GRAVITY;
        velocity.x = 0;
        velocity.y = 0;
        phase = 0;
        dropTimer = 64;
        shrinks = false;
        dropState = DROP_FIRST_LOOK;
        dropSensor.flags = CollisionMgr::SENSOR_DONT_MOVE | CollisionMgr::SENSOR_CEILING_SLOPES;
        dropSensor.x = 0;
        dropSensor.y = 0;
        collisionMgr.init(this, &dropSensor, &tallTopSensor, &sideSensor, NULL);
        collisionMgr.lastPosition.x = position.x;
        return true;
    }

    bool mega = type == TYPE_MEGA_MUSHROOM;
    if (phase == 0) {
        if (!hasFixedDrop) {
            position.x = Game::getPlayer(playerID)->position.x;
            position.y = FX32(-32) - Stage::cameraY[playerID];
        } else {
            position.x = fixedDropX + Stage::cameraX[playerID];
        }

        fx32 smallest = mega ? FX32(0.4375) : FX32(1);
        fx32 largest = mega ? FX32(0.625) : FX32(1.5);
        fx32 step = mega ? FX32(0.03125) : FX32(0.0625);
        if (!shrinks) {
            scale.x += step;
            if (scale.x >= largest) {
                scale.x = largest;
                shrinks = true;
            }
        } else {
            scale.x -= step;
            if (scale.x <= smallest) {
                scale.x = smallest;
                shrinks = false;
            }
        }
        scale.y = scale.x;

        if (dropTimer != 0) {
            dropTimer--;
        } else {
            scale.x = smallest;
            scale.y = smallest;
            phase = 1;
            activeCollider.link();
        }
    } else {
        checkConsume();
        updateVerticalVelocity();
        applyMovement();
        updateDrop();
        updateFlowerScale();
    }
    if (type == TYPE_MEGA_MUSHROOM)
        itemModel.update();
    return true;
}

// It falls through what it was in when it appeared, and lands on the next thing.
void Item::updateDrop()
{
    if (dropState == DROP_ABOVE_SCREEN) {
        if (position.y - FX32(16) <= -Stage::cameraY[playerID])
            dropState = DROP_FIRST_LOOK;
        return;
    }
    if (dropState == DROP_FIRST_LOOK) {
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        if (!updateLiquidPhysics(position, ITEM_DROP_GRAVITY))
            targetVelocity.y = ITEM_FALL_SPEED;
        if (ground == CollisionMgr::NOTHING) {
            dropState = DROP_LANDING;
            dropSensor.flags = CollisionMgr::SENSOR_POINT;
        } else {
            dropState = DROP_THROUGH;
        }
        return;
    }
    if (dropState == DROP_THROUGH) {
        CollisionMgr::Result ground = collisionMgr.updateGroundCollision();
        if (!updateLiquidPhysics(position, ITEM_DROP_GRAVITY))
            targetVelocity.y = ITEM_FALL_SPEED;
        if ((ground & CollisionMgr::GROUND_PLATFORM) != 0 || ground == CollisionMgr::NOTHING) {
            dropState = DROP_LANDING;
            dropSensor.flags = CollisionMgr::SENSOR_POINT;
        }
        return;
    }
    if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING) {
        velocity.y = 0;
        accelV = ITEM_GRAVITY;
        startMovingState();
        if (type == TYPE_MEGA_MUSHROOM)
            activeCollider.link();
    }
    if (!updateLiquidPhysics(position, ITEM_DROP_GRAVITY))
        targetVelocity.y = ITEM_FALL_SPEED;
}

bool Item::comeOutDownState()
{
    applyVelocity();
    if (position.y <= targetY) {
        position.y = targetY;
        startMoving();
        if (spawnBehavior != SPAWN_THROWN)
            activeCollider.link();
    }
    updateFlowerScale();
    return true;
}

bool Item::comeOutUpState()
{
    applyVelocity();
    if (position.y >= targetY - FX32(8)) {
        if (spawnBehavior != SPAWN_THROWN)
            activeCollider.link();
        checkConsume();
    }
    if (position.y >= targetY) {
        position.y = targetY;
        startMoving();
    }
    updateFlowerScale();
    return true;
}

void Item::startMoving()
{
    targetVelocity.x = FX32(1);
    targetVelocity.y = ITEM_FALL_SPEED;
    targetVelocity.z = 0;
    accelV = ITEM_GRAVITY;
    velocity.y = 0;
    isComingOut = false;
    spriteFlags = getItemFlags();
    startMovingState();
}

u8 Item::getItemFlags() const
{
    if (StageLayout::getBackgroundScreenID(0) == SCREEN_FLAT_ITEMS)
        return OAM::PRIORITY_0;
    return getSpriteFlags(0);
}

u16 StageLayout::getBackgroundScreenID(s32 playerID)
{
    return backgroundScreenIDs[playerID];
}

void Item::updateSparkles()
{
    if (type != TYPE_BLUE_SHELL || !fromEnemy)
        return;
    countDown(sparkleTimer);
    if (sparkleTimer != 0)
        return;
    sparkleTimer = 4;
    Vec3 place = position;
    u32 spot = Net::getRandomBelow(14);
    place.x += sparkleOffsetsX[spot];
    place.y += sparkleOffsetsY[spot] + FX32(8);
    Effects::spawn(Effects::EFFECT_SHINE, place, -1);
}

void Item::updateBigBounce()
{
    if (!bigBounces)
        return;
    countDown(bigBounceTimer);
    if (bigBounceTimer == 0)
        bigBounces = false;
}

void Item::checkInWall()
{
    Vec3 middle = Vec3::add(position, centerOffset);
    if (!CollisionMgr::scanSolidTile(middle.x, middle.y))
        return;
    Vec3 place = position;
    activeCollider.unlink();
    permanentDestroy = true;
    for (s32 i = 0; i < Game::getPlayerCount(); i++) {
        Player* player = Game::getPlayer(i);
        if (player != NULL && player->linkedActor == this)
            player->removeLinkedActor(*this);
    }
    VEC_Add(&place, &centerOffset, &place);
    Particle::Handler::createSmokePuff(place);
    SND::playSFX(SFX_CRUSHED, &position);
    destroy(true);
}

bool Item::checkConsume()
{
    enum { NOT_TAKEN, TAKEN, TAKEN_ONE_UP, TAKEN_STORED };

    Player* player = collidedPlayer;
    if (player == NULL || collidedPlayerID == -1)
        return false;
    s8 taker = collidedPlayerID;
    s8 powerup = player->currentPowerup;
    if (player->mainState == &Player::fenceTurnState || player->noItemTimer != 0 || powerup != player->runtimePowerup) {
        collidedPlayer = NULL;
        collidedPlayerID = -1;
        return false;
    }

    u32 taken = NOT_TAKEN;
    u8 stored = Game::getPlayerInventoryPowerup(taker);
    if (spawnItem == ITEM_STAR) {
        player->applyStarman(600);
        SND::playSFX(SFX_STARMAN, &position);
        taken = TAKEN;
    } else if (spawnItem == ITEM_ONE_UP) {
        player->onOneUpCollected();
        taken = TAKEN_ONE_UP;
    } else if (spawnItem == ITEM_MEGA_MUSHROOM) {
        if (powerup == POWERUP_MEGA) {
            storePowerup(taker, STORED_MEGA_MUSHROOM, stored);
            taken = TAKEN_STORED;
        } else if (player->applyPowerup(POWERUP_MEGA)) {
            taken = TAKEN_STORED;               // no points
        }
    } else if (spawnItem == ITEM_BLUE_SHELL) {
        if (powerup == POWERUP_MEGA || powerup == POWERUP_SHELL) {
            storePowerup(taker, STORED_BLUE_SHELL, stored);
            taken = TAKEN_STORED;
        } else if (player->applyPowerup(POWERUP_SHELL)) {
            taken = TAKEN;
        }
    } else if (type == TYPE_FLOWER) {
        if (powerup == POWERUP_MEGA || powerup == POWERUP_SHELL || powerup == POWERUP_FIRE) {
            storePowerup(taker, STORED_FLOWER, stored);
            taken = TAKEN_STORED;
        } else if (player->applyPowerup(POWERUP_FIRE)) {
            taken = TAKEN;
        }
    } else if (type == TYPE_MUSHROOM) {
        if (powerup == POWERUP_MEGA || powerup == POWERUP_FIRE || powerup == POWERUP_SUPER || powerup == POWERUP_SHELL) {
            storePowerup(taker, STORED_MUSHROOM, stored);
            taken = TAKEN_STORED;
        } else if (player->applyPowerup(POWERUP_SUPER)) {
            taken = TAKEN;
        }
    } else if (spawnItem == ITEM_MINI_MUSHROOM) {
        if (powerup == POWERUP_MEGA || powerup == POWERUP_MINI) {
            storePowerup(taker, STORED_MINI_MUSHROOM, stored);
            taken = TAKEN_STORED;
        } else if (player->applyPowerup(POWERUP_MINI)) {
            player->startPowerupTimer();
            taken = TAKEN;
        }
    }
    if (taken == NOT_TAKEN)
        return false;
    if (taken == TAKEN)
        getCollectablePoints(4, taker);
    else if (taken == TAKEN_ONE_UP)
        getCollectablePoints(8, taker);
    Base::destroy();
    return true;
}

void Item::storePowerup(s32 playerID, u8 powerup, u8 stored)
{
    bool better = false;
    if (stored == STORED_NONE)
        better = true;
    else if (stored == STORED_BLUE_SHELL)
        better = powerup == STORED_MINI_MUSHROOM || powerup == STORED_MEGA_MUSHROOM;
    else if (stored == STORED_MINI_MUSHROOM)
        better = powerup == STORED_BLUE_SHELL || powerup == STORED_MEGA_MUSHROOM;
    else if (stored == STORED_FLOWER)
        better = powerup >= STORED_BLUE_SHELL && powerup <= STORED_MEGA_MUSHROOM;
    else if (stored == STORED_MUSHROOM)
        better = powerup != STORED_MUSHROOM;
    if (better) {
        StageHUD::giveItem(playerID, powerup);
        return;
    }
    if (playerID == (s32)Game::localPlayerID)
        SND::playSFX(SFX_ITEM_STORED);
    getCollectablePoints(4, playerID);
}

// A flower stretches and flattens twice, then stands for a while.
void Item::updateFlowerScale()
{
    if (type != TYPE_FLOWER)
        return;
    countDown(flowerTimer);
    switch (flowerStep) {
    case 0:
        if (flowerTimer == 0)
            flowerStep++;
        break;
    case 1:
    case 5:
        scale.x -= FLOWER_STEP;
        scale.y += FLOWER_STEP;
        if (scale.y >= FX32(1.2)) {
            scale.x = FX32(0.8);
            scale.y = FX32(1.2);
            flowerStep++;
        }
        break;
    case 2:
    case 6:
        scale.x += FLOWER_STEP;
        scale.y -= FLOWER_STEP;
        if (scale.x >= FX32(1)) {
            scale.x = FX32(1);
            scale.y = FX32(1);
            flowerStep++;
        }
        break;
    case 3:
    case 7:
        scale.x += FLOWER_STEP;
        scale.y -= FLOWER_STEP;
        if (scale.x >= FX32(1.2)) {
            scale.x = FX32(1.2);
            scale.y = FX32(0.8);
            flowerStep++;
        }
        break;
    case 4:
    case 8:
        scale.x -= FLOWER_STEP;
        scale.y += FLOWER_STEP;
        if (scale.y >= FX32(1)) {
            scale.x = FX32(1);
            scale.y = FX32(1);
            if (flowerStep == 8) {
                flowerStep = 0;
                flowerTimer = 100;
            } else {
                flowerStep++;
            }
        }
        break;
    }
}

void Item::bounceToMusic()
{
    if ((collisionMgr.collisionResult & CollisionMgr::GROUND_ANY) != 0 && SND::bgmVariables[2] > 0)
        velocity.y = FX32(2);
}

void Item::updateDespawnTimer()
{
    if (Game::getPlayerCount() == 1 || despawnTimer == 0)
        return;
    countDown(despawnTimer);
    if (despawnTimer >= DESPAWN_BLINK_TIME)
        return;
    if (despawnTimer == 0) {
        Base::destroy();
        return;
    }
    if (blinkTimer != 0) {
        blinkTimer--;
        return;
    }
    blinkTimer = 4;
    blinks ^= 1;
    visible = !blinks;
}

void Item::startDespawnTimer()
{
    if (Game::getPlayerCount() != 2)
        return;
    despawnTimer = DESPAWN_TIME;
    blinkTimer = 4;
    blinks = false;
}

// The block below it was hit: it jumps away from there.
void Item::onBlockHit()
{
    if (bigBounces)
        return;
    velocity.y = FX32(2.5);
    if (isMushroom()) {
        velocity.x = mushroomVelocitiesX[blockHitDirection];
        direction = blockHitDirection;
    } else if (type == TYPE_STAR) {
        velocity.x = velocitiesX[blockHitDirection];
        direction = blockHitDirection;
    }
}

bool Item::updateState()
{
    if (!isSet(updateFunction))
        switchState(&Item::lyingState);
    return (this->*updateFunction)();
}

bool Item::switchState(StateFunction function)
{
    if (updateFunction == function)
        return true;
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
    return true;
}

void Item::activeCallback(ActiveCollider& self, ActiveCollider& other)
{
    Item& item = (Item&)*self.owner;
    StageActor& actor = *other.owner;
    if (actor.actorType == ACTOR_STAGE_ENTITY) {
        if (actor.id != OBJECT_HIT_BLOCK)
            return;
        item.touchedBlock = true;
        if (item.activeCollider.intersectionDistY[GROUP_ENTITY] >= 0)
            return;
        item.position.x += item.activeCollider.intersectionDistX[GROUP_ENTITY] * 2;
        item.velocity.x = -item.velocity.x;
        return;
    }
    s8 playerID = -1;
    Player* player = NULL;
    if (actor.actorType == ACTOR_PLAYER) {
        playerID = actor.linkedPlayerID;
        player = (Player*)&actor;
    }
    item.collidedPlayerID = playerID;
    item.collidedPlayer = playerID == -1 ? NULL : player;
}

bool Item::loadResources()
{
    void* block = FS::Cache::loadFile(FILE_BLOCK_MODEL, false);
    if (block != NULL) {
        NNSG3dResMdl* model = NNS_G3dGetMdlByIdx(NNS_G3dGetMdlSet(block), 0);
        blockPaletteBase = NNS_G3dGetMatDataByIdx(NNS_G3dGetMat(model), 0)->texPlttBase;
    }
    FS::Cache::loadFile(FILE_BLOCK_MODEL, false);
    FS::Cache::loadFile(FILE_MEGA_MUSHROOM_MODEL, false);
    FS::Cache::loadFile(FILE_MEGA_MUSHROOM_ANIM, false);
    return true;
}

Object* CardItem::construct()
{
    return new CardItem;
}

Object* Item::construct()
{
    return new Item;
}
