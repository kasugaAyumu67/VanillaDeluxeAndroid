// ov107
#include "Actors/ClimbingRope.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"

enum { FILE_ROPE_TEXTURE = 0x5C2 };
enum { SFX_ROPE_SWING = 3 };

enum { SWING_SPEED = 0x200, SWING_SLOWDOWN = 0x20 };    // the second for each tile of length
enum { MIDDLE_DELAY = 12, END_DELAY = 24 };             // frames the two lower segments are behind the first one

#define MIN_SWING_WIDTH 0x400
#define MAX_SWING_WIDTH 0x3C00
#define GRAB_SWING_WIDTH 0x2000             // taking hold of it adds nothing beyond this
#define QUIET_WIDTH 0x800                   // the sound gets louder from here
#define LOUD_WIDTH 0x2800                   // to here

#define FIRST_SEGMENT_MIN FX32(32)
#define BELOW_HOLDER FX32(4)

const ClimbingRope::UpdateFunction ClimbingRope::updateFunctions[2] = {
    &ClimbingRope::updateSwinging, &ClimbingRope::updatePushed
};

const ActorProfile ClimbingRope::profile = { ClimbingRope::construct, 0xC4, 0xF2, ClimbingRope::loadResources };

inline void ClimbingRope::placeNodes()
{
    for (s32 i = 0; i < RopePendulum::SEGMENT_COUNT; i++) {
        setNode(pendulum.joints[i + 1].sub(pendulum.joints[0]), i + 1);
        setNodeLength(pendulum.lengths[i], i);
    }
}

bool ClimbingRope::loadResources()
{
    CurveStrip::loadFile(FILE_ROPE_TEXTURE);
    return true;
}

void ClimbingRope::updateSegments(fx32 holdHeight)
{
    fx32 target = holdHeight + BELOW_HOLDER;
    if (target > length)
        target = length;
    if (target < FIRST_SEGMENT_MIN)
        target = FIRST_SEGMENT_MIN;
    Math::lerpFx32(segmentLengths[0], target, FX32(0.0625), FX32(8), 16);
    segmentLengths[1] = (length - segmentLengths[0]) / 2;
    segmentLengths[2] = length - segmentLengths[0] - segmentLengths[1];
    pendulum.setLengths(segmentLengths[0], segmentLengths[1], segmentLengths[2], NULL);
}

void ClimbingRope::updateSwingWidth(s32 push)
{
    s32 power = FX32(1) - FX_Sin(swingAngle & 0x7FFF);      // the most while it hangs straight down
    s32 step;
    if (push != 0) {
        s16 movement = swingAngle + 0x4000;
        if ((movement ^ push) < 0)
            step = power * pushes[1] >> 12;
        else
            step = power * pushes[0] >> 12;
    } else {
        step = power * pushes[2] >> 12;
    }
    swingWidth += step;
}

void ClimbingRope::updateAngle()
{
    rotation.z = FX_Sin(swingAngle) * swingWidth >> 12;
}

s32 ClimbingRope::updatePushed()
{
    fx32 holdHeight = 0;
    s32 push = 0;
    s32 holders = 0;
    for (PendulumController* holder = pendulum.activeController; holder != NULL; holder = holder->nextController) {
        s8 playerID = holder->owner->linkedPlayerID;
        if ((u32)playerID < 2) {
            if (holder->grabHeight > holdHeight)
                holdHeight = holder->grabHeight;
            u16 keys = Input::playerKeysHeld[playerID];
            if (keys & PAD_KEY_LEFT)
                push--;
            else if (keys & PAD_KEY_RIGHT)
                push++;
            holders++;
        }
    }
    updateSegments(holdHeight);
    if (holders != 0 && holderCount == 0)
        startSwing();

    s16 speed = swingSpeed;
    swingAngle += speed;
    updateSwingWidth(push);
    if (swingWidth < MIN_SWING_WIDTH) {
        swingWidth = MIN_SWING_WIDTH;
        if (push != 0)
            swingAngle += speed + (speed >> 1);
    } else if (swingWidth > MAX_SWING_WIDTH) {
        swingWidth = MAX_SWING_WIDTH;
    }
    updateAngle();
    return holders;
}

void ClimbingRope::startSwing()
{
    s16 angle = rotation.z;
    fx32 momentum = FX_Mul(FX_Mul(pendulum.velocityX, FX_Cos(angle)), FX32(0.3125));
    s32 room = GRAB_SWING_WIDTH - swingWidth;
    if (room < 0)
        return;
    s32 widening = FX_Mul(momentum, room) >> 1;
    s32 turned = angle < 0 ? -angle : angle;
    if (widening < 0) {
        swingWidth = turned - widening;
        swingAngle = 0x8000 - Math::arcSine(angle, swingWidth);     // on its way to the left
    } else {
        swingWidth = turned + widening;
        swingAngle = Math::arcSine(angle, swingWidth);
    }
}

s32 ClimbingRope::updateSwinging()
{
    fx32 holdHeight = 0;
    s32 holders = 0;
    for (PendulumController* holder = pendulum.activeController; holder != NULL; holder = holder->nextController) {
        if ((u32)holder->owner->linkedPlayerID < 2) {
            holders++;
            if (holder->grabHeight > holdHeight)
                holdHeight = holder->grabHeight;
        }
    }
    updateSegments(holdHeight);
    swingAngle += swingSpeed;
    updateAngle();
    return holders;
}

bool ClimbingRope::updateMain()
{
    if (pendulum.activeController == NULL && destroyInactive(0))
        return true;
    holderCount = (this->*updateFunctions[updateID])();
    angles[angleIndex] = rotation.z;
    angleIndex++;
    angleIndex %= ANGLE_COUNT;
    pendulum.unk1E = swingAngle;
    pendulum.setAngles(rotation.z, angles[(angleIndex - MIDDLE_DELAY) & (ANGLE_COUNT - 1)],
        angles[(angleIndex - END_DELAY) & (ANGLE_COUNT - 1)]);
    pendulum.update();

    bool turned = false;
    if (swingAngle > 0) {
        if (!side && swingAngle >= 0x4000) {
            side = true;
            turned = true;
        }
    } else if (side && swingAngle >= -0x4000) {
        side = false;
        turned = true;
    }
    placeNodes();

    if (turned) {
        s16 loudness = swingWidth;
        if (loudness < QUIET_WIDTH)
            loudness = QUIET_WIDTH;
        if (loudness > LOUD_WIDTH)
            loudness = LOUD_WIDTH;
        s16 volume = (loudness - QUIET_WIDTH) * 128 / (LOUD_WIDTH - QUIET_WIDTH);
        if (volume > 127)
            volume = 127;
        if (volume > 0) {
            Vec3 place(pendulum.joints[1].x, pendulum.joints[1].y, 0);
            SND::playSFX(SFX_ROPE_SWING, &place, volume);
        }
    }
    return true;
}

s32 ClimbingRope::onRender()
{
    Vec3 place(position);
    Vec3s angle(rotation);
    wrapPosition(place, &angle, true);
    drawStrip(place, NODE_COUNT);
    return 1;
}

void ClimbingRope::onCleanupResources()
{
}

s32 ClimbingRope::onDestroy()
{
    pendulum.unlink();
    return 1;
}

bool ClimbingRope::onPrepareResources()
{
    return strip.strip.load(FILE_ROPE_TEXTURE);
}

s32 ClimbingRope::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    rotation.z = 0;
    holderCount = 0;

    u8 lengthSetting = settings & SETTING_LENGTH;
    if (lengthSetting > MAX_SETTING_LENGTH)
        lengthSetting = MAX_SETTING_LENGTH;
    s32 tiles = lengthSetting + MIN_LENGTH;
    length = tiles * TILE_SIZE;
    segmentLengths[0] = FIRST_SEGMENT_MIN;
    segmentLengths[2] = (length - FIRST_SEGMENT_MIN) / 2;
    segmentLengths[1] = segmentLengths[2];

    // A longer one is slower and harder to push.
    swingSpeed = SWING_SPEED - lengthSetting * SWING_SLOWDOWN;
    pushes[0] = FX_Div(FX32(1024), FX32(tiles)) >> 12;
    pushes[1] = FX_Div(FX32(-1024), FX32(tiles)) >> 12;
    pushes[2] = FX_Div(FX32(-512), FX32(tiles)) >> 12;
    for (s32 i = 0; i < ANGLE_COUNT; i++)
        angles[i] = 0;
    angleIndex = 0;
    side = false;
    updateID = 0;
    if (settings & SETTING_PUSHED)
        updateID = 1;

    s16 startWidth = ((settings & SETTING_SWING_WIDTH) >> 4) << 10;
    if (updateID == 0) {
        swingWidth = startWidth;
        swingAngle = swingSpeed * Game::actorTimer + (((settings & SETTING_START_ANGLE) >> 8) << 12);
        updateAngle();
        for (s32 i = 0; i < ANGLE_COUNT; i++)
            angles[i] = rotation.z;
    }
    bool swings = updateID != 0 || startWidth != 0;
    pendulum.init(this, segmentLengths[0], segmentLengths[1], segmentLengths[2], 0, 0, 0, 0, NULL, Pendulum::FLAG_1,
        swings);
    pendulum.link();
    unk730 = 0;
    setupStrip();
    placeNodes();
    collisionType = COLLISION_UNK1;
    return 1;
}

void ClimbingRope::drawStrip(const Vec3& position, s32 nodeCount)
{
    strip.draw(position, nodeCount);
}

void ClimbingRope::setNodeLength(fx32 length, s32 index)
{
    strip.nodeLengths[index] = length;
}

void ClimbingRope::setNode(const Vec2& node, s32 index)
{
    strip.nodes[index].x = node.x;
    strip.nodes[index].y = node.y;
}

void ClimbingRope::setupStrip()
{
    strip.setup(4, FX32(8));
}

Object* ClimbingRope::construct()
{
    return new ClimbingRope;
}
