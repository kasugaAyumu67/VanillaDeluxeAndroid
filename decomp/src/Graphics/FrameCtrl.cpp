#include "Graphics/FrameCtrl.hpp"

bool FrameCtrl::passing(s16 targetFrame) const
{
    fx32 length = this->length();
    fx32 now = currentFrame;
    fx32 next = now + speed;
    fx32 target = targetFrame << 12;
    if (looping()) {
        if (next < 0) {
            next = (next + length) % length;
            return (target >= 0 && target < now) || (target >= next && target < length);
        }
        if (next >= length) {
            next %= length;
            return (target >= now && target < length) || target < next;
        }
    } else {
        if (next < 0)
            next = 0;
        if (next >= length)
            next = length - 1;
    }
    if (now <= next)
        return target >= now && target < next;
    return target >= next && target < now;
}

bool FrameCtrl::finished() const
{
    if (speed < 0)
        return currentFrame <= 0;
    return currentFrame >= length() - 1;
}

void FrameCtrl::setAnimationType(Type type)
{
    settings = (settings & LENGTH_MASK) | type;
}

u16 FrameCtrl::getFrameCount() const
{
    return length() >> 12;
}

void FrameCtrl::init(u16 frames, Type type, fx32 speed, u16 startFrame)
{
    settings = type | frames << 12;
    currentFrame = startFrame << 12;
    this->speed = speed;
}

void FrameCtrl::update()
{
    if (looping()) {
        currentFrame = (currentFrame + speed + length()) % length();
        return;
    }
    currentFrame += speed;
    if (currentFrame < 0)
        currentFrame = 0;
    else if (currentFrame >= length())
        currentFrame = length() - 1;
}
