// ov129
#include "Minigame/Games/VersusSnowballSlalom.hpp"
#include "Game/Game.hpp"
#include "Math/Math.hpp"
#include "Math/Matrix.hpp"
#include "Minigame/Sound.hpp"
#include "System/Touch.hpp"

// The players' balls in Snowball Slalom. One rolls as in the game for one player, but grows only half as fast from a radius of
// 16 pixels on.
namespace Minigame {

#define FILE_SNOWMAN_HEAD 0xDF05

#define LOWER_SCREEN_Y 272
#define VIEW_HEIGHT (LOWER_SCREEN_Y + 192)

#define SMALLEST_RADIUS FX32(4)
#define LARGE_RADIUS FX32(16)
#define LARGEST_RADIUS FX32(38)
#define GROWTH_DISTANCE 128                     // the radius grows by a pixel on so many, a large one on twice as many
#define FIRST_MAX_SPEED 8                       // of the player in front; pixels in a frame, each place more gives one more
#define CRASH_SPEED FX32(0.5)                   // from here on the ball can be heard and loses snow
#define ROLL_SPEED 0x10                         // a slower ball doesn't turn
#define SOUND_DISTANCE FX32(48)

static ModelFile snowmanHeadFile(FILE_SNOWMAN_HEAD);        // of all balls

// Whether a point of a block with an edge is in the wall, or whatever is there. x, y: from the block's top left corner.
static inline bool isBehindEdge(s32 block, s32 x, s32 y)
{
    switch (block) {
    case VersusSnowballSlalom::LEFT_EDGE:
        return x < 8;
    case VersusSnowballSlalom::LEFT_EDGE_IN_1:
        return x + y < 24;
    case VersusSnowballSlalom::LEFT_EDGE_IN_2:
        return x + y < 8;
    case VersusSnowballSlalom::LEFT_EDGE_OUT_1:
        return x - y < 8;
    case VersusSnowballSlalom::LEFT_EDGE_OUT_2:
        return x - y < -8;
    case VersusSnowballSlalom::RIGHT_EDGE:
        return x >= 8;
    case VersusSnowballSlalom::RIGHT_EDGE_IN_1:
        return x - y >= 8;
    case VersusSnowballSlalom::RIGHT_EDGE_IN_2:
        return x - y >= -8;
    case VersusSnowballSlalom::RIGHT_EDGE_OUT_1:
        return x + y >= 24;
    case VersusSnowballSlalom::RIGHT_EDGE_OUT_2:
        return x + y >= 8;
    default:
        return false;
    }
}

bool VersusSnowballSlalom::Snowball::isHole(const Vec2& point)
{
    if (point.x < 0 || point.x >= FX32(COURSE_WIDTH * BLOCK_SIZE))
        return true;
    if (point.y < 0 || point.y >= game->length * FX32(BLOCK_SIZE)
        || point.y >= game->scroll[player].y + FX32(VIEW_HEIGHT))
        return false;

    s32 x = point.x >> 12;
    s32 y = point.y >> 12;
    s32 block = game->blocks[x / BLOCK_SIZE][y / BLOCK_SIZE];
    switch (block) {
    case HOLE:
        return true;
    case GOAL_LINE_LEFT_HOLE_EDGE:
        block = LEFT_HOLE_EDGE;
        break;
    case GOAL_LINE_RIGHT_HOLE_EDGE:
        block = RIGHT_HOLE_EDGE;
        break;
    }
    return isBehindEdge(block - LEFT_HOLE_EDGE + LEFT_EDGE, x % BLOCK_SIZE, y % BLOCK_SIZE);
}

bool VersusSnowballSlalom::Snowball::hitsObstacle(const Vec2& point)
{
    for (s32 i = 0; i < MAX_OBSTACLES; i++) {
        if (game->obstacleActive[i] != true || game->snowmanBroken[i])
            continue;
        const Vec2& obstacle = game->obstacles[i];
        if (point.x >= obstacle.x + FX32(16) || point.x < obstacle.x - FX32(16)
            || point.y >= obstacle.y + FX32(8) || point.y < obstacle.y - FX32(8))
            continue;
        fx32 x = obstacle.x - point.x;
        fx32 y = obstacle.y - point.y;
        if (FX_Mul(x, x) + FX_Mul(y, y) / 4 <= FX32(16 * 16)) {
            game->obstacleHit[i] = true;
            if (game->obstacleKinds[i] == PENGUIN) {
                hitPenguin = true;
                penguinPosition.x = game->obstacles[i].x;
                penguinPosition.y = game->obstacles[i].y;
            } else if (game->obstacleKinds[i] == SNOWMAN) {
                game->snowmanBroken[i] = true;
                game->snowmen[i].playing = true;
            }
            return true;
        }
    }
    return false;
}

bool VersusSnowballSlalom::Snowball::isWall(const Vec2& point)
{
    if (point.y < 0 || point.y >= game->length * FX32(BLOCK_SIZE)
        || point.y >= game->scroll[player].y + FX32(VIEW_HEIGHT))
        return true;
    if (point.x < 0 || point.x >= FX32(COURSE_WIDTH * BLOCK_SIZE))
        return true;

    s32 x = point.x >> 12;
    s32 y = point.y >> 12;
    s32 block = game->blocks[x / BLOCK_SIZE][y / BLOCK_SIZE];
    switch (block) {
    case WALL:
        return true;
    case GOAL_LINE_LEFT_EDGE:
        block = LEFT_EDGE;
        break;
    case GOAL_LINE_RIGHT_EDGE:
        block = RIGHT_EDGE;
        break;
    }
    return isBehindEdge(block, x % BLOCK_SIZE, y % BLOCK_SIZE);
}

inline void VersusSnowballSlalom::Snowball::setSpeed(fx32 speed)
{
    if (velocity.normalizeSafe())
        velocity *= speed;
}

void VersusSnowballSlalom::Snowball::speedUp()
{
    if (velocity.x == 0 && velocity.y == 0)
        return;
    fx32 speed = velocity.length() + FX32(0.0625);
    if (speed >= FX32(FIRST_MAX_SPEED))
        speed = FX32(FIRST_MAX_SPEED);
    setSpeed(speed);
}

void VersusSnowballSlalom::Snowball::slowDown()
{
    if (velocity.x == 0 && velocity.y == 0)
        return;
    fx32 speed = velocity.length();
    if (position.y < FX32(192))
        speed -= 0x80;
    if (speed < 0) {
        velocity.x = 0;
        velocity.y = 0;
        return;
    }
    setSpeed(speed);
}

void VersusSnowballSlalom::Snowball::loseSnow(fx32 amount, const Vec2& place)
{
    radius -= amount;
    if (radius < SMALLEST_RADIUS)
        radius = SMALLEST_RADIUS;
    if (amount < CRASH_SPEED)
        return;
    game->throwSnow(place.x, place.y, radius);
    if (game->state == RACE) {
        if (player == Net::localAid)
            Sound::playSFXAt(Sound::SFX_MGM_SB_CRASH, place.x);
        else
            game->playDistantSFX(Sound::SFX_VS_SB_CRASH_RV, place);
    }
}

// Away from whatever the rim has touched.
inline void VersusSnowballSlalom::Snowball::bounce()
{
    Vec2 normal(0, 0);
    for (s32 i = 0; i < RIM_POINTS; i++) {
        if (touched[i] == true) {
            Vec2 direction(0, FX32(1));
            direction.applyRot(i * 0x10000 / RIM_POINTS);
            normal.x -= direction.x;
            normal.y -= direction.y;
        }
    }
    if (normal.x == 0 && normal.y == 0)
        return;

    normal.normalizeSafe();
    fx32 speed = FX_Mul(velocity.x, normal.x) + FX_Mul(velocity.y, normal.y);
    if (hitObstacle == true) {
        fx32 change = FX_Mul(speed, FX32(1.5));
        velocity.x -= FX_Mul(change, normal.x);
        velocity.y -= FX_Mul(change, normal.y);
        fx32 factor = FX_Sin(Math::atan2(velocity.y, velocity.x));      // < 0 on the way up: then most of it is gone
        velocity.x = velocity.x / 8 + FX_Mul(velocity.x, factor) / 4;
        velocity.y = velocity.y / 8 + FX_Mul(velocity.y, factor) / 4;
    } else {
        fx32 change = FX_Mul(speed, FX32(1.125));
        velocity.x -= FX_Mul(change, normal.x);
        velocity.y -= FX_Mul(change, normal.y);
    }
}

void VersusSnowballSlalom::Snowball::collide()
{
    bool hitWall = false;
    for (s32 i = 0; i < RIM_POINTS; i++) {
        blocked[i] = false;
        touched[i] = false;
        overHole[i] = false;
    }
    hitObstacle = false;
    bool aboveHole = isHole(position);

    // Moves it back bit by bit until nothing is in the way.
    Vec2 hit;
    for (s32 tries = 0; tries <= 32; tries++) {
        bool anyBlocked = false;
        s16 angle = 0;
        for (s32 i = 0; i < RIM_POINTS; i++) {
            blocked[i] = false;
            Vec2 rim(0, radius);
            rim.applyRot(angle);
            rim.x += position.x;
            rim.y += position.y;
            if (isWall(rim)) {
                blocked[i] = true;
                touched[i] = true;
                anyBlocked = true;
                if (velocity.length() >= CRASH_SPEED)
                    hitWall = true;
                hit.x = rim.x;
                hit.y = rim.y;
            } else if (hitsObstacle(rim)) {
                blocked[i] = true;
                touched[i] = true;
                hitObstacle = true;
                anyBlocked = true;
                hit.x = rim.x;
                hit.y = rim.y;
            }
            overHole[i] = isHole(rim);
            angle += 0x10000 / RIM_POINTS;
        }

        Vec2 push(0, 0);
        angle = 0;
        if (anyBlocked) {
            for (s32 i = 0; i < RIM_POINTS; i++) {
                if (blocked[i] == true) {
                    Vec2 direction(0, CRASH_SPEED);
                    direction.applyRot(angle);
                    push.x += direction.x;
                    push.y += direction.y;
                }
                angle += 0x10000 / RIM_POINTS;
            }
            push.normalizeSafe();
            if (velocity.length() < CRASH_SPEED)
                push *= velocity.length();
            else
                push *= CRASH_SPEED;
            position.x -= push.x;
            position.y -= push.y;
        } else if (aboveHole == true) {
            bool allOverHole = true;
            for (s32 i = 0; i < RIM_POINTS; i++) {
                if (overHole[i] != true)
                    allOverHole = false;
                if (overHole[i] == true) {
                    Vec2 direction(0, FX32(1));
                    direction.applyRot(angle);
                    push.x += direction.x;
                    push.y += direction.y;
                }
                angle += 0x10000 / RIM_POINTS;
            }
            push.normalizeSafe();
            velocity.x += push.x;
            velocity.y += push.y;
            if (allOverHole == true)
                fellIntoHole = true;
        }
        if (!anyBlocked)
            break;
    }

    if (hitObstacle == true)
        loseSnow(velocity.length(), hit);
    else if (hitWall == true && game->state == RACE) {
        if (player == Net::localAid)
            Sound::playSFXAt(Sound::SFX_MGM_SB_COL, hit.x);
        else
            game->playDistantSFX(Sound::SFX_VS_SB_COL_RV, hit);
    }
    hitPenguin = false;
    bounce();
}

void VersusSnowballSlalom::Snowball::updateMatrix()
{
    Vec3 place(position.x - FX32(128), game->getScroll().y - position.y + FX32(LOWER_SCREEN_Y), 0);
    MTX::setTranslation(Game::modelMatrix, place.x, place.y, place.z);
    MTX::rotateZ(Game::modelMatrix, rotation.z);
    MTX::rotateX(Game::modelMatrix, rotation.x);
    MTX::rotateY(Game::modelMatrix, rotation.y);
    model.matrix = Game::modelMatrix;
}

void VersusSnowballSlalom::Snowball::roll()
{
    if (velocity.length() < ROLL_SPEED)
        return;
    rotation.x += velocity.length() * 10000 / radius;
    s16 direction = Math::atan2(velocity.x, velocity.y);
    Math::stepFx<s16>(rotation.z, direction, velocity.length() / 16);
}

// The further behind, the faster it can get; it takes its time to change.
inline void VersusSnowballSlalom::Snowball::updateMaxSpeed()
{
    fx32 speed = FX32(game->getRank(player) + FIRST_MAX_SPEED);
    if (speed < maxSpeed) {
        maxSpeed -= 0x80;
        if (maxSpeed < speed)
            maxSpeed = speed;
    } else {
        maxSpeed += 0x80;
        if (maxSpeed > speed)
            maxSpeed = speed;
    }
}

// The stylus pushes the ball, and four times as much to the sides of where it rolls.
inline void VersusSnowballSlalom::Snowball::push()
{
    const Touch::State& touch = Touch::consoles[player];
    if (Touch::isPressed(touch)) {
        stylus.x = touch.x;
        stylus.y = touch.y;
    } else if (touch.down) {
        Vec2 push(FX32(touch.x - stylus.x) / 296, FX32(touch.y - stylus.y) / 296);
        push *= FX32(game->getRank(player) + FIRST_MAX_SPEED) / FIRST_MAX_SPEED;
        stylus.x = touch.x;
        stylus.y = touch.y;
        if (push.length() >= FX32(0.25)) {              // it can't be that fast
            push.x = 0;
            push.y = 0;
        }
        s16 direction = Math::atan2(velocity.y, velocity.x);
        push.applyRot(-direction);
        push.y *= 4;
        push.applyRot(direction);

        // It can brake the ball, but not push it back down.
        if (!arrived) {
            if (velocity.y >= 0 && push.y > 0)
                push.y = 0;
            if (push.y > 0 && push.y >= -velocity.y) {
                velocity.y = 0;
                push.y = 0;
            }
        }
        velocity.x += push.x;
        velocity.y += push.y;
    }
}

static inline fx32 getGrowth(fx32 radius, fx32 distance)
{
    return distance / (radius >= LARGE_RADIUS ? GROWTH_DISTANCE * 2 : GROWTH_DISTANCE);
}

inline void VersusSnowballSlalom::Snowball::grow()
{
    if (position.y >= lastPosition.y)
        rolledBack += position.y - lastPosition.y;
    else if (rolledBack > 0) {
        rolledBack += position.y - lastPosition.y;
        if (rolledBack < 0) {
            radius += getGrowth(radius, -rolledBack);
            rolledBack = 0;
        }
    } else
        radius += getGrowth(radius, lastPosition.y - position.y);
    if (radius >= LARGEST_RADIUS)
        radius = LARGEST_RADIUS;
}

inline void VersusSnowballSlalom::Snowball::playRollSound()
{
    if (position.sub(soundPosition).length() < SOUND_DISTANCE)
        return;
    soundPosition.x = position.x;
    soundPosition.y = position.y;
    if (player == Net::localAid) {
        if (radius < FX32(16))
            Sound::playSFXAt(Sound::SFX_MGM_SB_SMALL, position.x);
        else if (radius < FX32(32))
            Sound::playSFXAt(Sound::SFX_MGM_SB_MEDIUM, position.x);
        else
            Sound::playSFXAt(Sound::SFX_MGM_SB_LARGE, position.x);
    } else {
        if (radius < FX32(16))
            game->playDistantSFX(Sound::SFX_VS_SB_SMALL_RV, position);
        else if (radius < FX32(32))
            game->playDistantSFX(Sound::SFX_VS_SB_MEDIUM_RV, position);
        else
            game->playDistantSFX(Sound::SFX_VS_SB_LARGE_RV, position);
    }
}

void VersusSnowballSlalom::Snowball::steer()
{
    updateMaxSpeed();
    push();
    if ((velocity.x != 0 || velocity.y != 0) && velocity.length() >= maxSpeed)
        setSpeed(maxSpeed);
    collide();
    position.x += velocity.x;
    position.y += velocity.y;
    grow();
    playRollSound();
}

void VersusSnowballSlalom::Snowball::saveLast()
{
    lastRotation.x = rotation.x;
    lastRotation.y = rotation.y;
    lastRotation.z = rotation.z;
    lastPosition.x = position.x;
    lastPosition.y = position.y;
}

void VersusSnowballSlalom::Snowball::draw()
{
    VecFx32 scale;
    scale.x = radius / 2 + radius * 4;
    scale.y = scale.x;
    scale.z = scale.x;
    if (radius > 0)
        model.draw(&scale);
}

void VersusSnowballSlalom::Snowball::reset()
{
    position.x = FX32(player * 32 + 80);
    position.y = FX32(game->startY);
    soundPosition.x = position.x;
    soundPosition.y = position.y;
    lastPosition.x = position.x;
    lastPosition.y = position.y;
    start.x = lastPosition.x;
    start.y = lastPosition.y;
    velocity.x = 0;
    velocity.y = 0;
    maxSpeed = FX32(FIRST_MAX_SPEED);
    radius = SMALLEST_RADIUS;
    rotation.x = 0;
    rotation.y = 0;
    rotation.z = 0;
    lastRotation.x = 0;
    lastRotation.y = 0;
    lastRotation.z = 0;
    for (s32 i = 0; i < RIM_POINTS; i++) {
        blocked[i] = false;
        touched[i] = false;
        overHole[i] = false;
    }
    hitObstacle = false;
    fellIntoHole = false;
    hitPenguin = false;
    rolledBack = 0;
    arrived = false;
    bumpTimer = 0;
}

bool VersusSnowballSlalom::Snowball::create()
{
    return model.create(snowmanHeadFile.load(), 0, 0);
}

VersusSnowballSlalom::Snowball::~Snowball()
{
    snowmanHeadFile.release();
}

VersusSnowballSlalom::Snowball::Snowball(VersusSnowballSlalom* game_, s32 player_)
    : game(game_), player(player_), unk17B(true)
{
}

}
