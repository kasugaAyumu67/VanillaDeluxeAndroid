// ov130
#include "Minigame/BackButton.hpp"
#include "Minigame/MenuSprites.hpp"
#include "Minigame/Picture.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"

namespace Minigame {

#define SLIDE_SPEED FX32(4)
#define HIDDEN_DISTANCE 48

void StartOptionsSign::slideIn()
{
    slideLinearlyTo(shownPosition, SLIDE_SPEED);
}

void StartOptionsSign::draw()
{
    if (!visible)
        return;
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void StartOptionsSign::update()
{
    if (Scene::currentFader->isFadedIn() && shown)
        slideIn();
    SlidingSprite::update();
}

void StartOptionsSign::setup(s16 x, s16 y, u8 visible, bool shown)
{
    picture = MENU_START_OPTIONS;
    shownPosition.x = x << 12;
    shownPosition.y = y << 12;
    this->shown = shown;
    if (!shown)
        y -= HIDDEN_DISTANCE;
    this->visible = visible;
    SlidingSprite::setup(NEVER, x, y, 8, 56);
}

StartOptionsSign::~StartOptionsSign()
{
}

StartOptionsSign::StartOptionsSign()
{
}

void BackButton::slide(bool shown)
{
    if (shown)
        slideLinearlyTo(shownPosition, SLIDE_SPEED);
    else
        slideLinearlyTo(hiddenPosition, SLIDE_SPEED);
}

bool BackButton::isPressed(s32 console)
{
    if (!Scene::currentFader->isFadedIn())
        return false;
    bool touched = isTouched(console);
    if (touched) {
        press();
        enabled = false;
        Sound::playSFX(Sound::SFX_SYS_TITLE_RETBUTTON);
    }
    return touched;
}

void BackButton::draw()
{
    drawBottomPicture(menuSprites[picture + pressed], x, y);
}

void BackButton::update()
{
    if (Scene::currentFader->isFadedIn()) {
        if (shown)
            slide(true);
        else
            slide(false);
    }
    SlidingSprite::update();
}

void BackButton::setup(s16 x, s16 y, u8 enabled, bool shown)
{
    picture = enabled ? MENU_BACK : MENU_BACK_DISABLED;
    shownPosition.x = x << 12;
    shownPosition.y = y << 12;
    this->shown = shown;
    if (!shown)
        y += HIDDEN_DISTANCE;
    SlidingSprite::setup(ON_TOUCH, x, y, 16, 16);
    hiddenPosition.x = this->x << 12;
    hiddenPosition.y = this->y << 12;
}

BackButton::~BackButton()
{
}

BackButton::BackButton()
{
}

}
