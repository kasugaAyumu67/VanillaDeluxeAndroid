#include "Graphics/Font.hpp"
#include "Graphics/MenuText.hpp"
#include "Graphics/OAM.hpp"

extern const GXOamAttr noSprite;

#define LOADING_ICON_X 216
#define LOADING_ICON_Y 131
#define TEXT_X 20
#define TEXT_Y 48
#define MODE_X 16
#define MODE_Y 52                   // of the two lines
#define MODE_Y2 108

const GXOamAttr noSprite = { { 0 }, { 0xFFFF0000 } };

void MenuText::loadSubOAMAttributes(FontTile* tiles, s32 count, GXOamAttr* sprites, u16 tileBase, u16 palette, u8 priority)
{
    GXOamAttr* sprite = sprites;
    for (s32 i = 0; i < count; i++, tiles++, sprite++) {
        sprite->y = tiles->yPosition * 8;
        sprite->effect = GX_OAM_EFFECT_NONE;
        sprite->mode = GX_OAM_MODE_NORMAL;
        sprite->mosaic = false;
        sprite->colorMode = 0;
        sprite->shape = tiles->tileShape >> 14;
        sprite->x = tiles->xPosition * 8;
        sprite->matrix = 0;
        sprite->size = tiles->tileShape >> 30;
        sprite->tile = tileBase + tiles->tileOffset;
        sprite->priority = priority;
        sprite->palette = palette;
        sprite->attr3 = 0;
    }
    sprites[count - 1].attr3 = 0xFFFF;
}

u8 MenuText::getYOffset(s32 height, s32 lineCount, s32 margin)
{
    s32 y = (height - lineCount * FONT_LINE_HEIGHT - margin * (lineCount - 1)) / 2;
    return y > 0 ? y : 0;
}

void MenuText::clearSprites()
{
    for (s32 i = 0; i < SPRITE_COUNT; i++)
        sprites[i] = noSprite;
}

void MenuText::drawLoadingIcon()
{
    if (loadingTimer >= 0)
        OAM::draw(&loadingIcon, LOADING_ICON_X, LOADING_ICON_Y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

void MenuText::drawSelectFileText()
{
    OAM::drawSub(sprites, x, y, OAM::PRIORITY_1, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

void MenuText::drawResultTexts()
{
    if (OAM::draw(sprites, x, y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE))
        OAM::draw(&sprites[SECOND_RESULT], x2, y2, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}

void MenuText::drawModeTexts()
{
    if (OAM::drawSub(sprites, MODE_X + x, MODE_Y + y, OAM::PRIORITY_1, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE))
        OAM::drawSub(&sprites[SECOND_MODE], MODE_X + x2, MODE_Y2 + y2, OAM::PRIORITY_1, 0, 0, NULL, 0, NULL,
                     OAM::SETTINGS_NONE);
}

void MenuText::drawText()
{
    drawLoadingIcon();
    OAM::draw(sprites, TEXT_X, TEXT_Y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
}
