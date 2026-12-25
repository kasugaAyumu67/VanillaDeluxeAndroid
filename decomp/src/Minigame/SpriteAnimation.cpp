// ov130
#include "Minigame/SpriteAnimation.hpp"
#include "Game/VBlank.hpp"

namespace Minigame {

void SpriteAnimation::restart()
{
    setFrame(0);
}

bool SpriteAnimation::setFrame(s32 frame)
{
    if (frame >= frameCount)
        return false;
    this->frame = frame;
    picture = frames[frame].picture;
    duration = frames[frame].duration;
    timer = 0;
    return true;
}

void SpriteAnimation::draw(s32 x, s32 y)
{
    if (!visible || picture == NULL)
        return;
    if (scale.x == FX32(1) && scale.y == FX32(1) && rotation == 0) {
        if (screen == BOTH_SCREENS) {
            drawTopPicture(picture, x, y + (screenGap + GX_LCD_HEIGHT), palette, priority);
            drawBottomPicture(picture, x, y, palette, priority);
        } else if (screen == BOTTOM_SCREEN) {
            drawBottomPicture(picture, x, y, palette, priority);
        } else {
            drawTopPicture(picture, x, y, palette, priority);
        }
        return;
    }
    if (!doubleSize) {                  // drawPicture() looks at that
        picture->matrix = 0;
        picture->effect = GX_OAM_EFFECT_AFFINE;
    }
    if (screen == BOTH_SCREENS) {
        drawPicture(TOP_SCREEN, picture, x, y + (screenGap + GX_LCD_HEIGHT), palette, priority, scale.x, scale.y, rotation,
                    OWN_MODE);
        drawPicture(BOTTOM_SCREEN, picture, x, y, palette, priority, scale.x, scale.y, rotation, OWN_MODE);
    } else {
        drawPicture(screen, picture, x, y, palette, priority, scale.x, scale.y, rotation, OWN_MODE);
    }
}

void SpriteAnimation::update()
{
    if (!playing)
        return;
    timer += Game::vblanksPerFrame;
    if (timer < duration)
        return;
    timer = 0;
    if (setFrame(frame + 1))
        return;
    if (loops == FOREVER) {
        restart();
    } else if (loops > 1) {
        loops--;
        restart();
    } else {
        playing = false;
    }
}

bool SpriteAnimation::start(const Data* data, s32 screen, u8 loops, bool playing, bool visible)
{
    frames = data->frames;
    frameCount = data->frameCount;
    restart();
    palette = OWN_PALETTE;
    priority = OWN_PRIORITY;
    scale.x = FX32(1);
    scale.y = FX32(1);
    rotation = 0;
    this->loops = loops;
    this->playing = playing;
    this->visible = visible;
    doubleSize = true;
    this->screen = screen;
    screenGap = 0;
    return true;
}

SpriteAnimation::~SpriteAnimation()
{
}

SpriteAnimation::SpriteAnimation()
{
}

}
