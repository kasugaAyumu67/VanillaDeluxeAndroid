// ov010
#include "Actors/Coin.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageItems.hpp"
#include "Game/StageObjects.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Physics/TileSensor.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

enum {
    OBJECT_COIN = 0x42,
    OBJECT_BC = 0xBC,
    OBJECT_HIT_BLOCK = 0xF0,
    OBJECT_BROKEN_BLOCK = 0xF1
};

enum { SPRITE_COIN = 15, SPRITE_BUBBLE = 21 };       // the first ones in Stage::anmTilesOamTable

enum { SFX_COIN_BOUNCE = 0x170 };

#define COIN_GRAVITY -0x280
#define COIN_FALL_SPEED FX32(-8)
#define WRAP_WIDTH FX32(256)

const Coin::StateFunction Coin::defaultFunction = &Coin::defaultState;
const Coin::StateFunction Coin::jumpFunction = &Coin::jumpState;
const Coin::StateFunction Coin::fallFunction = &Coin::fallState;
const Coin::StateFunction Coin::detachedFunction = &Coin::detachedState;
const Coin::StateFunction Coin::floatFunction = &Coin::floatState;
const Coin::StateFunction Coin::bubbleFunction = &Coin::bubbleState;
const Coin::StateFunction Coin::blockFloatWaitFunction = &Coin::blockFloatWaitState;
const Coin::StateFunction Coin::blockFloatFunction = &Coin::blockFloatState;
const Coin::StateFunction Coin::collectedFunction = &Coin::collectedState;
const Coin::StateFunction Coin::blockJumpFunction = &Coin::blockJumpState;

const s16 Coin::bubbleAngles[3] = { 0, 0x1000, 0x2000 };
const fx32 Coin::detachedVelocitiesX[2] = { 0x555, -0x555 };
const fx32 Coin::blockJumpVelocitiesX[2] = { FX32(1), FX32(-1) };
const fx32 Coin::floatingVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const u32 Coin::fallSpeedLimits[3] = { FX32(1), FX32(3), FX32(4) };
const u32 Coin::fallSpeedExcess[3] = { 0, FX32(1), FX32(4) };
const fx32 Coin::bubbleSpawnOffsetsX[3] = { 0, FX32(48), FX32(24) };
const fx32 Coin::bubbleSpawnOffsetsY[3] = { 0, 0, FX32(16) };
const CollisionMgr::PointSensor Coin::bottomSensor(CollisionMgr::SENSOR_POINT, 0, 0);
const CollisionMgr::PointSensor Coin::topSensor(CollisionMgr::SENSOR_POINT, 0, FX32(16));
const CollisionMgr::PointSensor Coin::sideSensor(CollisionMgr::SENSOR_POINT, FX32(8), FX32(8));
const u32 Coin::fallSpeedMasks[3] = { 0x1FFF, 0x3FFF, 0x7FFF };
const fx32 Coin::bounceVelocitiesY[4] = { 0, FX32(2), FX32(1), 0 };
const fx32 Coin::blockFloatVelocitiesY[5] = { 0x555, 0x6AA, FX32(0.5), 0x6AA, 0x555 };
const fx32 Coin::slopeVelocitiesX[5] = { FX32(0.5), FX32(0.375), FX32(0.25), FX32(0.125), 0 };
const fx32 Coin::blockFloatVelocitiesX[5] = { -0x555, -0x300, 0, 0x300, 0x555 };
const fx32 Coin::jumpVelocitiesY[8] = {
    FX32(3.5), FX32(4), FX32(2.5), FX32(3), FX32(2), FX32(2.75), FX32(3.25), FX32(3.75)
};

const ActorProfile Coin::profile = { Coin::construct, OBJECT_COIN, 0x9E, NULL };
const ColliderInfo Coin::colliderInfo = { FX32(-8), FX32(16), FX32(8), 0, NULL, Coin::bottomCallback, NULL };

// Of what the coin lies on: the slope's angle without its sign. An index of slopeVelocitiesX.
static inline u16 getSteepness(u16 angle)
{
    if (angle >= 0x2D16)
        return 0;
    if (angle >= 0x2000)
        return 1;
    if (angle >= 0x12EA)
        return 2;
    if (angle >= 0x9FB)
        return 3;
    return 4;
}

inline void Coin::startFalling()
{
    targetVelocity.x = FX32(4);
    targetVelocity.y = COIN_FALL_SPEED;
    targetVelocity.z = 0;
    accelV = COIN_GRAVITY;
}

inline fx32 Coin::getRandomSpeed(u32 random) const
{
    u32 speed = speedMask & random;
    if (speed >= speedLimit)
        speed -= speedExcess;
    return random & 1 ? -speed : speed;
}

// On the ground: false when it doesn't bounce any more.
inline bool Coin::bounce()
{
    velocity.y = 0;
    if (bounces >= BOUNCE_COUNT)
        return false;
    bounces++;
    if (bounces == 1)
        SND::playSFX(SFX_COIN_BOUNCE, &position);
    velocity.y = bounceVelocitiesY[bounces];
    return true;
}

inline void Coin::bounceOffCeiling()
{
    if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING) != CollisionMgr::NOTHING)
        velocity.y = FX32(-2);
}

inline void Coin::bounceOffWalls()
{
    if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING)
        velocity.x = -velocity.x;
}

void Coin::detach(s32 direction)
{
    if (updateFunction == &detachedFunction)
        return;
    switchState(&detachedFunction);
    velocity.x = detachedVelocitiesX[direction];
    velocity.y = 0;
}

void Coin::setOwnerBlock(u32 guid)
{
    blockGUID = guid;
}

void Coin::updateAnimation()
{
}

s32 Coin::onRender()
{
    if (hidden)
        return 1;

    if (inLiquid) {
        if (!inBubble) {
            OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_COIN + frame], position.x, position.y + FX32(8),
                            (OAM::Flags)getSpriteFlags(0), 0, 3, &liquidScale, 0, NULL, OAM::SETTINGS_NONE);
        } else {
            // The bubble is in front and behind in turns.
            if (bubbleFrame != 0)
                renderBubble();
            OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_COIN + frame], position.x, position.y + FX32(8),
                            OAM::PRIORITY_0, 0, 3, NULL, 0, NULL, OAM::SETTINGS_NONE);
            if (bubbleFrame == 0)
                renderBubble();
        }
        return 1;
    }

    u32 sprite = type == TYPE_NORMAL ? AnimatedTiles::coinFrame : frame;
    OAM::Flags flags = (OAM::Flags)getSpriteFlags(0);
    if (type == TYPE_NORMAL && fenceLayer != 0)
        flags = OAM::PRIORITY_2;
    sprite += SPRITE_COIN;
    OAM::drawSprite(Stage::anmTilesOamTable[sprite], position.x, position.y + FX32(8), flags, 0, 3, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
    if (Game::wrapType == 1) {
        // At both ends of the stage.
        bool twice = false;
        Vec3 place = position;
        if (place.x < FX32(8)) {
            place.x += WRAP_WIDTH;
            twice = true;
        } else if (place.x > WRAP_WIDTH - FX32(8)) {
            place.x -= WRAP_WIDTH;
            twice = true;
        }
        if (twice) {
            OAM::drawSprite(Stage::anmTilesOamTable[sprite], place.x, place.y + FX32(8), flags, 0, 3, NULL, 0, NULL,
                            OAM::NO_WRAP);
        }
    }
    return 1;
}

void Coin::renderBubble() const
{
    OAM::drawSprite(Stage::anmTilesOamTable[SPRITE_BUBBLE + bubbleFrame], position.x, position.y + FX32(8),
                    OAM::PRIORITY_0, 0, 3, &bubbleScale, 0, NULL, OAM::SETTINGS_NONE);
}

bool Coin::updateMain()
{
    collider.unlink();
    updateState();
    if (type == TYPE_BUBBLE || type == TYPE_THREE_BUBBLES) {
        if (!skipRender())
            permanentDestroy = true;
    }
    updateFrames();
    updateBubbleScale();
    destroyInactive(0);
    collider.updatePosition();
    return true;
}

void Coin::onStageBeaten(Player& player)
{
    Vec3 middle = position;
    getScorePointsRegular(0, 0, FX32(24), player.linkedPlayerID);
    Game::addPlayerCoin(player.linkedPlayerID);
    VEC_Add(&middle, &centerOffset, &middle);
    SND::playSFX(SFX_HIT, &middle);
    destroy(true);
}

s32 Coin::onDestroy()
{
    collider.unlink();
    return 1;
}

s32 Coin::onCreate()
{
    spawnPosition = position;
    position.x += FX32(8);
    position.y -= FX32(16);
    u32 bits = settings;
    type = bits & 0xF;
    direction = bits >> SETTING_DIRECTION_SHIFT & 0xF;
    fenceLayer = 0;
    if (type == TYPE_NORMAL)
        fenceLayer = bits >> SETTING_FENCE_LAYER_SHIFT & 0xF;
    bubbleNumber = bits >> SETTING_BUBBLE_SHIFT & 0xF;
    lifeTimer = LIFE_TIME;
    blinkTimer = 4;
    hidden = false;
    quicksandFlag = false;
    inLiquid = false;
    inBubble = false;
    bubblesLeft = 0;
    collectingPlayerID = 0;
    ignoresBlocks = false;
    bubbleFrame = 0;
    scale.x = FX32(1.125);
    scale.y = FX32(1.125);
    scale.z = FX32(1.125);
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    collider.init(this, colliderInfo, TILE_COIN, 0, NULL);
    if (fenceLayer != 0)
        collider.layerID = layerFlag[fenceLayer];
    else
        collider.layerID = 0;
    updateLiquids(COIN_GRAVITY);

    if (type == TYPE_NORMAL) {
        if (bits & SETTING_HALF_TILE_DOWN)
            position.y -= FX32(8);
        if (bits & SETTING_HALF_TILE_RIGHT)
            position.x += FX32(8);
        if (liquidFlag) {
            inLiquid = true;
            liquidScaleStep = 0;
            liquidScale.x = FX32(1);
            liquidScale.y = FX32(1);
        }
        if (Stage::stageLayout->isTileCleared((u32)spawnPosition.x >> 12 & 0xFFFF, (u16)-(spawnPosition.y >> 12))) {
            *Stage::spawningFlags |= Stage::OBJECT_SPAWNED;
            return 0;
        }
        switchState(&defaultFunction);
        return 1;
    }

    if (type == TYPE_CHEEP_CHEEP_TRAIL) {
        switchState(&defaultFunction);
        prepareBubble();
        inBubble = false;
    } else if (type == TYPE_BUBBLE) {
        prepareBubble();
        direction = getHorizontalDirectionToPlayer(position);
        switchState(&bubbleFunction);
    } else if (type == TYPE_THREE_BUBBLES) {
        prepareBubble();
        direction = getHorizontalDirectionToPlayer(position);
        bubbleNumber = 2;
        bubblesLeft = 2;
        switchState(&bubbleFunction);
    } else if (type == TYPE_FALLING) {
        u32 speed = bits >> SETTING_SPEED_SHIFT & 0xF;
        speedMask = fallSpeedMasks[speed];
        speedLimit = fallSpeedLimits[speed];
        speedExcess = fallSpeedExcess[speed];
        switchState(&fallFunction);
    } else if (type == TYPE_FLOATING) {
        prepareBubble();
        inBubble = false;
        velocity.x = floatingVelocitiesX[direction];
        velocity.y = 0;
        velocity.z = 0;
        switchState(&floatFunction);
    } else if (type == TYPE_BLOCK_FLOATING) {
        prepareBubble();
        inBubble = false;
        u32 way = bits >> SETTING_SPEED_SHIFT & 0xF;
        velocity.x = blockFloatVelocitiesX[way];
        velocity.y = blockFloatVelocitiesY[way];
        visible = false;
        liquidFlag = false;
        quicksandFlag = true;
        switchState(&blockFloatWaitFunction);
    } else if (type == TYPE_COLLECTED) {
        collectingPlayerID = bits >> SETTING_PLAYER_SHIFT & 0xF;
        if ((s8)collectingPlayerID >= Game::PLAYER_MAX)
            collectingPlayerID = Game::getLocalPlayer()->linkedPlayerID;
        switchState(&collectedFunction);
        SND::playSFX(SFX_COIN, &position);
        Coin::onRender();
    } else if (type == TYPE_BLOCK_JUMPING) {
        switchState(&blockJumpFunction);
        Coin::onRender();
    } else if (type == TYPE_JUMPING_HIGH) {
        position.y += FX32(17);
        speedMask = 0xFFF;
        speedLimit = FX32(1);
        speedExcess = 0;
        switchState(&jumpFunction);
    } else {
        if (type == TYPE_JUMPING_UP)
            position.y += FX32(17);
        speedMask = 0xFFF;
        speedLimit = FX32(1);
        speedExcess = 0;
        switchState(&jumpFunction);
    }

    if (type == TYPE_FLOATING) {
        activeSize.x = 192;
        activeSize.y = 64;
        renderSize.x = 192;
        renderSize.y = 64;
    } else if (type == TYPE_CHEEP_CHEEP_TRAIL) {
        activeSize.x = 320;
        activeSize.y = 64;
        renderSize.x = 320;
        renderSize.y = 64;
    } else {
        activeSize.x = 128;
        activeSize.y = 64;
        renderSize.x = 128;
        renderSize.y = 64;
    }
    viewOffset.x = 0;
    viewOffset.y = 8;
    return 1;
}

void Coin::prepareBubble()
{
    inBubble = true;
    inLiquid = true;
    ignoresBlocks = true;
    liquidScaleStep = 0;
    bubbleScaleSpeed = 0;
    liquidScale.x = FX32(1);
    liquidScale.y = FX32(1);
    bubbleScale.x = FX32(1);
    bubbleScale.y = FX32(1);
    bubbleScaleStep = Net::getRandomBelow(2) << 1;
}

bool Coin::blockJumpState()
{
    if (updateStep == 0) {
        updateStep++;
        startFalling();
        velocity.x = blockJumpVelocitiesX[direction];
        velocity.y = FX32(3.25);
        velocity.z = 0;
        collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
        bounces = 0;
        isSolid = false;
        throughTimer = 6;
        properties |= SPLASHES;
    } else if (updateStep != -1) {
        if (updateCollider())
            return true;
        updateVerticalVelocity();
        applyMovement();
        if (!isSolid) {
            countDown(throughTimer);
            if (throughTimer == 0)
                isSolid = true;
        }
        if (isSolid) {
            if (updateBottomSensor() != CollisionMgr::NOTHING) {
                if (!bounce())
                    velocity.x = 0;
            }
            bounceOffCeiling();
            bounceOffWalls();
            updateLiquids(COIN_GRAVITY);
        }
        updateLifeTime();
    }
    return true;
}

bool Coin::collectedState()
{
    if (updateStep == 0) {
        updateStep++;
        collectedTimer = 28;
        targetVelocity.x = FX32(1);
        targetVelocity.y = COIN_FALL_SPEED;
        targetVelocity.z = 0;
        accelV = -0x300;
        velocity.y = FX32(3);
        type = TYPE_COLLECTED;
    } else if (updateStep != -1) {
        updateVerticalVelocity();
        applyMovement();
        countDown(frameTimer);
        if (frameTimer == 0) {
            frame = (frame + 1) & 3;
            frameTimer = 3;
        }
        if (collectedTimer != 0) {
            collectedTimer--;
        } else {
            Game::addPlayerCoin((s8)collectingPlayerID);
            if (Game::getPlayerCount() == 1) {
                getScorePointsRegular(0, 0, 0, (s8)collectingPlayerID);
            } else {
                s32 coins = Game::getPlayerCoins((s8)collectingPlayerID) - 1;
                if (coins < 0)
                    coins = 7;              // that was the eighth: they are a star now
                spawnRedCoinNumber(position, coins, (s8)collectingPlayerID);
            }
            Stage::spawnActorEffect(*this, 0, 0, 2);
            Base::destroy();
        }
    }
    return true;
}

bool Coin::blockFloatState()
{
    if (updateStep == 0) {
        updateStep++;
        visible = true;
        floatTimer = 32;
    } else if (updateStep != -1) {
        if (collider.collisionResult & CollisionMgr::COLLECTED) {
            Base::destroy();
            return true;
        }
        applyVelocity();
        if (floatTimer != 0) {
            floatTimer--;
        } else {
            collider.link();
            updateLiquids(-0x300);
        }
        if (floatTimer == 1) {
            liquidFlag = true;
            quicksandFlag = false;
        }
        updateLiquidScale();
    }
    return true;
}

bool Coin::blockFloatWaitState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (ProcessManager::getObjectByID(blockGUID) == NULL)
            switchState(&blockFloatFunction);
    }
    return true;
}

bool Coin::bubbleState()
{
    if (updateStep == 0) {
        updateStep++;
        // Without FX_Cos() and FX_Sin(): the angles aren't negative.
        velocity.x = FX_Mul(FX_SinCosTable_[(bubbleAngles[bubbleNumber] >> 4) * 2 + 1], FX32(0.5));
        velocity.y = -FX_Mul(FX_SinCosTable_[(bubbleAngles[bubbleNumber] >> 4) * 2], FX32(0.5));
        if (direction != RIGHT)
            velocity.x = -velocity.x;
        bubbleSpawnPosition = position;
        bubbleSpawnPosition.x -= FX32(8);
        bubbleSpawnPosition.y += FX32(16);
    } else if (updateStep != -1) {
        updateCollider();
        applyVelocity();
        updateLiquidScale();
        if (bubblesLeft != 0) {
            Vec3 place = bubbleSpawnPosition;
            if (direction == RIGHT)
                place.x -= bubbleSpawnOffsetsX[bubblesLeft];
            else
                place.x += bubbleSpawnOffsetsX[bubblesLeft];
            place.y += bubbleSpawnOffsetsY[bubblesLeft];
            u32 bubble = (bubblesLeft - 1) << SETTING_BUBBLE_SHIFT | TYPE_BUBBLE;
            Actor::spawnActor(OBJECT_COIN, bubble, &place, NULL, NULL, NULL);
            bubblesLeft--;
        }
    }
    return true;
}

bool Coin::floatState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateCollider();
        applyVelocity();
        updateLiquidScale();
    }
    return true;
}

bool Coin::detachedState()
{
    if (updateStep == 0) {
        updateStep++;
        startFalling();
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        properties |= SPLASHES;
        bounces = 0;
    } else if (updateStep != -1) {
        if (updateCollider())
            return true;
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            if (bounce())
                velocity.x >>= 1;
            else
                velocity.x = 0;
        }
        bounceOffWalls();
        updateLiquids(COIN_GRAVITY);
        updateLifeTime();
    }
    return true;
}

bool Coin::fallState()
{
    if (updateStep == 0) {
        updateStep++;
        startFalling();
        velocity.x = getRandomSpeed(getRandom() >> 16);
        velocity.y = 0;
        velocity.z = 0;
        accelH = 0;
        collisionMgr.init(this, &bottomSensor, NULL, &sideSensor, NULL);
        bounces = 0;
        properties |= SPLASHES;
    } else if (updateStep != -1) {
        if (updateCollider())
            return true;
        updateHorizontalVelocity();
        updateVerticalVelocity();
        applyMovement();
        CollisionMgr::Result ground = updateBottomSensor();
        if (ground != CollisionMgr::NOTHING) {
            if (bounce()) {
                velocity.x >>= 1;
            } else if (bounces == BOUNCE_COUNT) {
                bounces++;
                velocity.x = 0;
            } else {
                // It rolls down slopes.
                s16 angle = ground & CollisionMgr::GROUND_PLATFORM ? platformMgr.angle : collisionMgr.surfaceAngle;
                u16 steepness = getSteepness(angle < 0 ? -angle : angle);
                accelH = FX32(0.0625);
                targetVelocity.x = angle < 0 ? slopeVelocitiesX[steepness] : -slopeVelocitiesX[steepness];
            }
        }
        bounceOffWalls();
        updateLiquids(COIN_GRAVITY);
        updateLifeTime();
    }
    return true;
}

bool Coin::jumpState()
{
    if (updateStep == 0) {
        updateStep++;
        startFalling();
        if (type == TYPE_JUMPING_UP) {
            velocity.x = 0;
            velocity.y = FX32(3);
            velocity.z = 0;
        } else {
            u32 random = getRandom() >> 16;
            fx32 speed = getRandomSpeed(random);
            if (type == TYPE_JUMPING_HIGH) {
                velocity.x = speed;
                velocity.y = jumpVelocitiesY[random >> 4 & 7] + FX32(2);
                velocity.z = 0;
            } else {
                velocity.x = speed;
                velocity.y = jumpVelocitiesY[random >> 4 & 7] + FX32(1);
                velocity.z = 0;
            }
        }
        collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
        bounces = 0;
        properties |= SPLASHES;
    } else if (updateStep != -1) {
        bool rises = bounces == 0 && velocity.y > 0;
        if (!rises && updateCollider())
            return true;
        updateVerticalVelocity();
        applyMovement();
        if (updateBottomSensor() != CollisionMgr::NOTHING) {
            if (!bounce())
                velocity.x = 0;
        }
        bounceOffCeiling();
        bounceOffWalls();
        updateLiquids(COIN_GRAVITY);
        updateLifeTime();
    }
    return true;
}

bool Coin::defaultState()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        updateCollider();
        if (liquidFlag)
            updateLiquidScale();
        if (Game::getPlayerCount() != 2) {
            u32 playerID = Game::localPlayerID;
            if (Stage::liquidType[playerID] == LIQUID_LAVA && Stage::liquidPosition[playerID] >= position.y) {
                Vec3 place = position;
                VEC_Add(&place, &centerOffset, &place);
                place.y += FX32(8);
                permanentDestroy = true;
                Particle::Handler::createSmokePuff(place);
                collider.unlink();
                destroy(true);
            }
        }
    }
    return true;
}

void Coin::updateBubbleScale()
{
    if (!inBubble)
        return;
    bubbleScaleSpeed += 0x10;
    if (bubbleScaleSpeed >= 0x40)
        bubbleScaleSpeed = 0x40;
    switch (bubbleScaleStep) {
    case 0:
        bubbleScale.y += bubbleScaleSpeed;
        if (bubbleScale.y >= FX32(1.125)) {
            bubbleScaleStep = (bubbleScaleStep + 1) & 3;
            bubbleScaleSpeed = 0;
        }
        break;
    case 1:
        bubbleScale.y -= bubbleScaleSpeed;
        if (bubbleScale.y <= FX32(1)) {
            bubbleScaleStep = (bubbleScaleStep + 1) & 3;
            bubbleScaleSpeed = 0;
        }
        break;
    case 2:
        bubbleScale.x += bubbleScaleSpeed;
        if (bubbleScale.x >= FX32(1.125)) {
            bubbleScaleStep = (bubbleScaleStep + 1) & 3;
            bubbleScaleSpeed = 0;
        }
        break;
    default:
        bubbleScale.x -= bubbleScaleSpeed;
        if (bubbleScale.x <= FX32(1)) {
            bubbleScaleStep = (bubbleScaleStep + 1) & 3;
            bubbleScaleSpeed = 0;
        }
        break;
    }
}

void Coin::updateLiquidScale()
{
    if (liquidScaleStep == 0) {
        liquidScale.x -= FX32(0.03125);
        if (liquidScale.x <= FX32(0.75)) {
            liquidScale.x = FX32(0.75);
            liquidScaleStep ^= 1;
        }
    } else {
        liquidScale.x += FX32(0.03125);
        if (liquidScale.x >= FX32(1)) {
            liquidScale.x = FX32(1);
            liquidScaleStep ^= 1;
        }
    }
    liquidScale.y = liquidScale.x;
}

void Coin::updateFrames()
{
    countDown(frameTimer);
    if (frameTimer == 0) {
        frame = (frame + 1) & 3;
        frameTimer = 8;
    }
    bubbleFrame ^= 1;
}

void Coin::updateLifeTime()
{
    countDown(lifeTimer);
    if (lifeTimer >= BLINK_LIFE_TIME)
        return;
    if (lifeTimer == 0) {
        Base::destroy();
        return;
    }
    if (blinkTimer != 0) {
        blinkTimer--;
    } else {
        blinkTimer = 4;
        hidden ^= 1;
    }
}

void Coin::onBlockHit()
{
    s32 playerID = linkedPlayerID;
    if (playerID >= Game::PLAYER_MAX)
        playerID = Game::getLocalPlayer()->linkedPlayerID;
    Game::addPlayerCoin(playerID);
    if (Game::getPlayerCount() == 1) {
        Game::addPlayerScore(playerID, 100);
    } else {
        s32 coins = Game::getPlayerCoins(playerID) - 1;
        if (coins < 0)
            coins = 7;
        spawnRedCoinNumber(position, coins, playerID);
    }
    SND::playSFX(SFX_COIN, &position);
    Base::destroy();
}

bool Coin::updateCollider()
{
    if (collider.collisionResult & CollisionMgr::COLLECTED) {
        if (type == TYPE_NORMAL)
            Stage::stageLayout->setTileCleared((u32)spawnPosition.x >> 12 & 0xFFFF, (u16)-(spawnPosition.y >> 12));
        Base::destroy();
        return true;
    }
    collider.link();
    return false;
}

// A block below it jumps, or breaks.
void Coin::bottomCallback(StageActor& self, StageActor& other)
{
    Coin& coin = (Coin&)self;
    if (other.actorType != ACTOR_STAGE_ENTITY)
        return;
    if (other.id != OBJECT_HIT_BLOCK && other.id != OBJECT_BROKEN_BLOCK && other.id != OBJECT_BC)
        return;
    if (coin.ignoresBlocks)
        return;
    s8 playerID = other.linkedPlayerID;
    if (playerID >= Game::PLAYER_MAX)
        playerID = Game::getLocalPlayer()->linkedPlayerID;
    coin.collectingPlayerID = playerID;
    coin.switchState(&collectedFunction);
    SND::playSFX(SFX_COIN, &coin.position);
    coin.collider.updateFlag |= Collider::COLLECTED;
}

void Coin::updateState()
{
    if (updateFunction == NULL)
        switchState(&defaultFunction);
    (this->**updateFunction)();
}

bool Coin::switchState(const StateFunction* function)
{
    if (updateFunction == function)
        return true;
    if (updateFunction != NULL) {
        updateStep = -1;
        (this->**updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->**updateFunction)();
    return true;
}

Object* Coin::construct()
{
    return new Coin;
}
