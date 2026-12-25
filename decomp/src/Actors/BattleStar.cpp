// ov020
#include "Actors/BattleStar.hpp"
#include "Actors/Timer.hpp"
#include "Game/AnimatedTiles.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageView.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/Particle.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"
#include "VS/VSMenuScene.hpp"

enum { OBJECT_BATTLE_STAR = 0x22 };

enum {
    SFX_VS_STAR_GET = 0x53,
    SFX_VS_STAR_LOST = 0x54,                // the other player got it
    SFX_VS_STAR_APPEARS = 0x55
};

enum {
    PARTICLE_STAR = 0xF8,
    PARTICLE_STAR_2 = 0xFA
};

enum {
    SPAWN_TIME = 600,
    LIFE_TIME = 600,
    FLICKER_TIME = 120,                     // before it goes
    TAKE_COOLDOWN = 40,
    IN_WALL_TIME = 8,
    MAX_DROPPED = 3,
    POINT_COUNT = 32
};

#define STAR_Z FX32(384)
#define MIDDLE_Y FX32(16)
#define STAR_ACCEL_Y FX32(-0.1875)
#define PULSE_MIDDLE_SCALE FX32(0.9)
#define PULSE_SMALL_SCALE FX32(0.8)
#define PULSE_STEP 0x52
#define PULSE_FAST_STEP 0x82

const BattleStar::StateFunction BattleStar::droppedFunction = &BattleStar::droppedState;
const BattleStar::StateFunction BattleStar::placedFunction = &BattleStar::placedState;
const BattleStar::StateFunction BattleStar::spawnerFunction = &BattleStar::spawnerState;
const fx32 BattleStar::diedVelocitiesX[2] = { FX32(1.25), FX32(-1.25) };
const fx32 BattleStar::moreVelocitiesX[2] = { FX32(1.75), FX32(-1.75) };
const fx32 BattleStar::droppedVelocitiesX[2] = { FX32(1), FX32(-1) };
const AcConfig BattleStar::acConfig = {
    { 0, FX32(13), FX32(12), FX32(15) }, GROUP_ITEM, ATTACK_NONE, AC_PLAYERS | AC_BIT(GROUP_ENTITY),
    AC_BIT(ATTACK_3) | AC_BIT(ATTACK_4) | AC_BIT(ATTACK_SLIDING) | AC_BIT(ATTACK_6) | AC_BIT(ATTACK_7) | AC_BIT(ATTACK_8),
    AC_NO_BOUNCE, damagePlayerCallback
};

const ActorProfile BattleStar::profile = { BattleStar::construct, 0x21, 0x2E, NULL };
const ActorProfile BattleStar::starProfile = { BattleStar::constructStar, OBJECT_BATTLE_STAR, 0x2F, NULL };

BattleStar::~BattleStar()
{
}

s32 BattleStar::onDestroy()
{
    if (type == TYPE_PLACED)
        ProgressBarObject::removeStar();
    return 1;
}

s32 BattleStar::onRender()
{
    if (!Game::isVS() || hidden)
        return 1;
    OAM::Flags flags = quicksandFlag ? OAM::PRIORITY_2 : OAM::FLAGS_NONE;
    Vec2 size(scale.x, scale.y);
    Vec3 place = position;
    Vec3s angles = rotation;
    wrapPosition(place, &angles, true);
    OAM::drawSprite(pictures[0], place.x, place.y + MIDDLE_Y, flags, 0, 3, &size, angles.x, NULL, OAM::SETTINGS_NONE);
    return 1;
}

bool BattleStar::updateMain()
{
    updateState();
    dropMore();
    if (type != TYPE_SPAWNER)
        rotation.y = AnimatedTiles::coinRotation.y;
    if (isDropped()) {
        if (velocity.x < 0)
            rotation.x -= 0x100;
        else
            rotation.x += 0x100;
        if (cooldown == 0) {
            Vec3 place = position;
            place.y += MIDDLE_Y;
            if (CollisionMgr::getSolidTileType(place.x, place.y) != 0)
                inWallTimer = IN_WALL_TIME;
        }
        if (isOutOfView(position, getBoxAround(activeSize), viewID) && velocity.y < 0)
            Base::destroy();
    }
    bounced = false;
    taken = false;
    return true;
}

s32 BattleStar::onCreate()
{
    u32 bits = settings;
    type = bits & SETTING_TYPE;
    starsLeft = bits >> SETTING_DROPPED_SHIFT & 0xF;
    usedPoints = 0;
    died = false;
    flickerTimer = 0;
    hidden = false;
    collides = false;
    taken = false;
    cooldown = 0;
    collisionType &= ~(COLLISION_GROUND_POUND_0 | COLLISION_GROUND_POUND_1);
    if (type == TYPE_SPAWNER) {
        if (!sortPoints())
            return 0;
        visible = false;
        starIDs[0] = 0;
        pointIDs[0] = 0;
        ProgressBarObject::lostStarCount = 0;
        spawnStar(false);
        switchState(spawnerFunction);
    } else if (type == TYPE_PLACED) {
        switchState(placedFunction);
    } else {
        direction = (u8)(settings >> SETTING_DIRECTION_SHIFT) ^ 1;
        accelV = STAR_ACCEL_Y;
        targetVelocity.x = FX32(1);
        targetVelocity.y = FX32(-4);
        targetVelocity.z = 0;
        SND::playSFX(SFX_VS_STAR_APPEARS, &position);
        switchState(droppedFunction);
    }
    if (type == TYPE_SPAWNER)
        return 1;

    fx32 size = type == TYPE_PLACED ? FX32(0.0625) : FX32(1);
    scale.x = size;
    scale.y = size;
    scale.z = size;
    activeCollider.init(this, acConfig, LAYER_FRONT);
    centerOffset.x = 0;
    centerOffset.y = MIDDLE_Y;
    centerOffset.z = 0;
    rotation.y = AnimatedTiles::coinRotation.y;
    position.z = STAR_Z;
    pulseStep = PULSE_SHRINKS;
    unk4D0 = 5;
    activeSize.x = 32;
    activeSize.y = 32;
    renderSize.x = 32;
    renderSize.y = 32;
    viewOffset.x = 32;
    viewOffset.y = 16;
    progressBar.init(this);
    forceRender = true;
    if (type == TYPE_PLACED)
        progressBar.updateStar(true);
    else
        progressBar.addLostStar(true);
    if (starsLeft >= MAX_DROPPED)
        starsLeft = MAX_DROPPED;
    if (starsLeft != 0)
        starsLeft--;
    playerID = bits >> SETTING_PLAYER_SHIFT & 0xF;
    if (bits & SETTING_DIED) {
        died = true;
        Vec3 place = position;
        place.y += FX32(128);
        place.x &= Game::wrapX;
        viewID = StageView::getAt(place);
        position.y += FX32(32);
        velocity.y = FX32(8);
    }
    return 1;
}

// One in each frame, to both sides in turns.
void BattleStar::dropMore()
{
    if (starsLeft == 0)
        return;
    starsLeft--;
    u8 side = direction ^ 1;
    if ((starsLeft & 1) == 0)
        side = direction;
    Vec3 place = Game::getPlayer(playerID)->position;
    spawnActor(OBJECT_BATTLE_STAR, side << SETTING_DIRECTION_SHIFT | TYPE_DROPPED_MORE, &place, NULL, NULL, NULL);
}

bool BattleStar::droppedState()
{
    if (updateStep == 0) {
        updateStep++;
        if (type == TYPE_DROPPED_MORE) {
            velocity.x = moreVelocitiesX[direction];
            velocity.y = FX32(6);
        } else {
            velocity.x = died ? diedVelocitiesX[direction] : droppedVelocitiesX[direction];
            velocity.y = FX32(7);
        }
        cooldown = TAKE_COOLDOWN;
        timer = LIFE_TIME;
        collides = false;
        inWallTimer = 0;
        bottomSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_DONT_MOVE;
        bottomSensor.x = 0;
        bottomSensor.y = 0;
        topSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_DONT_MOVE;
        topSensor.x = 0;
        topSensor.y = FX32(32);
        sideSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_DONT_MOVE;
        sideSensor.x = FX32(16);
        sideSensor.y = FX32(16);
        collisionMgr.init(this, &bottomSensor, &topSensor, &sideSensor, NULL);
        return true;
    }
    if (updateStep == -1)
        return true;

    bounced = false;
    countDown(inWallTimer);
    countDown(cooldown);
    if (cooldown == 0)
        activeCollider.link();
    updateVerticalVelocity();
    applyMovement();
    if (died && velocity.y < 0)
        died = false;
    if (!died) {
        if (!collides) {
            // The sensors only look, until it falls and none of them is in something.
            if (velocity.y < 0) {
                bool touches = false;
                if (collisionMgr.updateGroundCollision() != CollisionMgr::NOTHING)
                    touches = true;
                if (collisionMgr.updateTopSensor(CollisionMgr::NOTHING) != CollisionMgr::NOTHING)
                    touches = true;
                if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0) != CollisionMgr::NOTHING)
                    touches = true;
                if (!touches) {
                    collides = true;
                    bottomSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_POINT;
                    topSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_POINT;
                    sideSensor.flags = (CollisionMgr::SensorFlags)CollisionMgr::SENSOR_POINT;
                }
            }
            inWallTimer = 0;
        } else {
            u32 touched = updateCollisionSensors();
            if (touched & TOUCHES_BOTTOM) {
                velocity.y = FX32(4);
                bounced = true;
            }
            if (inWallTimer == 0) {
                if (touched & TOUCHES_TOP) {
                    velocity.y = FX32(-2);
                    bounced = true;
                }
                if (touched & TOUCHES_SIDES) {
                    direction ^= 1;
                    velocity.x = -velocity.x;
                    bounced = true;
                }
            }
        }
    }
    updateLiquids(STAR_ACCEL_Y);
    countDown(timer);
    if (timer < FLICKER_TIME) {
        if (timer == 0) {
            Base::destroy();
        } else if (flickerTimer != 0) {
            flickerTimer--;
        } else {
            flickerTimer = 4;
            hidden ^= 1;
        }
    }
    progressBar.addLostStar(true);
    return true;
}

bool BattleStar::placedState()
{
    if (updateStep == 0) {
        updateStep++;
        growStep = GROW_PAST_SIZE;
    } else if (updateStep != -1) {
        if (growStep == GROW_PAST_SIZE) {
            scale.x += FX32(0.125);
            if (scale.x >= FX32(1.5)) {
                scale.x = FX32(1.5);
                growStep = GROW_BACK;
                activeCollider.link();
            }
            scale.y = scale.x;
        } else if (growStep == GROW_BACK) {
            scale.x -= FX32(0.125);
            if (scale.x <= FX32(1)) {
                scale.x = FX32(1);
                growStep = GROW_DONE;
            }
            scale.y = scale.x;
        } else {
            updatePulse();
        }
    }
    return true;
}

bool BattleStar::spawnerState()
{
    if (updateStep == 0) {
        updateStep++;
        timer = SPAWN_TIME;
    } else if (updateStep != -1) {
        countDown(timer);
        if (timer == 0)
            spawnStar(true);
        for (s32 i = 0; i < STAR_COUNT; i++) {
            if (starIDs[i] != 0 && ProcessManager::getObjectByID(starIDs[i]) == NULL) {
                timer = SPAWN_TIME;
                starIDs[i] = 0;
            }
        }
        ProgressBarObject::lostStarCount = 0;
    }
    return true;
}

// At a random point that wasn't used since the last star there.
void BattleStar::spawnStar(bool playSFX)
{
    s32 index = 0;
    while (index < STAR_COUNT && starIDs[index] != 0)
        index++;
    if (index == STAR_COUNT)
        return;

    u16 point = 0;
    if (pointCount > 1) {
        point = Net::getRandomBelow(pointCount);
        if (usedPoints & 1 << point) {
            point = Net::getRandomBelow(pointCount);
            s32 tries = 0;
            while (tries < pointCount && usedPoints & 1 << point) {
                point++;
                if (point >= pointCount)
                    point = 0;
                tries++;
            }
            if (tries == pointCount || point >= pointCount)
                return;
        }
        usedPoints |= 1 << point;
    }
    usedPoints &= ~(1 << pointIDs[index]);
    Vec3 place(Stage::battleStarPoints[point].x + FX32(16), Stage::battleStarPoints[point].y - FX32(32), STAR_Z);
    Actor* star = spawnActor(OBJECT_BATTLE_STAR, TYPE_PLACED, &place, NULL, NULL, NULL);
    if (star != NULL) {
        starIDs[index] = star->guid;
        pointIDs[index] = point;
        if (playSFX)
            SND::playSFX(SFX_VS_STAR_APPEARS, NULL);
    }
}

bool BattleStar::sortPoints()
{
    s32 count = 0;
    for (s32 i = 0; i < POINT_COUNT; i++) {
        if (Stage::battleStarPoints[i].number != 0)
            count++;
    }
    if (count == 0)
        return false;
    pointCount = count;
    s32 last = count - 1;
    for (s32 i = 0; i < last; i++) {
        for (s32 j = 0; j < last - i; j++) {
            Stage::BattleStarPoint& a = Stage::battleStarPoints[j];
            Stage::BattleStarPoint& b = Stage::battleStarPoints[j + 1];
            if (a.number > b.number) {
                fx32 x = a.x;
                fx32 y = a.y;
                u16 number = a.number;
                a.x = b.x;
                a.y = b.y;
                a.number = b.number;
                b.x = x;
                b.y = y;
                b.number = number;
            }
        }
    }
    return true;
}

void BattleStar::updatePulse()
{
    if (pulseStep == PULSE_SHRINKS) {
        scale.x -= PULSE_STEP;
        if (scale.x <= PULSE_MIDDLE_SCALE) {
            scale.x = PULSE_MIDDLE_SCALE;
            pulseStep = PULSE_SHRINKS_FAST;
        }
    } else if (pulseStep == PULSE_SHRINKS_FAST) {
        scale.x -= PULSE_FAST_STEP;
        if (scale.x <= PULSE_SMALL_SCALE) {
            scale.x = PULSE_SMALL_SCALE;
            pulseStep = PULSE_GROWS_FAST;
        }
    } else if (pulseStep == PULSE_GROWS_FAST) {
        scale.x += PULSE_FAST_STEP;
        if (scale.x >= PULSE_MIDDLE_SCALE) {
            scale.x = PULSE_MIDDLE_SCALE;
            pulseStep = PULSE_GROWS;
        }
    } else {
        scale.x += PULSE_STEP;
        if (scale.x >= FX32(1)) {
            scale.x = FX32(1);
            pulseStep = PULSE_SHRINKS;
        }
    }
    scale.y = scale.x;
}

void BattleStar::onBlockHit()
{
}

void BattleStar::onBlueShellHit()
{
    BattleStar::onStarmanHit();
}

void BattleStar::onSlidingHit()
{
    BattleStar::onStarmanHit();
}

void BattleStar::onGroundPound()
{
    BattleStar::onStarmanHit();
}

void BattleStar::onMegaKicked()
{
    BattleStar::onStarmanHit();
}

void BattleStar::onMegaHit()
{
    BattleStar::onStarmanHit();
}

void BattleStar::onStarmanHit()
{
    s8 id = linkedPlayerID;
    collect(*Game::getPlayer(id), id);
}

void BattleStar::damagePlayer(ActiveCollider& self, Player& player)
{
    BattleStar& star = (BattleStar&)*self.owner;
    if (star.taken)
        return;
    star.taken = true;
    collect(player, player.linkedPlayerID);
}

void BattleStar::collect(Player& player, s32 id)
{
    if (isDropped() && player.subActionFlag & PlayerBase::SUB_ACTION_BUMPED)
        return;
    if (id == Game::getLocalPlayer()->linkedPlayerID)
        SND::playSFX(SFX_VS_STAR_GET, NULL);
    else
        SND::playSFX(SFX_VS_STAR_LOST, NULL);
    Game::addPlayerBattleStar(id);
    if (Game::getPlayerBattleStars(id) >= VSMenuScene::getStarsNeeded()) {
        Base::destroy();
    } else {
        if (!isDropped())
            StageLayout::doLayoutReset = true;
        Base::destroy();
    }
    Vec3 place = position;
    place.y += MIDDLE_Y;
    Particle::Handler::createParticle(PARTICLE_STAR, place);
    Particle::Handler::createParticle(PARTICLE_STAR_2, place);
}

bool BattleStar::updateState()
{
    if (updateFunction == NULL)
        switchState(spawnerFunction);
    return (this->**updateFunction)();
}

bool BattleStar::switchState(const StateFunction& function)
{
    if (updateFunction != &function) {
        if (updateFunction != NULL) {
            updateStep = -1;
            (this->**updateFunction)();
        }
        updateFunction = &function;
        updateStep = 0;
        (this->**updateFunction)();
    }
    return true;
}

Object* BattleStar::constructStar()
{
    return new BattleStar;
}

Object* BattleStar::construct()
{
    return new BattleStar;
}
