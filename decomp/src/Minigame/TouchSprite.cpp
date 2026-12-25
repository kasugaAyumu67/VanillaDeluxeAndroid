// ov130
#include "Minigame/TouchSprite.hpp"
#include "Game/VBlank.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define PRESS_FRAMES 10

void SlidingSprite::slideTo(const Vec2& target, fx32 speed)
{
    if (motion == SMOOTH && target == this->target)
        return;
    if (x == target.x >> 12 && y == target.y >> 12)
        return;
    position.x = x << 12;
    position.y = y << 12;
    this->target.x = target.x;
    this->target.y = target.y;
    this->speed = speed;
    motion = SMOOTH;
}

void SlidingSprite::slideLinearlyTo(Vec2 target, fx32 speed)
{
    if (x == target.x >> 12 && y == target.y >> 12)
        return;
    position.x = x << 12;
    position.y = y << 12;
    this->target.x = target.x;
    this->target.y = target.y;
    this->speed = speed;
    motion = LINEAR;
}

bool SlidingSprite::isTouched(s32 console)
{
    if (motion != STILL)
        return false;
    return TouchSprite::isTouched(console);
}

void SlidingSprite::update()
{
    if (motion != STILL) {
        if (motion == SMOOTH)
            Math::lerp(position, target, FX32(0.25), speed, FX32(0.5));
        else
            Math::lerp(position, target, speed);
        x = position.x >> 12;
        y = position.y >> 12;
        if (x == (s16)(target.x >> 12) && y == (s16)(target.y >> 12))
            motion = STILL;
    }
    TouchSprite::update();
}

void SlidingSprite::setup(s32 trigger, s16 x, s16 y, s16 halfWidth, s16 halfHeight)
{
    TouchSprite::setup(trigger, x, y, halfWidth, halfHeight);
    motion = STILL;
}

SlidingSprite::~SlidingSprite()
{
}

SlidingSprite::SlidingSprite()
{
}

void TouchSprite::togglePressed()
{
    pressed = !pressed;
    pressTimer = pressFrames;
}

void TouchSprite::press()
{
    if (!pressed)
        pressed = true;
    else
        togglePressed();
}

bool TouchSprite::isTouched(s32 console)
{
    if (!enabled || pressTimer != 0)
        return false;
    if (console < 0)
        console = Net::localAid;
    const Touch::State& stylus = Touch::consoles[console];
    bool triggered = false;
    bool inside = false;
    if (stylus.down) {
        s32 distanceX = stylus.x - x;
        s32 distanceY = stylus.y - y;
        if (distanceX >= -halfWidth && distanceX <= halfWidth && distanceY >= -halfHeight && distanceY <= halfHeight)
            inside = true;
    }
    if (inside) {
        if ((trigger == ON_TOUCH && stylus.changed) || (trigger == ON_ENTER && !touched))
            triggered = true;
    }
    touched = inside;
    return triggered;
}

void TouchSprite::draw()
{
}

void TouchSprite::update()
{
    if (pressTimer <= 0)
        return;
    pressTimer -= Game::vblanksPerFrame;
    if (pressTimer <= 0)
        pressed = !pressed;
}

void TouchSprite::setup(s32 trigger, s16 x, s16 y, s16 halfWidth, s16 halfHeight)
{
    this->trigger = trigger;
    this->x = x;
    this->y = y;
    this->halfWidth = halfWidth;
    this->halfHeight = halfHeight;
    pressTimer = 0;
    pressed = false;
    touched = false;
    if (this->trigger >= ON_TOUCH)
        enabled = true;
    pressFrames = PRESS_FRAMES;
}

TouchSprite::~TouchSprite()
{
}

TouchSprite::TouchSprite()
{
}

}
