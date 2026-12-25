// ov129
#include "Minigame/PlayingCard.hpp"
#include "Math/Math.hpp"
#include "Minigame/ScreenPicture.hpp"
#include "Net/Net.hpp"
#include "System/Touch.hpp"

namespace Minigame {

#define NOBODY (-1)
#define BACK_PICTURE_COUNT 3            // the first ones: the back, and two of it turning
#define TOUCH_SIZE 16                   // to each side
#define FACE_UP FX32(BACK_PICTURE_COUNT + 1)

Vec2 PlayingCard::getPosition()
{
    return position;
}

void PlayingCard::onDrawn()
{
}

void PlayingCard::onDraw()
{
}

void PlayingCard::onUpdate()
{
}

void PlayingCard::onSetup()
{
}

void PlayingCard::show()
{
    for (s32 i = 0; i < 4; i++)
        visible[i] = true;
}

void PlayingCard::hide()
{
    for (s32 i = 0; i < 4; i++)
        visible[i] = false;
}

void PlayingCard::turnUp()
{
    for (s32 i = 0; i < 4; i++)
        faceUp[i] = true;
}

void PlayingCard::turnUpForOwner()
{
    faceUp[owner] = true;
}

void PlayingCard::turnDown()
{
    for (s32 i = 0; i < 4; i++)
        faceUp[i] = false;
}

bool PlayingCard::isTouched()
{
    if (owner == NOBODY || moveFrames > 0 || !Touch::consoles[owner].down)
        return false;
    s32 x = Touch::consoles[owner].x - (position.x >> 12);
    s32 y = Touch::consoles[owner].y - (position.y >> 12);
    return x >= -TOUCH_SIZE && x <= TOUCH_SIZE && y >= -TOUCH_SIZE && y <= TOUCH_SIZE;
}

void PlayingCard::draw()
{
    onDraw();
    if (visible[Net::localAid]) {
        Vec2 place = getPosition();
        s32 x = place.x >> 12;
        s32 y = place.y >> 12;
        s32 picture;
        fx32 turned = this->turned[Net::localAid];
        if (turned < FX32(BACK_PICTURE_COUNT))
            picture = turned >> 12;
        else if (turned < FACE_UP)
            picture = (suit * CARD_NUMBER_COUNT + number - 1) * 2 + BACK_PICTURE_COUNT + 1;
        else
            picture = (suit * CARD_NUMBER_COUNT + number - 1) * 2 + BACK_PICTURE_COUNT;
        drawPictureOnBoth(pictures[picture], x, y, OWN_PALETTE, priority);
    }
    onDrawn();
}

void PlayingCard::update()
{
    for (s32 i = 0; i < 4; i++) {
        if (!(Net::consoleStates[i] & Net::CONSOLE_PAIRED))
            continue;
        if (faceUp[i])
            Math::stepFx<fx32>(turned[i], FACE_UP, turnSpeed);
        else
            Math::stepFx<fx32>(turned[i], 0, turnSpeed);
    }
    if (moveFrames > 0) {
        moveFrames--;
        if (moveFrames == 0) {
            position = target;
            step.x = 0;
            step.y = 0;
        } else {
            position.x += step.x;
            position.y += step.y;
        }
    }
    onUpdate();
}

void PlayingCard::moveTo(const Vec2& target, s32 frames)
{
    this->target = target;
    moveFrames = frames;
    fx32 y = (this->target.y - position.y) / moveFrames;
    step.x = (this->target.x - position.x) / moveFrames;
    step.y = y;
}

void PlayingCard::setup(const Vec2& position, s32 suit, s32 number, bool faceUp)
{
    owner = NOBODY;
    this->suit = suit;
    this->number = number;
    this->position.x = position.x;
    this->position.y = position.y;
    target = this->position;
    step.x = 0;
    step.y = 0;
    moveFrames = 0;
    turnSpeed = FX32(0.125);
    priority = OWN_PRIORITY;
    for (s32 i = 0; i < 4; i++) {
        this->faceUp[i] = faceUp;
        if (faceUp == true)
            turned[i] = FACE_UP;
        else
            turned[i] = 0;
        visible[i] = true;
    }
    onSetup();
}

}
