// ov098
#include "Actors/Tightrope.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Nitro/Gx.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "System/Cache.hpp"
#include "System/Heap.hpp"

enum { FILE_END_MODEL = 0x5C3 };

#define DEPTH FX32(-24)                     // of the rope below a player
#define STILL_DEPTH FX32(-8)                // without one
#define END_WIDTH FX32(16)                  // closer to an end, or to the other player, it is less deep
#define JUMP_DURATION 22                    // the longest

const ActorProfile Tightrope::profile = { construct, 0xE8, 0xC3, loadResources };

bool Tightrope::loadResources()
{
    FS::Cache::loadFile(FILE_END_MODEL, false);
    TightropeStrip::loadFile();
    return true;
}

Vec2 Tightrope::getBendPoint(bool second) const
{
    Vec2 point = second ? platform.bendPoint2Abs : platform.bendPoint1Abs;
    point.x -= platform.pointStart.x;
    point.y -= platform.pointStart.y;
    return point;
}

inline fx32 Tightrope::getTargetY(s32 index, s32 playerCount) const
{
    fx32 x = points[index].x;
    if (x < END_WIDTH)
        return FX_Mul(x >> 4, DEPTH);
    if (x > points[POINT_END].x - END_WIDTH) {
        if (playerCount == 1)
            return FX_Mul((points[POINT_END].x - x) >> 4, DEPTH);
        return FX_Mul((points[index + 1].x - x) >> 4, DEPTH);
    }
    return DEPTH;
}

inline void Tightrope::updatePlayerOnIt(s32 index, s32 playerCount, Player& player)
{
    u8 playerID = player.linkedPlayerID;
    Vec2& point = points[index];
    SpringFunction& spring = springs[playerID];
    point.x = player.position.x - position.x;
    if (!(playersOnIt & 1 << playerID)) {
        fx32 lineY = FX_Div(FX_Mul(point.x, platform.pointStep.y), platform.pointStep.x);
        spring.value = player.position.y - (position.y + lineY);
    }
    point.y = spring.processExponentialSmooth(getTargetY(index, playerCount), FX32(0.25), FX32(1), 0x10);

    // How long a jump from here can be held: longer in the middle, and only once the rope is down.
    fx32 depth = FX_Div(spring.value, DEPTH);
    fx32 fromEnd = point.x;
    if (fromEnd > halfWidth)
        fromEnd = halfWidth * 2 - fromEnd;
    fx32 centered = FX_Mul(FX_Div(fromEnd, halfWidth), FX32(1.125));
    if (centered > FX32(1))
        centered = FX32(1);
    player.ropeJumpDuration = FX_Mul(depth, FX_Mul(centered, FX32(0.5)) + FX32(0.5)) * JUMP_DURATION >> 12;
}

inline void Tightrope::updateStrip()
{
    Vec2 bend = getBendPoint(false);
    strip.corners[POINT_BEND_1].x = bend.x;
    strip.corners[POINT_BEND_1].y = bend.y;
    bend = getBendPoint(true);
    strip.corners[POINT_BEND_2].x = bend.x;
    strip.corners[POINT_BEND_2].y = bend.y;
}

bool Tightrope::updateMain()
{
    Player* players[2] = { NULL, NULL };
    s32 playerCount = 0;
    for (PlatformMgr* manager = platform.managers; manager != NULL; manager = manager->next) {
        if (manager->owner->actorType == ACTOR_PLAYER)
            players[playerCount++] = static_cast<Player*>(manager->owner);
    }
    if (playerCount == 2 && players[0]->position.x > players[1]->position.x) {
        Player* right = players[0];
        players[0] = players[1];
        players[1] = right;
    }

    if (playerCount > 0) {
        u8 standing = 0;
        for (s32 i = 0; i < playerCount; i++) {
            u8 playerBit = 1 << players[i]->linkedPlayerID;
            standing |= playerBit;
            updatePlayerOnIt(POINT_BEND_1 + i, playerCount, *players[i]);
            playersOnIt |= playerBit;
        }
        if (playerCount == 1) {
            points[POINT_BEND_2].x = points[POINT_BEND_1].x;
            points[POINT_BEND_2].y = points[POINT_BEND_1].y;
            if (standing & 1)
                springs[1] = springs[0];
            else
                springs[0] = springs[1];
            strip.shape = TightropeStrip::BENT_AT_ONE_NEAR;
        } else {
            strip.shape = TightropeStrip::BENT_AT_TWO;
        }
        playersOnIt &= standing;
    } else {
        playersOnIt = 0;
        Math::lerpFx32(points[POINT_BEND_1].x, halfWidth, FX32(0.125), FX32(1), 0x10);
        Math::lerpFx32(points[POINT_BEND_2].x, halfWidth, FX32(0.125), FX32(1), 0x10);
        points[POINT_BEND_1].y = springs[0].processSpring(STILL_DEPTH, false);
        points[POINT_BEND_2].y = springs[1].processSpring(STILL_DEPTH, false);
        strip.shape = TightropeStrip::BENT_AT_ONE;
    }

    platform.bendPoint1.x = points[POINT_BEND_1].x;
    platform.bendPoint1.y = points[POINT_BEND_1].y;
    platform.bendPoint2.x = points[POINT_BEND_2].x;
    platform.bendPoint2.y = points[POINT_BEND_2].y;
    platform.follow();
    updateStrip();
    endPlatforms[0].follow();
    endPlatforms[1].follow();
    destroyInactive(0);
    return true;
}

s32 Tightrope::onRender()
{
    Vec3 place;
    place.x = platform.pointStart.x;
    place.y = platform.pointStart.y - FX32(5);
    place.z = position.z + FX32(16);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    endModel.drawAt(Game::modelMatrix, &scale);
    place.x = platform.pointEnd.x;
    place.y = platform.pointEnd.y - FX32(5);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    endModel.drawAt(Game::modelMatrix, &scale);

    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&Game::viewMatrix);
    place.x = position.x;
    place.y = position.y - FX32(2);
    place.z = position.z;
    strip.draw(place);
    return 1;
}

void Tightrope::onCleanupResources()
{
}

s32 Tightrope::onDestroy()
{
    platform.unlink();
    endPlatforms[0].unlink();
    endPlatforms[1].unlink();
    return 1;
}

bool Tightrope::onPrepareResources()
{
    if (!endModel.create(FS::Cache::getFile(FILE_END_MODEL), 0, 0))
        return false;
    return strip.load();
}

s32 Tightrope::onCreate()
{
    if (!prepareResourcesSafe(0x40, Memory::gameHeapPtr))
        return 0;
    position.z = FX32(256);
    scale.x = FX32(1);
    scale.y = FX32(1);
    scale.z = FX32(1);
    u32 bits = settings;
    halfWidth = (bits >> SETTING_WIDTH_SHIFT) << 15;
    if (halfWidth == 0)
        halfWidth = FX32(128);
    s32 rise = bits >> SETTING_RISE_SHIFT & 0xF;
    if (rise >= 8)
        rise -= 16;
    points[POINT_START].x = 0;
    points[POINT_START].y = 0;
    points[POINT_BEND_1].x = halfWidth;
    points[POINT_BEND_1].y = STILL_DEPTH;
    points[POINT_BEND_2].x = halfWidth;
    points[POINT_BEND_2].y = STILL_DEPTH;
    points[POINT_END].x = halfWidth * 2;
    points[POINT_END].y = rise << 16;

    Vec2 start = points[POINT_START];
    Vec2 end = points[POINT_END];
    Vec2 bend1 = points[POINT_BEND_1];
    Vec2 bend2 = points[POINT_BEND_2];
    platform.init(this, start, end, bend1, bend2);
    platform.link();
    endPlatforms[0].init(this, points[POINT_START].x, points[POINT_START].y, FX32(3), FX32(8), FX32(-8), 0, 0, NULL);
    endPlatforms[0].link();
    endPlatforms[1].init(this, points[POINT_END].x, points[POINT_END].y, FX32(3), FX32(8), FX32(-8), 0, 0, NULL);
    endPlatforms[1].link();

    strip.setup();
    strip.shape = TightropeStrip::BENT_AT_ONE;
    strip.corners[POINT_START].x = points[POINT_START].x;
    strip.corners[POINT_START].y = points[POINT_START].y;
    updateStrip();
    strip.corners[POINT_END].x = points[POINT_END].x;
    strip.corners[POINT_END].y = points[POINT_END].y;
    springs[0].create(FX32(0.25), 0x140, points[POINT_BEND_1].y, 0x7FFFFFFF);
    springs[1].create(FX32(0.25), 0x140, points[POINT_BEND_2].y, 0x7FFFFFFF);
    playersOnIt = 0;
    collisionType = COLLISION_UNK1;
    return 1;
}

Object* Tightrope::construct()
{
    return new Tightrope;
}
