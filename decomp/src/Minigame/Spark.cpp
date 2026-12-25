// ov127
#include "Minigame/Spark.hpp"
#include "Graphics/SpriteList.hpp"
#include "Math/Math.hpp"
#include "Minigame/Multiplayer.hpp"
#include "Minigame/OnePlayerGame.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

Spark sparks[MAX_SPARKS];

const GXOamAttr pointPicture[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 688, 14) };
const GXOamAttr tinyStarPicture[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 656, 14) };
const GXOamAttr smallStarPicture[] = { LAST_SPRITE(-4, -4, SPRITE_8X8, 661, 14) };
const GXOamAttr starPicture[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 657, 14) };
const GXOamAttr largeStarPicture[] = { LAST_SPRITE(-8, -8, SPRITE_16X16, 659, 14) };

const GXOamAttr* const starPictures[] = {
    pointPicture, tinyStarPicture, smallStarPicture, starPicture, largeStarPicture
};

const Spark::Function sparkUpdateFunctions[] = { &Spark::updateStar, &Spark::updatePrize };
const Spark::Function sparkDrawFunctions[] = { &Spark::drawStar, &Spark::drawPrize };

void drawSparks()
{
    for (s32 i = 0; i < MAX_SPARKS; i++) {
        if (sparks[i].timer != 0)
            sparks[i].draw();
    }
}

void updateSparks()
{
    for (s32 i = 0; i < MAX_SPARKS; i++) {
        if (sparks[i].timer != 0)
            sparks[i].update();
    }
}

Spark::Spark()
{
}

Spark::~Spark()
{
}

void Spark::drawPrize()
{
    s32 x = position.x >> 12;
    s32 y = position.y >> 12;
    const GXOamAttr* picture = getPlayMode() == PLAY_MULTIPLAYER ? VersusGame::pictures[VersusGame::COIN]
                                                                 : OnePlayerGame::pictures[OnePlayerGame::COIN];
    drawSpriteOn(picture, x, y, ON_BOTH, -1);
}

void Spark::drawStar()
{
    static const GXOamAttr* const pictures[16] = {
        starPictures[0], starPictures[0], starPictures[0], starPictures[0],
        starPictures[0], starPictures[4], starPictures[4], starPictures[3],
        starPictures[2], starPictures[1], starPictures[2], starPictures[2],
        starPictures[3], starPictures[4], starPictures[4], starPictures[0]
    };
    drawSpriteOn(pictures[timer & 15], position.x >> 12, position.y >> 12, ON_BOTH, -1);
}

void Spark::draw()
{
    (this->*sparkDrawFunctions[kind])();
}

void Spark::updatePrize()
{
    if (Math::step<s16>(timer, 0, 1) && onArrival != NULL)
        onArrival();
    fx32 left = FX_Div(FX32(timer), FX32(duration));
    fx32 done = FX_Div(FX32(duration - timer), FX32(duration));
    const Vec2& start = velocity;
    const Vec2& target = acceleration;
    position.x = FX_Mul(start.x, left) + FX_Mul(target.x, done);
    position.y = target.y + FX_Mul(FX_Mul(left, left), start.y - target.y);
}

void Spark::updateStar()
{
    Math::step<s16>(timer, 0, 1);
    velocity *= FX32(255.5 / 256);
    velocity.x += acceleration.x;
    velocity.y += acceleration.y;
    position.x += velocity.x;
    position.y += velocity.y;
}

void Spark::update()
{
    (this->*sparkUpdateFunctions[kind])();
}

void Spark::setup(s32 kind, s16 duration, const Vec2* position, const Vec2* velocity, const Vec2* acceleration,
                  ArrivalFunction onArrival)
{
    this->kind = kind;
    timer = duration;
    this->duration = timer;
    this->position.x = position->x;
    this->position.y = position->y;
    if (velocity != NULL) {
        this->velocity.x = velocity->x;
        this->velocity.y = velocity->y;
    }
    if (acceleration != NULL) {
        this->acceleration.x = acceleration->x;
        this->acceleration.y = acceleration->y;
    }
    this->onArrival = onArrival;
}

void startSpark(s32 kind, s16 duration, const Vec2* position, const Vec2* velocity, const Vec2* acceleration,
                Spark::ArrivalFunction onArrival)
{
    if (position == NULL)
        return;
    for (s32 i = 0; i < MAX_SPARKS; i++) {
        if (sparks[i].timer == 0) {
            sparks[i].setup(kind, duration, position, velocity, acceleration, onArrival);
            return;
        }
    }
}

}
