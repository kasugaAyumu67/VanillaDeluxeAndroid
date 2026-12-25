// ov010
#include "Player/Player.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageLayout.hpp"
#include "Math/Math.hpp"
#include "Player/PlayerAnimations.hpp"

// The player's shape: its sensors and its hitbox, by powerup and animation. Then where it can be at all, and how it is
// made and destroyed.

#define SENSOR_UNK4 4
#define SENSOR_UNK8 8
#define SENSOR_UNK40000 0x40000

#define PLAYER_SENSOR (CollisionMgr::SENSOR_LINE | CollisionMgr::SENSOR_COINS | CollisionMgr::SENSOR_COIN_OUTLINES)
#define BOTTOM_SENSOR (PLAYER_SENSOR | CollisionMgr::SENSOR_UNK4000)
#define TOP_SENSOR (PLAYER_SENSOR | SENSOR_UNK4)
#define SIDE_SENSOR (PLAYER_SENSOR | SENSOR_UNK8)
#define SMALL_HITS (CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS_SMALL)
#define LARGE_HITS (CollisionMgr::SENSOR_QUESTION_BLOCKS | CollisionMgr::SENSOR_BRICKS)
#define MEGA_STEPS (CollisionMgr::SENSOR_DESTROY_BLOCKS | CollisionMgr::SENSOR_BREAK_SOUND)
#define MEGA_BREAKS (MEGA_STEPS | CollisionMgr::SENSOR_BRICKS | CollisionMgr::SENSOR_THROUGH_BROKEN)
#define MEGA_HITS (MEGA_BREAKS | CollisionMgr::SENSOR_QUESTION_BLOCKS)

#define MEGA_CRUSH_VELOCITY FX32(-2.8125)   // Mega Mario breaks what is below when he falls this fast

typedef CollisionMgr::LineSensorH LineH;
typedef CollisionMgr::LineSensorV LineV;

const FxRect Player::hitboxMini = { 0, FX32(3), FX32(2), FX32(3) };
const FxRect Player::hitboxSuper = { 0, FX32(10), FX32(6), FX32(10) };
const FxRect Player::hitboxMega = { 0, FX32(52.5), FX32(24), FX32(52.5) };
const FxRect Player::hitboxSmall = { 0, FX32(6), FX32(4), FX32(6) };

const fx32 Player::rollSensorTops[6] = { FX32(12), FX32(18), FX32(18), FX32(105), FX32(6), FX32(18) };
const fx32 Player::starRollSideSensorSizes[6][2] = {
    { FX32(4), FX32(10) },
    { FX32(4), FX32(16) },
    { FX32(4), FX32(16) },
    { FX32(6), FX32(100) },
    { FX32(3), FX32(3) },
    { FX32(4), FX32(16) }
};

const Player::PowerupParam Player::powerupParams[7] = {
    { &constantsSmall, &sensorsSmall, &hitboxSmall, PlayerModel::MODEL_SMALL, 0 },
    { &constantsSuper, &sensorsSuper, &hitboxSuper, PlayerModel::MODEL_LARGE, 0 },
    { &constantsSuper, &sensorsSuper, &hitboxSuper, PlayerModel::MODEL_LARGE, 1 },
    { &constantsMega, &sensorsMega, &hitboxMega, PlayerModel::MODEL_LARGE, 0 },
    { &constantsMini, &sensorsMini, &hitboxMini, PlayerModel::MODEL_SMALL, 0 },
    { &constantsSuper, &sensorsSuper, &hitboxSuper, PlayerModel::MODEL_LARGE, 0 },
    { &constantsSuper, &sensorsSuper, &hitboxSuper, PlayerModel::MODEL_LARGE, 0 }
};

const Player::SensorConfig Player::sensorsMini = {
    {
        LineH(BOTTOM_SENSOR | SENSOR_UNK40000, FX32(-2), FX32(1), 0),
        LineH(TOP_SENSOR | SENSOR_UNK40000 | SMALL_HITS, FX32(-1), 0, FX32(6)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(3), FX32(4), FX32(3)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(4), FX32(1), 0)
    },
    {
        LineH(BOTTOM_SENSOR | SENSOR_UNK40000, FX32(-2), FX32(1), 0),
        LineH(TOP_SENSOR | SENSOR_UNK40000 | SMALL_HITS, FX32(-1), 0, FX32(3)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(2), FX32(2), FX32(3)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(4), FX32(1), 0)
    },
    {
        LineH(BOTTOM_SENSOR | SENSOR_UNK40000, FX32(-2), FX32(1), 0),
        LineH(TOP_SENSOR | SENSOR_UNK40000 | SMALL_HITS, FX32(-1), 0, FX32(1)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(-3), FX32(-3), FX32(3)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(4), FX32(1), 0)
    },
    {
        LineH(BOTTOM_SENSOR | SENSOR_UNK40000, FX32(-2), FX32(1), 0),
        LineH(TOP_SENSOR | SENSOR_UNK40000 | SMALL_HITS, FX32(-1), 0, FX32(6)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(3), FX32(4), FX32(3)),
        LineV(SIDE_SENSOR | SENSOR_UNK40000, FX32(4), FX32(1), 0)
    }
};

const Player::SensorConfig Player::sensorsSmall = {
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | SMALL_HITS, FX32(-2), FX32(1), FX32(16)),
        LineV(SIDE_SENSOR, FX32(4), FX32(11), FX32(8)),
        LineV(SIDE_SENSOR, FX32(8), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | SMALL_HITS, FX32(-2), FX32(1), FX32(12)),
        LineV(SIDE_SENSOR, FX32(4), FX32(10), FX32(8)),
        LineV(SIDE_SENSOR, FX32(8), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | SMALL_HITS, FX32(-2), FX32(1), FX32(1)),
        LineV(SIDE_SENSOR, FX32(-4), FX32(-10), FX32(8)),
        LineV(SIDE_SENSOR, FX32(8), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | SMALL_HITS, FX32(-2), FX32(1), FX32(16)),
        LineV(SIDE_SENSOR, FX32(4), FX32(10), FX32(8)),
        LineV(SIDE_SENSOR, FX32(8), FX32(1), FX32(2))
    }
};

const Player::SensorConfig Player::sensorsSuper = {
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | LARGE_HITS, FX32(-2), FX32(1), FX32(27)),
        LineV(SIDE_SENSOR, FX32(4), FX32(19), FX32(8)),
        LineV(SIDE_SENSOR, FX32(16), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | LARGE_HITS, FX32(-2), FX32(1), FX32(16)),
        LineV(SIDE_SENSOR, FX32(4), FX32(11), FX32(8)),
        LineV(SIDE_SENSOR, FX32(12), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | LARGE_HITS, FX32(-2), FX32(1), FX32(1)),
        LineV(SIDE_SENSOR, FX32(-4), FX32(-19), FX32(8)),
        LineV(SIDE_SENSOR, FX32(16), FX32(1), FX32(2))
    },
    {
        LineH(BOTTOM_SENSOR, FX32(-5), FX32(4), 0),
        LineH(TOP_SENSOR | LARGE_HITS, FX32(-2), FX32(1), FX32(27)),
        LineV(SIDE_SENSOR, FX32(4), FX32(19), FX32(8)),
        LineV(SIDE_SENSOR, FX32(16), FX32(1), FX32(2))
    }
};

const Player::SensorConfig Player::sensorsMega = {
    {
        LineH(BOTTOM_SENSOR | MEGA_STEPS, FX32(-17), FX32(16), 0),
        LineH(TOP_SENSOR | MEGA_HITS | CollisionMgr::SENSOR_BREAK_PIPES, FX32(-17), FX32(16), FX32(105)),
        LineV(SIDE_SENSOR | MEGA_BREAKS, FX32(6), FX32(100), FX32(20)),
        LineV(SIDE_SENSOR, FX32(4), FX32(100), FX32(28))
    },
    {
        LineH((BOTTOM_SENSOR & ~CollisionMgr::SENSOR_UNK4000) | MEGA_STEPS, FX32(-17), FX32(16), 0),
        LineH(TOP_SENSOR | MEGA_HITS | CollisionMgr::SENSOR_BREAK_PIPES | CollisionMgr::SENSOR_UNK4000,
              FX32(-17), FX32(16), FX32(52)),
        LineV(SIDE_SENSOR | MEGA_BREAKS, FX32(6), FX32(48), FX32(20)),
        LineV(SIDE_SENSOR, FX32(4), FX32(48), FX32(28))
    },
    {
        LineH(BOTTOM_SENSOR | MEGA_STEPS, FX32(-17), FX32(16), 0),
        LineH(TOP_SENSOR | MEGA_HITS | CollisionMgr::SENSOR_BREAK_PIPES, FX32(-17), FX32(16), FX32(1)),
        LineV(SIDE_SENSOR | MEGA_BREAKS, FX32(-4), FX32(-100), FX32(20)),
        LineV(SIDE_SENSOR, FX32(4), FX32(48), FX32(28))
    },
    {
        LineH((BOTTOM_SENSOR & ~CollisionMgr::SENSOR_UNK4000) | MEGA_STEPS, FX32(-17), FX32(16), FX32(16)),
        LineH(TOP_SENSOR | MEGA_HITS | CollisionMgr::SENSOR_UNK4000, FX32(-17), FX32(16), FX32(89)),
        LineV(SIDE_SENSOR | MEGA_BREAKS | CollisionMgr::SENSOR_BREAK_PIPES, FX32(20), FX32(84), FX32(20)),
        LineV(SIDE_SENSOR, FX32(20), FX32(84), FX32(28))
    }
};

Vec2 Player::attachedHitboxSize(FX32(6), FX32(6));

inline void addFlags(CollisionMgr::Sensor& sensor, u32 flags)
{
    sensor.flags = (CollisionMgr::SensorFlags)(sensor.flags | flags);
}

inline void lerpSensor(LineH& sensor, const LineH& target, fx32 factor, fx32 max, fx32 min)
{
    Math::lerpFx32(sensor.left, target.left, factor, max, min);
    Math::lerpFx32(sensor.right, target.right, factor, max, min);
    Math::lerpFx32(sensor.y, target.y, factor, max, min);
}

inline void lerpSensor(LineV& sensor, const LineV& target, fx32 factor, fx32 max, fx32 min)
{
    Math::lerpFx32(sensor.top, target.top, factor, max, min);
    Math::lerpFx32(sensor.bottom, target.bottom, factor, max, min);
    Math::lerpFx32(sensor.x, target.x, factor, max, min);
}

inline void Player::setHitbox(const FxRect& hitbox)
{
    hitboxPosition.x = hitbox.x;
    hitboxPosition.y = hitbox.y;
    activeCollider.config.rect.halfWidth = hitbox.halfWidth;
    activeCollider.config.rect.halfHeight = hitbox.halfHeight;
}

// Every frame, after the state has chosen the animation.
void Player::setupCollisionMgr(ShapeChange change)
{
    const SensorConfig& config = *powerupParams[currentPowerup].sensors;
    FxRect hitbox = *powerupParams[currentPowerup].hitbox;
    if (collisionMgr.attached) {
        hitbox.halfWidth = FX_Mul(attachedHitboxSize.x, modelScale);
        hitbox.halfHeight = FX_Mul(attachedHitboxSize.y, modelScale);
    }

    SensorTemplates target;
    Vec3 center = getCenterOffset(currentPowerup);
    switch (animID) {
    case ANIM_GROUND_POUND_START:
    case ANIM_GROUND_POUND:
    case ANIM_GROUND_POUND_END:
    case ANIM_STOOP:
    case ANIM_SLIP:
    case ANIM_SLIP_END:
    case ANIM_SLIP_LAND:
    case ANIM_SLIDE_KICK:
    case ANIM_SLIP_BACK:
    case ANIM_CROUCH:
    case ANIM_SHELL_IN:
    case ANIM_MEGA_CROUCH:
        target = config.shortSensors;
        center.y >>= 1;
        if (currentPowerup == POWERUP_SMALL) {
            hitbox.y = FX32(5.5);
            hitbox.halfHeight = FX32(5.5);
        } else if (!isMini()) {
            hitbox.y >>= 1;
            hitbox.halfHeight >>= 1;
        }
        setHitbox(hitbox);
        break;
    case ANIM_HANG_START:
    case ANIM_HANG_WAIT:
    case ANIM_HANG_WALK_LEFT:
    case ANIM_HANG_WALK_RIGHT:
    case ANIM_JUMP_HANG:
        target = config.ledgeSensors;
        center.y = -(center.y >> 1);
        break;
    case ANIM_SWIM_IN:
    case ANIM_SWIM_WAIT:
    case ANIM_PADDLE_1:
    case ANIM_SWIM:
    case ANIM_PADDLE_2:
    case ANIM_PADDLE_END:
        target = config.waterSensors;
        if (currentPowerup == POWERUP_SMALL) {
            center.y >>= 1;
            hitbox.y = FX32(5.5);
            hitbox.halfHeight = FX32(5.5);
        } else if (!isMega() && !isMini()) {
            center.y >>= 1;
            hitbox.y = FX32(8);
            hitbox.halfHeight = FX32(8);
        }
        setHitbox(hitbox);
        break;
    default:
        target = config.tallSensors;
        if (animID == ANIM_STAR_ROLL) {
            target.top.y = rollSensorTops[currentPowerup];
            target.side.top = starRollSideSensorSizes[currentPowerup][0];
            target.side.bottom = starRollSideSensorSizes[currentPowerup][1];
        }
        break;
    }

    Vec2 rotated = rotate(center.x, center.y, rotationAngle);
    centerOffset.x = rotated.x;
    centerOffset.y = rotated.y;
    centerOffset.z = center.z;

    // What it hits.
    if (!isMini() && !(physicsFlag & PHYSICS_LAKITU_CLOUD))
        addFlags(target.bottom, CollisionMgr::SENSOR_DONUTS);
    if (subActionFlag & SUB_ACTION_DRILL_SPIN) {
        addFlags(target.bottom, LARGE_HITS);
        addFlags(target.top, LARGE_HITS | CollisionMgr::SENSOR_THROUGH_BROKEN);
    } else if (subActionFlag & SUB_ACTION_MONKEY_BARS) {
        addFlags(target.bottom, CollisionMgr::SENSOR_DONT_MOVE);
    } else if (mainState == &Player::groundPoundState) {
        switch (animID) {
        case ANIM_GROUND_POUND:
            if (velocity.y < 0) {
                addFlags(target.bottom, CollisionMgr::SENSOR_QUESTION_BLOCKS);
                addFlags(target.bottom, CollisionMgr::SENSOR_BRICKS_SMALL);
                if (physicsFlag & PHYSICS_GROUND_POUND_PRE_LAND)
                    addFlags(target.bottom, CollisionMgr::SENSOR_BRICKS);
            }
            break;
        case ANIM_GROUND_POUND_END:
            if (currentPowerup != POWERUP_SMALL && currentPowerup != POWERUP_MINI && velocity.y < 0) {
                if (physicsFlag & PHYSICS_GROUND_POUND_PRE_LAND)
                    addFlags(target.bottom, CollisionMgr::SENSOR_BRICKS);
            }
            break;
        case ANIM_SHELL_IN:
            if (velocity.y < 0)
                addFlags(target.bottom, SMALL_HITS | LARGE_HITS);
            break;
        case ANIM_MEGA_GROUND_POUND:
            if (velocity.y < 0) {
                addFlags(target.bottom, LARGE_HITS | CollisionMgr::SENSOR_THROUGH_BROKEN
                                            | CollisionMgr::SENSOR_PUSH_PIPES_DOWN);
            }
            break;
        }
    }
    if (subActionFlag & SUB_ACTION_SLIDING)
        addFlags(target.bottom, CollisionMgr::SENSOR_KEEP_OFF_SLOPES);
    if (getShellState() == SHELL_SLIDING)
        addFlags(target.side, LARGE_HITS | CollisionMgr::SENSOR_BREAK_EMPTY_BRICKS);
    if (currentPowerup == POWERUP_MEGA) {
        if (!(collisionFlag & TOUCHES_GROUND) && velocity.y < MEGA_CRUSH_VELOCITY) {
            addFlags(target.bottom, LARGE_HITS | CollisionMgr::SENSOR_PUSH_PIPES_DOWN);
            if (actionFlag & ACTION_GROUND_POUNDING)
                addFlags(target.bottom, CollisionMgr::SENSOR_THROUGH_BROKEN);
        }
        addFlags(target.side, CollisionMgr::SENSOR_PUSH_PIPES_DOWN);
    }
    sensors.bottom.flags = target.bottom.flags;
    sensors.top.flags = target.top.flags;
    sensors.side.flags = target.side.flags;
    sensors.climb.flags = target.climb.flags;

    if (isMega() && previousPowerup != POWERUP_MEGA) {
        Math::lerpFx32(hitboxPosition.x, hitbox.x, FX32(0.0625), FX32(4), FX32(0.0625));
        Math::lerpFx32(hitboxPosition.y, hitbox.y, FX32(0.0625), FX32(4), FX32(0.0625));
        Math::lerpFx32(activeCollider.config.rect.halfWidth, hitbox.halfWidth, FX32(0.0625), FX32(4), FX32(0.0625));
        Math::lerpFx32(activeCollider.config.rect.halfHeight, hitbox.halfHeight, FX32(0.0625), FX32(4), FX32(0.0625));
    } else {
        setHitbox(hitbox);
    }
    switch (animID) {
    case ANIM_HANG_START:
    case ANIM_HANG_UP:
    case ANIM_HANG_WAIT:
    case ANIM_HANG_WALK_LEFT:
    case ANIM_HANG_WALK_RIGHT:
    case ANIM_JUMP_HANG:
        activeCollider.config.rect.x = model.nodeTransforms.body.m[3][0] - position.x;
        activeCollider.config.rect.y = model.nodeTransforms.body.m[3][1] - position.y;
        break;
    default:
        rotated = rotate(hitboxPosition, rotationAngle);
        activeCollider.config.rect.x = rotated.x;
        activeCollider.config.rect.y = rotated.y;
        break;
    }

    fx32 factor;
    fx32 max;
    fx32 min;
    if (change == SHAPE_SLOW) {
        factor = FX32(0.015625);
        max = FX32(4);
        min = FX32(0.00390625);
    } else {
        factor = FX32(0.0625);
        max = FX32(4);
        min = FX32(1);
    }
    if (change != SHAPE_AT_ONCE
            && (isMega() || previousPowerup == POWERUP_MEGA || previousPowerup == POWERUP_MINI)) {
        lerpSensor(sensors.bottom, target.bottom, factor, max, min);
        lerpSensor(sensors.top, target.top, factor, max, min);
        lerpSensor(sensors.side, target.side, factor, max, min);
        lerpSensor(sensors.climb, target.climb, factor, max, min);
    } else {
        sensors.bottom = target.bottom;
        sensors.top = target.top;
        sensors.side = target.side;
        sensors.climb = target.climb;
    }
    collisionMgr.init(this, &sensors.bottom, &sensors.top, &sensors.side, &sensors.climb);

    Math::lerpFx32(modelWidth, constants->width, FX32(0.0625), FX32(1), FX32(0.00390625));
    Math::lerpFx32(modelHeight, constants->height, FX32(0.0625), FX32(1), FX32(0.00390625));
    Vec3 carried = animID == ANIM_STOOP ? Vec3(0, 0, FX32(7)) : Vec3(0, FX32(6), FX32(5));
    Math::lerpFx32(carriedOffset.x, carried.x, FX32(0.0625), FX32(4), FX32(1));
    Math::lerpFx32(carriedOffset.y, carried.y, FX32(0.0625), FX32(4), FX32(1));
    Math::lerpFx32(carriedOffset.z, carried.z, FX32(0.0625), FX32(4), FX32(1));

    if (!fireballImmunityTimer)
        activeCollider.config.detectAttacks |= AC_BIT(ATTACK_FIREBALL);
    if (ignoreDeformingTimer)
        platformMgr.flags |= PlatformMgr::IGNORE_DEFORMING;
    else
        platformMgr.flags &= ~PlatformMgr::IGNORE_DEFORMING;
    if (physicsFlag & PHYSICS_LAKITU_CLOUD)
        platformMgr.flags |= PlatformMgr::NOT_CARRIED;
    else
        platformMgr.flags &= ~PlatformMgr::NOT_CARRIED;
}

void Player::setupColliderPowerup()
{
    FxRect hitbox = *powerupParams[currentPowerup].hitbox;
    if (collisionMgr.attached) {
        hitbox.halfWidth = FX_Mul(attachedHitboxSize.x, modelScale);
        hitbox.halfHeight = FX_Mul(attachedHitboxSize.y, modelScale);
    }
    setHitbox(hitbox);
}

void Player::fetchPowerupParams()
{
    const PowerupParam& param = powerupParams[currentPowerup];
    constants = param.constants;
    modelID = param.modelID;
    model.modelState = modelID;
    textureID = param.textureID;
    accelH = accelerations.walk;
    boundingBox = defaultBoundingBox;
    fx32 scale = isMega() ? constantsMega.scale : constantsSuper.scale;
    boundingBox.x = FX_Mul(boundingBox.x, scale);
    boundingBox.y = FX_Mul(boundingBox.y, scale);
    boundingBox.halfWidth = FX_Mul(boundingBox.halfWidth, scale);
    boundingBox.halfHeight = FX_Mul(boundingBox.halfHeight, scale);
}

void Player::setVerticalVelocity(fx32 velocity)
{
    if (constrainedMovement != CONSTRAINED_TORNADO)
        this->velocity.y = velocity;
}

// Only to make it slower than it wants to be.
void Player::setHorizontalVelocity(fx32 velocity)
{
    if (targetVelH < 0) {
        if (velocity > targetVelH)
            velH = velocity;
    } else if (targetVelH > 0) {
        if (velocity < targetVelH)
            velH = velocity;
    }
}

// Keeps it inside the view and inside the limits something has set. True when it stopped there; not while the camera
// scrolls on its own, because then a limit pushes it.
bool Player::adjustPosition()
{
    s8 player = linkedPlayerID;
    if (!(Stage::stageBlocks.header->settings & STAGE_WRAP_AROUND)) {
        fx32 right = Stage::viewSides[player].right - FX32(1);
        if (position.x <= Stage::viewSides[player].left) {
            position.x = Stage::viewSides[player].left;
            environmentFlag |= ENVIRONMENT_LEFT_END;
            if (velH < 0) {
                velH = direction == LEFT ? -1 : 0;
                return true;
            }
        } else if (position.x >= right) {
            position.x = right;
            environmentFlag |= ENVIRONMENT_RIGHT_END;
            if (velH > 0) {
                velH = direction == RIGHT ? 1 : 0;
                return true;
            }
        }
    }
    fx32 limit = Stage::playerLimitLeft[player];
    if (limit != 0 && position.x <= limit) {
        position.x = limit;
        environmentFlag |= ENVIRONMENT_LEFT_END;
        if (velH < 0) {
            velH = direction == LEFT ? -1 : 0;
            if (StageLayout::autoScrollNodes[player] == 0)
                return true;
        }
    }
    limit = Stage::playerLimitRight[player];
    if (limit != 0 && position.x >= limit) {
        position.x = limit;
        environmentFlag |= ENVIRONMENT_RIGHT_END;
        if (velH > 0) {
            velH = direction == RIGHT ? 1 : 0;
            if (StageLayout::autoScrollNodes[player] == 0)
                return true;
        }
    }
    return false;
}

void Player::moveX(fx32 offset)
{
    position.x += offset;
    adjustPosition();
}

void Player::setX(fx32 x)
{
    position.x = x;
    adjustPosition();
}

Player::~Player()
{
    saveCurrentPowerup();
}

Player::Player()
{
    door = NULL;
    bossDoor = NULL;
    Game::playerLookingAtTarget = false;
    Game::playerInCutscene = false;
}
