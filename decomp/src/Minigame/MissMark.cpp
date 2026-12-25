// ov127
#include "Math/Math.hpp"
#include "Minigame/GamePictures.hpp"
#include "Minigame/MissMark.hpp"
#include "Minigame/ScreenPicture.hpp"

namespace Minigame {

#define RISE_TIME 90

namespace MissMarks {

static s32 missCount;
static const GXOamAttr* const* customPictures;
static MissMark marks[COUNT];

// From the last to the first: the newest one is behind the others.
void draw()
{
    for (s32 i = COUNT - 1; i >= 0; i--)
        marks[i].draw();
}

void update()
{
    for (s32 i = 0; i < COUNT; i++)
        marks[i].update();
}

void start(s32 misses, const GXOamAttr* const* pictures)
{
    for (s32 i = 0; i < COUNT; i++)
        marks[i].clear();
    missCount = misses;
    customPictures = pictures;
}

}

void MissMark::draw()
{
    if (!active)
        return;
    const GXOamAttr* picture = MissMarks::customPictures ? MissMarks::customPictures[number] : missedPictures[number];
    drawPictureOnLower(picture, (position.x + FX_Mul(swing, FX_Sin(angle))) >> 12, position.y >> 12, -1, -1);
}

void MissMark::update()
{
    if (!active)
        return;
    angle += 0x200;
    swing = FX_Mul(swing, swingFactor);
    velocity.y -= FX32(0.015625);
    Math::stepFx<fx32>(swingFactor, FX32(0.5), 0x10);
    if (Math::step<s16>(timer, 0, 1)) {
        if (number != MissMarks::COUNT - 1)
            active = 0;
        return;
    }
    position.x += velocity.x;
    position.y += velocity.y;
}

void MissMark::clear()
{
    active = 0;
}

void MissMarks::add(s32 x, s32 y)
{
    if (missCount >= COUNT)
        return;
    for (s32 i = 0; i < COUNT; i++) {
        MissMark& mark = marks[i];
        if (mark.active)
            continue;
        mark.number = missCount;
        mark.position.x = x << 12;
        if (mark.position.x < FX32(32))
            mark.position.x = FX32(32);
        else if (mark.position.x > FX32(224))
            mark.position.x = FX32(224);
        mark.position.y = y << 12;
        mark.velocity.x = 0;
        mark.velocity.y = FX32(-0.25);
        mark.active = 1;
        mark.angle = 0;
        mark.swingFactor = FX32(1);
        mark.swing = FX32(48);
        mark.timer = RISE_TIME;
        missCount++;
        return;
    }
}

}
