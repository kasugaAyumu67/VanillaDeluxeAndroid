// ov090
#include "Actors/SwayingMushroom.hpp"
#include "Game/Game.hpp"
#include "Nitro/G3d.hpp"
#include "Physics/PlatformMgr.hpp"
#include "System/Heap.hpp"

#define CAP_HEIGHT FX32(12)
#define EDGE_WIDTH FX32(14)             // the top platform's part above the end pieces
#define SLOPE_WIDTH 0x14330
#define SLOPE_ANGLE 0x12E4

const fx32 SwayingMushroom::lengths[2] = { FX32(52), FX32(84) };

const ActorProfile SwayingMushroom::profile = {
    SwayingMushroom::construct, 0xBD, 0xEB, SwayingMushroom::loadResources
};

const CollisionMgr::PointSensor WanderingMushroom::sideSensor(0, FX32(16), FX32(16));

const WanderingMushroom::WanderFunction WanderingMushroom::waitFunction = &WanderingMushroom::waitState;
const WanderingMushroom::WanderFunction WanderingMushroom::wanderFunction = &WanderingMushroom::wanderState;

const ActorProfile WanderingMushroom::profile = {
    WanderingMushroom::construct, 0xC3, 0xF1, SwayingMushroom::loadResources
};

inline fx32 SwayingMushroom::getLength() const
{
    return stretch + shortLength + FX_Mul(stretch, FX_Cos(swayAngle * 2 + 0x8000));
}

inline void SwayingMushroom::setLength(fx32 length)
{
    pictureOrigin.y = position.y + (length >> 1);
    surfaceHeight = capHeight + (length >> 1);
}

inline void SwayingMushroom::updateAngle()
{
    angle = reach * FX_Sin(swayAngle) >> 12;
    placePlatforms(Vec2(pictureOrigin.x - position.x, pictureOrigin.y - position.y), angle);
}

void SwayingMushroom::updateSwaying()
{
    fx32 length = getLength();
    picture.setLength(length);
    setLength(length);
    updateAngle();
}

s32 SwayingMushroom::onDestroy()
{
    platforms.unlink();
    return 1;
}

s32 SwayingMushroom::onRender()
{
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    Vec3 place(pictureOrigin);
    Vec3s turn(rotation);
    wrapPosition(place, &turn, true);
    picture.render(place, angle);
    return 1;
}

bool SwayingMushroom::updateMain()
{
    if (destroyInactive(0))
        return true;
    updateState(NULL);
    if (settings & SETTING_STRETCHES) {
        fx32 length = getLength();
        picture.setLength(length);
        setLength(length);
    }
    updateAngle();
    platforms.follow();
    return true;
}

s32 SwayingMushroom::onCreate()
{
    type = (settings & SETTING_TYPE) >> 23;
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    if (!LiftBase::onCreate())
        return 0;
    swayAngle = 0;
    angle = 0;
    swaySpeed = ((s32)((settings & SETTING_SPEED) << 26) >> 26) << 6;
    reach = (settings & SETTING_REACH) >> 8 << 11;
    fx32 longer = settings & SETTING_STRETCH;
    shortLength = lengths[(settings & SETTING_LONG) >> 18];
    fx32 length;
    if (settings & SETTING_STRETCHES) {
        length = longer + shortLength;
        stretch = longer >> 1;
    } else {
        length = longer + lengths[0];
    }
    capHeight = CAP_HEIGHT;
    u32 middles = (settings & SETTING_WIDTH) >> 12;
    position.y -= length;
    pictureOrigin.x = position.x;
    pictureOrigin.y = position.y;
    pictureOrigin.z = position.z;
    pictureOrigin.y += length >> 1;
    halfWidth = middles * FX32(16) + EDGE_WIDTH;
    fx32 middle = length >> 1;
    platforms.init(this, middle, middle + CAP_HEIGHT, halfWidth, SLOPE_WIDTH, 0);
    platforms.setModifier(TILE_MODIFIER_NO_SLIDING);
    surfaceHeight = middle + CAP_HEIGHT;
    placePlatforms(Vec2(0, middle), 0);
    if (settings & SETTING_STRETCHES) {
        length = getLength();
        setLength(length);
    }
    platforms.link();
    picture.setup(length, middles);
    if (settings & SETTING_WAITS)
        switchState(&SwayingMushroom::waitState, NULL);
    else
        switchState(&SwayingMushroom::swayState, NULL);
    return 1;
}

bool SwayingMushroom::swayState(void*)
{
    if (updateStep == 0)
        updateStep++;
    else if (updateStep != -1)
        swayAngle += swaySpeed;
    return true;
}

bool SwayingMushroom::waitState(void*)
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        if (isPlayerOn())
            switchState(&SwayingMushroom::swayState, NULL);
    }
    return true;
}

bool SwayingMushroom::isPlayerOn()
{
    RotatingPlatform* end = platforms.platforms + MushroomPlatforms::COUNT;
    for (RotatingPlatform* platform = platforms.platforms; platform < end; platform++) {
        for (PlatformMgr* manager = platform->managers; manager != NULL; manager = manager->next) {
            if (manager->owner->actorType == ACTOR_PLAYER)
                return true;
        }
    }
    return false;
}

void SwayingMushroom::placePlatforms(const Vec2& center, u16 newAngle)
{
    RotatingPlatform& top = platforms.platforms[MushroomPlatforms::TOP];
    top.height = surfaceHeight;
    top.center.x = center.x;
    top.center.y = center.y;
    top.angle = newAngle;

    fx16 cos = FX_Cos(newAngle);
    fx16 sin = FX_Sin(newAngle);
    fx32 upX = -FX_Mul(surfaceHeight, sin);
    fx32 upY = FX_Mul(surfaceHeight, cos);
    RotatingPlatform& right = platforms.platforms[MushroomPlatforms::RIGHT];
    right.center.x = FX_Mul(halfWidth, cos) + upX + center.x;
    right.center.y = FX_Mul(halfWidth, sin) + upY + center.y;
    right.angle = newAngle - SLOPE_ANGLE;
    RotatingPlatform& left = platforms.platforms[MushroomPlatforms::LEFT];
    left.center.x = FX_Mul(-halfWidth, cos) + upX + center.x;
    left.center.y = FX_Mul(-halfWidth, sin) + upY + center.y;
    left.angle = newAngle + SLOPE_ANGLE;
}

bool SwayingMushroom::updateState(void* arg)
{
    return (this->*updateFunction)(arg);
}

bool SwayingMushroom::switchState(StateFunction function, void* arg)
{
    if (updateFunction == function)
        return true;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)(arg);
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)(arg);
    return true;
}

bool SwayingMushroom::onPrepareResources()
{
    return picture.load(type);
}

bool SwayingMushroom::loadResources()
{
    SwayingMushroomPicture::loadFiles(MushroomCap::TYPE_ORANGE);
    SwayingMushroomPicture::loadFiles(MushroomCap::TYPE_GREEN);
    return resetDepth();
}

Object* SwayingMushroom::construct()
{
    return new SwayingMushroom;
}

bool WanderingMushroom::updateMain()
{
    updateWandering();
    platforms.follow();
    destroyInactive(0);
    return true;
}

s32 WanderingMushroom::onCreate()
{
    if (!SwayingMushroom::onCreate())
        return 0;
    speed = (settings >> 24 & 0xF) + 1;
    onLine = settings >> 28 & 1;
    permanentDestroy = settings >> 31 & 1;
    direction = 0;
    fx32 velocityX = FX_Mul(speed << 12, FX32(0.25));
    speeds[0] = velocityX;
    speeds[1] = -velocityX;
    if (onLine) {
        line.create(Vec2(position.x, position.y), velocityX, false);
        line.start();
    } else {
        targetVelocity.x = speeds[direction];
        targetVelocity.y = 0;
        targetVelocity.z = 0;
    }
    collisionMgr.init(this, NULL, NULL, &sideSensor, NULL);
    switchWandering(waitFunction);
    collisionType = COLLISION_UNK1;
    return 1;
}

bool WanderingMushroom::wanderState()
{
    if (wanderStep == 0) {
        wanderStep++;
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        accelH = FX32(0.125);
        cooldownA = 16;
        growingReach = 0x300;
        growingStretch = 8;
        reach = growingReach;
        stretch = growingStretch << 12;
        phase = PHASE_GROWING;
        return true;
    }
    if (wanderStep == -1)
        return true;

    if (onLine) {
        line.update();
        Vec2 place = line.getPosition();
        position.x = place.x;
        position.y = place.y;
        pictureOrigin.x = place.x;
        pictureOrigin.y = place.y;
    } else {
        updateHorizontalVelocity();
        applyMovement();
        pictureOrigin.x = position.x;
        if (collisionMgr.updateSideSensors(NULL, (CollisionMgr::SensorFlags)0)) {
            direction ^= 1;
            targetVelocity.x = speeds[direction];
            velocity.x = -velocity.x;
        }
    }

    // Whenever it stands upright a random number decides to which side it leans next, and how far.
    bool upright = false;
    u16 nextAngle = swayAngle + swaySpeed;
    if (swaysLeft) {
        if (nextAngle >= 0x8000)
            upright = true;
    } else {
        if ((s16)nextAngle > 0)
            upright = true;
    }
    if (upright) {
        u32 random = getRandom() >> 16;
        swaysLeft = random >> 4 & 1;
        nextAngle = swaysLeft ? 0 : 0x8000;
        if (phase == PHASE_GROWING) {
            if (cooldownA == 0) {
                phase = PHASE_SHORT;
                cooldownA = 16;
            }
            growingReach += 0x40;
            growingStretch += 4;
            if (growingStretch >= 32)
                growingStretch = 32;
            stretch = growingStretch << 12;
            reach = growingReach;
        } else if (phase == PHASE_SHORT) {
            if (cooldownA == 0)
                phase = PHASE_RANDOM;
            stretch = (fullStretch >> 1) << 12;
            reach = normalReach;
        } else {
            if (random >> 1 & 1)
                stretch = fullStretch << 12;
            else
                stretch = (fullStretch >> 1) << 12;
            switch (random >> 8 & 3) {
            case 0:
            case 2:
                reach = normalReach;
                break;
            default:
                reach = wideReach;
                break;
            }
        }
    }
    swayAngle = nextAngle;
    updateSwaying();
    return true;
}

bool WanderingMushroom::waitState()
{
    if (wanderStep == 0) {
        wanderStep++;
        swaysLeft = false;
        fullStretch = stretch >> 12;
        normalReach = reach;
        wideReach = reach << 1;
        narrowReach = reach >> 1;
        stretch = fullStretch << 12;
        swayAngle = 0x8000;
        updateSwaying();
    } else if (wanderStep != -1) {
        if (isPlayerOn())
            switchWandering(wanderFunction);
    }
    return true;
}

bool WanderingMushroom::updateWandering()
{
    if (updateWander == NULL)
        switchWandering(waitFunction);
    return (this->**updateWander)();
}

bool WanderingMushroom::switchWandering(const WanderFunction& function)
{
    if (updateWander == &function)
        return true;
    if (updateWander != NULL) {
        wanderStep = -1;
        (this->**updateWander)();
    }
    updateWander = &function;
    wanderStep = 0;
    (this->**updateWander)();
    return true;
}

Object* WanderingMushroom::construct()
{
    return new WanderingMushroom;
}
