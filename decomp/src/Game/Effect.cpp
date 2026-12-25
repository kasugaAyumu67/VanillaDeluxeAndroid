// ov010
#include "Game/Effect.hpp"
#include "Game/Fireball.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageActor.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Nitro/Gx.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"

#define SCREEN_HEIGHT FX32(224)             // with some below

enum {
    SFX_STAR_COLLECTED = 0x17B
};

enum {                                      // data of glitter
    GLITTER_FRAME = 0,
    GLITTER_PICTURE = 1,
    GLITTER_KIND = 2
};

enum {                                      // data of a red coin's number
    NUMBER_STEP = 0,
    NUMBER_SHRINKS = 1,
    NUMBER_PULSES = 2,
    NUMBER_COLOR = 3
};

enum { LAST_RED_COIN = 7 };

const u8 Effect::glitterDurations[GLITTER_COUNT] = { 3, 3, 6, 3, 6 };
const u8 Effect::glitterFrameCounts[GLITTER_COUNT] = { 5, 4, 3, 4, 3 };
const fx32 Effect::droppedStarVelocitiesX[2] = { FX32(1.5), FX32(-1.5) };
const u16 Effect::redNumberPalettes[4] = { 0, 1, 14, 1 };
const fx32 Effect::pipeShardVelocitiesX[CHILD_COUNT] = { FX32(2), FX32(2.25), FX32(2.75), FX32(3) };
const fx32 Effect::volcanoDebrisVelocitiesX[CHILD_COUNT] = { FX32(-1), FX32(1), FX32(-1), FX32(1) };
const fx32 Effect::starPlaces[8] = {
    FX32(16), FX32(32), FX32(48), FX32(64), FX32(80), FX32(96), FX32(112), FX32(128)
};
const fx32 Effect::volcanoDebrisOffsets[2][CHILD_COUNT] = {
    { FX32(-4), FX32(4), FX32(-4), FX32(4) },
    { FX32(4), FX32(4), FX32(-4), FX32(-4) }
};
const u8 Effect::glitterFrames[GLITTER_COUNT * GLITTER_FRAMES_MAX] = {
    0, 1, 2, 3, 4, 0xFF, 0xFF, 0xFF,
    5, 6, 7, 8, 0xFF, 0xFF, 0xFF, 0xFF,
    9, 10, 11, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    12, 13, 14, 15, 0xFF, 0xFF, 0xFF, 0xFF,
    16, 17, 18, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
const fx32 Effect::pipeShardVelocitiesY[3][CHILD_COUNT] = {
    { FX32(2.8125), FX32(3.9375), FX32(3.75), FX32(3.875) },
    { FX32(3.75), FX32(3.5), FX32(3.6875), FX32(2.5625) },
    { FX32(3.9375), FX32(4.3125), FX32(3.75), FX32(3.375) }
};
const Effect::BrickPiece Effect::bigBrickPieces1[CHILD_COUNT] = {
    { FX32(-4), 0,
      { { FX32(6), FX32(1) }, { FX32(-6), FX32(1) }, { FX32(-1), FX32(2.5) }, { FX32(-1), FX32(1) } } },
    { FX32(4), 0,
      { { FX32(5), FX32(3) }, { FX32(-5), FX32(3) }, { FX32(1), FX32(2.5) }, { FX32(1), FX32(1) } } },
    { FX32(-4), FX32(6.75),
      { { FX32(6), FX32(3) }, { FX32(-6), FX32(3) }, { FX32(-1.5), FX32(3) }, { FX32(-1.5), FX32(1.5) } } },
    { FX32(4), FX32(6.75),
      { { FX32(5), FX32(1) }, { FX32(-5), FX32(1) }, { FX32(1.5), FX32(3) }, { FX32(1.5), FX32(1.5) } } }
};
const Effect::BrickPiece Effect::bigBrickPieces2[CHILD_COUNT] = {
    { 0, 0,
      { { FX32(6), FX32(1) }, { FX32(-6), FX32(1) }, { FX32(-1), FX32(2.5) }, { FX32(-1), FX32(1) } } },
    { FX32(-4), FX32(3.375),
      { { FX32(5), FX32(3) }, { FX32(-5), FX32(3) }, { FX32(1), FX32(2.5) }, { FX32(1), FX32(1) } } },
    { FX32(4), FX32(3.75),
      { { FX32(6), FX32(3) }, { FX32(-6), FX32(3) }, { FX32(-1.5), FX32(3) }, { FX32(-1.5), FX32(1.5) } } },
    { 0, FX32(6.75),
      { { FX32(5), FX32(1) }, { FX32(-5), FX32(1) }, { FX32(1.5), FX32(3) }, { FX32(1.5), FX32(1.5) } } }
};
const Effect::BrickPiece Effect::brickPieces1[CHILD_COUNT] = {
    { FX32(-4), 0,
      { { FX32(2.5), FX32(0.5) }, { FX32(-2.5), FX32(0.5) }, { FX32(-1), FX32(2.5) }, { FX32(-1), FX32(1) } } },
    { FX32(4), 0,
      { { FX32(3), FX32(1.5) }, { FX32(-3), FX32(1.5) }, { FX32(1), FX32(2.5) }, { FX32(1), FX32(1) } } },
    { FX32(-4), FX32(6.75),
      { { FX32(3), FX32(1.5) }, { FX32(-3), FX32(1.5) }, { FX32(-1.5), FX32(3) }, { FX32(-1.5), FX32(1.5) } } },
    { FX32(4), FX32(6.75),
      { { FX32(2.5), FX32(0.5) }, { FX32(-2.5), FX32(0.5) }, { FX32(1.5), FX32(3) }, { FX32(1.5), FX32(1.5) } } }
};
const Effect::BrickPiece Effect::brickPieces2[CHILD_COUNT] = {
    { 0, 0,
      { { FX32(2.5), FX32(0.5) }, { FX32(-2.5), FX32(0.5) }, { FX32(-1), FX32(2.5) }, { FX32(-1), FX32(1) } } },
    { FX32(-4), FX32(3.375),
      { { FX32(3), FX32(1.5) }, { FX32(-3), FX32(1.5) }, { FX32(1), FX32(2.5) }, { FX32(1), FX32(1) } } },
    { FX32(4), FX32(3.75),
      { { FX32(3), FX32(1.5) }, { FX32(-3), FX32(1.5) }, { FX32(-1.5), FX32(3) }, { FX32(-1.5), FX32(1.5) } } },
    { 0, FX32(6.75),
      { { FX32(2.5), FX32(0.5) }, { FX32(-2.5), FX32(0.5) }, { FX32(1.5), FX32(3) }, { FX32(1.5), FX32(1.5) } } }
};
const Effect::BrickPiece* const Effect::brickPieces[4] = { brickPieces1, brickPieces2, bigBrickPieces1, bigBrickPieces2 };

void Effect::updateVolcanoDebris()
{
    if (updateStep == 0) {
        life = 128;
        updateStep++;
    } else if (updateStep != -1) {
        life--;
        if (life == 0) {
            Effects::destroy(slot);
            return;
        }
        for (s32 i = 0; i < CHILD_COUNT; i++) {
            ChildEffect& child = brickMeteorChildren[i];
            position = child.position;
            velocity = child.velocity;
            applyGravity();
            applyVelocity();
            child.velocity = velocity;
            child.position = position;
            if (life % 4 == 0) {
                child.frame++;
                if (child.frame == 4)
                    child.frame = 0;
            }
        }
    }
}

void Effect::renderVolcanoDebris()
{
    Vec3 place;
    Vec3s angles = rotation;
    const OAM::Anim::FrameEntry& pictures = volcanoDebrisPictures[(type & 1) ^ 1];
    for (s32 i = 0; i < CHILD_COUNT; i++) {
        ChildEffect& child = brickMeteorChildren[i];
        place = child.position;
        StageActor::wrapPosition(place, &angles, true);
        OAM::drawSprite(pictures.frames[child.frame].oamAttrs, place.x, place.y, (OAM::Flags)child.palette, 0, 0, NULL, 0,
                        NULL, OAM::SETTINGS_NONE);
    }
}

void Effect::initVolcanoDebris()
{
    u8 big = type & 1;
    gravity = FX32(-0.1875);
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    for (s32 i = 0; i < CHILD_COUNT; i++) {
        ChildEffect& child = brickMeteorChildren[i];
        child.position = position;
        child.position.x += volcanoDebrisOffsets[0][i] << big;
        child.position.y += volcanoDebrisOffsets[1][i] << big;
        if (big) {
            child.position.x += Net::getRandomBelow(5) * FX32(1);
            child.position.y += Net::getRandomBelow(5) * FX32(1);
        }
        child.velocity.x = volcanoDebrisVelocitiesX[i];
        if (Net::getRandomBelow(2) != 0)
            child.velocity.x += Net::getRandomBelow(5) * FX32(0.1875);
        else
            child.velocity.x -= Net::getRandomBelow(5) * FX32(0.1875);
        child.velocity.y = Net::getRandomBelow(5) * FX32(0.25) + FX32(1);
        child.frame = Net::getRandomBelow(4);
        child.palette = i % 2 != 0 ? OAM::FLIP_X : OAM::FLAGS_NONE;
    }
}

void Effect::decrementBrickCounter()
{
    Effects::activeBricks--;
    if (Effects::activeBricks < 0)
        Effects::activeBricks = 0;
}

void Effect::incrementBrickCounter()
{
    Effects::activeBricks++;
}

void Effect::updateBricks()
{
    if (updateStep == 0) {
        data[1] = 0;
        updateStep++;
    } else if (updateStep != -1) {
        life--;
        if (life == 0) {
            Effects::destroy(slot);
            return;
        }
        data[1]++;
        data[1] &= 7;
        for (s32 i = 0; i < ticker; i++) {
            ChildEffect& child = brickMeteorChildren[i];
            position = child.position;
            velocity = child.velocity;
            applyGravity();
            Vec3 step(velocity.x, velocity.y, velocity.z);
            if (type & SLOW_PIECES) {
                step.x >>= 8;
                step.y >>= 8;
                step.z >>= 8;
            }
            applyVelocity(step);
            child.velocity = velocity;
            child.position = position;
            if (data[1] == 0) {
                child.frame++;
                child.frame &= 3;
            }
        }
    }
}

void Effect::renderBricks()
{
    Vec3 place;
    Vec3s angles = rotation;
    u8 color = type >> 8 & 0xF;
    if (color >= 8)
        color = 0;
    for (s32 i = 0; i < ticker; i++) {
        ChildEffect& child = brickMeteorChildren[i];
        place = child.position;
        StageActor::wrapPosition(place, &angles, true);
        OAM::drawSprite(brickPictures[color][child.frame], place.x, place.y, OAM::FLAGS_NONE, 0, 1, NULL, 0, NULL,
                        OAM::SETTINGS_NONE);
    }
}

void Effect::initBricks()
{
    gravity = FX32(-0.1875);
    targetVelocity.x = 0;
    targetVelocity.y = FX32(-4);
    targetVelocity.z = 0;
    s8 breaker = playerID & 3;                  // 3 is nobody
    if (Effects::activeBricks >= 16) {
        life = 64;
        ticker = 2;
    } else if (Effects::activeBricks >= 12) {
        life = 96;
        ticker = 3;
    } else {
        life = 128;
        ticker = 4;
    }
    s8 set = 0;
    if (breaker != 3 && Game::getPlayer(breaker)->isMega())
        set = 2;
    if (Net::getRandom() & 1)
        set++;
    const BrickPiece* pieces = brickPieces[set];
    u32 direction = type & 3;
    for (s32 i = 0; i < ticker; i++) {
        ChildEffect& child = brickMeteorChildren[i];
        position.z = 0;
        child.position = position;
        child.position.x += pieces[i].x;
        child.position.y += pieces[i].y;
        child.velocity.x = pieces[i].speeds[direction].x;
        child.velocity.y = pieces[i].speeds[direction].y;
        if (Net::getRandom() & 1)
            child.velocity.x += Net::getRandom() & 0x7FF;
        else
            child.velocity.x -= Net::getRandom() & 0x7FF;
        child.velocity.y += Net::getRandom() & 0xFFF;
        child.frame = i % 2 * 2;
    }
}

void Effect::updatePipeShards()
{
    if (updateStep == 0) {
        updateStep++;
    } else if (updateStep != -1) {
        life--;
        if (life == 0)
            Effects::destroy(slot);
        data[0]++;
        data[0] &= 7;
        for (s32 i = 0; i < CHILD_COUNT; i++) {
            ChildEffect& child = pipeChildren[i];
            position = child.position;
            velocity = child.velocity;
            applyGravity();
            applyVelocity();
            child.velocity = velocity;
            child.position = position;
            if (data[0] == 0)
                child.frame ^= 1;
        }
    }
}

void Effect::renderPipeShards()
{
    const u8 palettes[3] = { 0, 2, 0xFF };
    u8 color = palettes[type & 3];
    Vec2 scale;
    if (type & 0x100) {
        scale.x = FX32(0.5);
        scale.y = FX32(0.5);
    } else {
        scale.x = FX32(1);
        scale.y = FX32(1);
    }
    for (s32 i = 0; i < CHILD_COUNT; i++) {
        ChildEffect& child = pipeChildren[i];
        OAM::drawSprite(pipeShardPictures[child.frame], child.position.x, child.position.y, OAM::FLAGS_NONE, color, 1,
                        &scale, 0, NULL, OAM::SETTINGS_NONE);
    }
}

void Effect::initPipeShards()
{
    Vec3 place(position.x, position.y, position.z);
    place.x -= FX32(12);
    const fx32* velocitiesY = pipeShardVelocitiesY[Net::getRandomBelow(3)];
    for (s32 i = 0; i < CHILD_COUNT; i++) {
        ChildEffect& child = pipeChildren[i];
        child.position.x = place.x;
        child.position.y = place.y;
        child.position.z = place.z;
        place.x += FX32(6.75);
        fx32 velocityX;
        fx32 velocityY;
        if (settingB == 1) {
            velocityX = -pipeShardVelocitiesX[CHILD_COUNT - 1 - i];
            velocityY = velocitiesY[CHILD_COUNT - 1 - i];
        } else {
            velocityX = pipeShardVelocitiesX[i];
            velocityY = velocitiesY[i];
        }
        child.velocity.x = velocityX;
        child.velocity.y = velocityY;
        child.velocity.z = 0;
        child.palette = Net::getRandomBelow(3);         // and nothing looks at it
        child.frame = Net::getRandomBelow(3) & 1;
    }
    targetVelocity.x = 0;
    targetVelocity.y = -0x7FFF;
    targetVelocity.z = 0;
    data[0] = 0;
    gravity = FX32(-0.25);
    life = 60;
}

void Effect::renderStar()
{
    OAM::drawSprite(starPictures[data[0]], position.x, position.y, OAM::NO_TRANSFORM, 0, 0, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void Effect::initStar()
{
    data[0] = 0;
    data[1] = 4;
    life = 2;
}

void Effect::updateShine()
{
    if (updateStep == 0) {
        updateStep++;
        data[0] = 0;
        life = 2;
    } else if (updateStep != -1) {
        if (Math::tick(life) != 0)
            return;
        data[0]++;
        if (data[0] <= data[1]) {
            life = 2;
            return;
        }
        data[0] = data[1];
        Effects::destroy(slot);
    }
}

void Effect::renderShine()
{
    OAM::drawSprite(shinePictures[data[0]], position.x, position.y, OAM::NO_TRANSFORM, 0, 0, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void Effect::initShine()
{
    data[0] = 0;
    data[1] = 5;
    life = 2;
}

void Effect::updateFireballTrail()
{
    if (anim.update())
        Effects::destroy(slot);
}

void Effect::renderFireballTrail()
{
    s16 pivot[2] = { 0, 0 };
    Vec2 scale(FX32(1), FX32(1));
    anim.drawSprite(position.x, position.y + FX32(4), (OAM::Flags)(u8)type, 0, 3, &scale, 0, pivot, OAM::SETTINGS_NONE);
}

void Effect::initFireballTrail()
{
    anim.init(Fireball::animations, Fireball::ANIMATION_TRAIL, OAM::Anim::ONCE, FX32(1), 0);
}

void Effect::updateDroppedStar()
{
    if (updateStep == 0) {
        s32 distanceX;
        s32 distanceY;
        Player* closest = StageActor::getClosestPlayerFunction(position.x >> 12, position.y >> 12, &distanceX, &distanceY);
        updateStep++;
        data[0] = 0;
        velocity.x = droppedStarVelocitiesX[closest->direction ^ 1];
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = FX32(4);
        targetVelocity.y = FX32(-8);
        targetVelocity.z = 0;
        gravity = FX32(-0.1875);
    } else if (updateStep != -1) {
        applyGravity();
        applyVelocity();
        data[0]++;
        if (-(Stage::cameraY[Game::localPlayerID] + position.y) >= SCREEN_HEIGHT)
            Effects::destroy(slot);
    }
}

void Effect::updateFallingStar()
{
    fx32 top = -Stage::cameraY[Game::localPlayerID];
    fx32 left = Stage::cameraX[Game::localPlayerID];
    if (updateStep == 0) {
        updateStep++;
        data[0] = 0;
        velocity.x = FX32(1.5);
        velocity.y = 0;
        velocity.z = 0;
        targetVelocity.x = FX32(4);
        targetVelocity.y = FX32(-8);
        targetVelocity.z = 0;
        gravity = FX32(0.1875);
        relativeX = position.x;
        relativeY = position.y;
        position.x = left + relativeX;
        position.y = top - relativeY;
    } else if (updateStep != -1) {
        applyGravity();
        relativeX += velocity.x;
        relativeY += velocity.y;
        data[0]++;
        position.x = left + relativeX;
        position.y = top - relativeY;
        if (relativeY >= SCREEN_HEIGHT)
            Effects::destroy(slot);
    }
}

void Effect::updateStarCollect()
{
    if (updateStep == 0) {
        updateStep++;
        s32 stars = Game::getPlayerDisplayedStars(playerID) + 1;
        Game::setPlayerDisplayedStars(playerID, MATH_MIN(stars, 8));
    } else if (updateStep != -1) {
        s32 stars = Game::getPlayerDisplayedStars(playerID);
        fx32 left = Stage::cameraX[Game::localPlayerID];
        fx32 top = -Stage::cameraY[Game::localPlayerID];
        Vec3 target(starPlaces[stars - 1], FX32(32), 0);
        Vec3 place(position.x - left, top - position.y, 0);
        if (Math::lerp(place, target, FX32(8))) {
            if (Game::getPlayerCollectedStars(playerID) < stars)
                Game::setPlayerCollectedStars(playerID, stars);
            SND::playSFX(SFX_STAR_COLLECTED, &position);
            Effects::destroy(slot);
            return;
        }
        position.x = place.x + left;
        position.y = top - place.y;
        data[0]++;
    }
}

void Effect::updateDisplayStar()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.y = FX32(2.5);
        life = 40;
        data[0] = 0;
    } else if (updateStep != -1) {
        velocity.y -= FX32(0.0625);
        if (velocity.y < 0)
            velocity.y = 0;
        if (life == 0) {
            switchUpdate(&Effect::updateStarCollect);
            return;
        }
        life--;
        applyVelocity();
        data[0]++;
    }
}

void Effect::renderCard()
{
    OAM::drawSprite(cardPicture, position.x, position.y, (OAM::Flags)(OAM::NO_TRANSFORM | OAM::BEHIND), 0, 1, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void Effect::initCard()
{
}

void Effect::updateGlitter()
{
    if (updateStep == 0) {
        updateStep++;
        life = 0;
    } else if (updateStep != -1) {
        life++;
        if (life >= glitterDurations[data[GLITTER_KIND]]) {
            life = 0;
            data[GLITTER_FRAME]++;
            if (data[GLITTER_FRAME] >= glitterFrameCounts[data[GLITTER_KIND]]) {
                Effects::destroy(slot);
                return;
            }
        }
        u8 firstFrame = data[GLITTER_KIND] * GLITTER_FRAMES_MAX;
        data[GLITTER_PICTURE] = glitterFrames[firstFrame + data[GLITTER_FRAME]];
    }
}

void Effect::renderGlitter()
{
    OAM::drawSprite(glitterPictures[data[GLITTER_PICTURE]], position.x, position.y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void Effect::initGlitter()
{
    data[GLITTER_FRAME] = 0;
    data[GLITTER_PICTURE] = 0;
    data[GLITTER_KIND] = id - Effects::EFFECT_GLITTER;
    data[3] = 0;
}

void Effect::updateRedNumber()
{
    if (updateStep == 0) {
        updateStep++;
        velocity.y = FX32(3);
        targetVelocity.y = FX32(-4);
        gravity = FX32(-0.1875);
        scale.x = FX32(1);
        scale.y = FX32(1);
        data[NUMBER_STEP] = 0;
        data[NUMBER_SHRINKS] = false;
        data[NUMBER_PULSES] = 0;
        data[NUMBER_COLOR] = 0;
        ticker = 5;
        palette = 0;
        return;
    }
    if (updateStep == -1)
        return;
    if (data[NUMBER_STEP] == 0) {
        applyGravity();
        applyVelocity();
        if (velocity.y <= FX32(-1.5)) {
            life = 8;
            data[NUMBER_STEP] = 1;
        }
    } else if (data[NUMBER_STEP] == 1) {
        if (life != 0)
            life--;
        if (life == 0) {
            if (type == LAST_RED_COIN)
                data[NUMBER_STEP] = 2;
            else
                Effects::destroy(slot);
        }
    }

    if (type != LAST_RED_COIN)
        return;
    if (!data[NUMBER_SHRINKS]) {
        scale.x += FX32(0.03125);
        if (scale.x >= FX32(1.5)) {
            scale.x = FX32(1.5);
            data[NUMBER_SHRINKS] = true;
        }
    } else {
        scale.x -= FX32(0.03125);
        if (scale.x <= FX32(1)) {
            scale.x = FX32(1);
            data[NUMBER_SHRINKS] = false;
            data[NUMBER_PULSES]++;
            if (data[NUMBER_PULSES] >= 4)
                Effects::destroy(slot);
        }
    }
    scale.y = scale.x;
    if (ticker != 0)
        ticker--;
    if (ticker == 0) {
        ticker = 5;
        data[NUMBER_COLOR]++;
        if (data[NUMBER_COLOR] >= 4)
            data[NUMBER_COLOR] = 0;
        palette = redNumberPalettes[data[NUMBER_COLOR]];
    }
}

void Effect::renderRedNumber()
{
    Vec2 size(scale.x, scale.y);
    OAM::drawSprite(redNumberPictures[type], position.x, position.y + FX32(8), OAM::FLAGS_NONE, palette, 3, &size, 0, NULL,
                    OAM::SETTINGS_NONE);
}

void Effect::initRedNumber()
{
}

void Effect::updatePoints()
{
    if (data[0] != Game::getPlayer(playerID)->viewID) {
        Effects::destroy(slot);
        return;
    }
    if (updateStep == 0) {
        updateStep++;
        life = 40;
    } else if (updateStep != -1) {
        velocity.y += FX32(0.0625);
        if (velocity.y > FX32(0.75))
            velocity.y = FX32(0.75);
        applyVelocity();
        fx32 top = -Stage::cameraY[playerID] - (id == Effects::EFFECT_ONE_UP ? FX32(8) : FX32(3));
        if (position.y > top)
            position.y = top;
        if (life != 0)
            life--;
        else
            Effects::destroy(slot);
    }
}

void Effect::renderPoints()
{
    OAM::drawSprite(pointsPictures[id], position.x, position.y, (OAM::Flags)(OAM::NO_TRANSFORM | OAM::BEHIND), 0, 1, NULL, 0,
                    NULL, OAM::SETTINGS_NONE);
}

void Effect::initPoints()
{
    data[0] = Game::getPlayer(playerID)->viewID;
}

void Effect::applyGravity()
{
    velocity.y += gravity;
    if (velocity.y < targetVelocity.y)
        velocity.y = targetVelocity.y;
}

void Effect::applyVelocity(const Vec3& velocity)
{
    VEC_Add(&position, &velocity, &position);
}

void Effect::applyVelocity()
{
    VEC_Add(&position, &velocity, &position);
}

void Effect::update()
{
    if (isSet(updateFunction))
        (this->*updateFunction)();
}

void Effect::render()
{
    if (isSet(renderFunction))
        (this->*renderFunction)();
}

void Effect::disable()
{
    active = false;
}

void Effect::switchUpdate(StateFunction function)
{
    if (updateFunction == function)
        return;
    if (isSet(updateFunction)) {
        updateStep = -1;
        (this->*updateFunction)();
    }
    updateFunction = function;
    updateStep = 0;
    (this->*updateFunction)();
}

void Effect::create(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type)
{
    struct Functions {
        StateFunction init;
        StateFunction render;
        StateFunction update;
    };
    static Functions functions[Effects::EFFECT_COUNT] = {
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initPoints, &Effect::renderPoints, &Effect::updatePoints },
        { &Effect::initGlitter, &Effect::renderGlitter, &Effect::updateGlitter },
        { &Effect::initGlitter, &Effect::renderGlitter, &Effect::updateGlitter },
        { &Effect::initGlitter, &Effect::renderGlitter, &Effect::updateGlitter },
        { &Effect::initGlitter, &Effect::renderGlitter, &Effect::updateGlitter },
        { &Effect::initGlitter, &Effect::renderGlitter, &Effect::updateGlitter },
        { &Effect::initCard, &Effect::renderCard, &Effect::updateDisplayStar },
        { &Effect::initCard, &Effect::renderCard, &Effect::updateFallingStar },
        { &Effect::initCard, &Effect::renderCard, &Effect::updateDroppedStar },
        { &Effect::initFireballTrail, &Effect::renderFireballTrail, &Effect::updateFireballTrail },
        { &Effect::initShine, &Effect::renderShine, &Effect::updateShine },
        { &Effect::initStar, &Effect::renderStar, &Effect::updateShine },
        { &Effect::initPipeShards, &Effect::renderPipeShards, &Effect::updatePipeShards },
        { &Effect::initBricks, &Effect::renderBricks, &Effect::updateBricks },
        { &Effect::initVolcanoDebris, &Effect::renderVolcanoDebris, &Effect::updateVolcanoDebris },
        { &Effect::initRedNumber, &Effect::renderRedNumber, &Effect::updateRedNumber }
    };
    active = true;
    this->id = id;
    this->position = position;
    this->settingA = settingA;
    this->settingB = settingB;
    this->playerID = playerID;
    this->type = type;
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    updateFunction = NULL;
    renderFunction = functions[this->id].render;
    (this->*functions[this->id].init)();
    switchUpdate(functions[this->id].update);
}

ChildEffect::~ChildEffect()
{
}

Effect::~Effect()
{
}

Effect::Effect()
{
    slot = 0;
    active = false;
    id = 0;
    renderFunction = NULL;
    updateFunction = NULL;
}

ChildEffect::ChildEffect()
{
}
