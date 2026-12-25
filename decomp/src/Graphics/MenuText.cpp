#include "Graphics/MenuText.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/TextBox.hpp"

MenuText* StopScreen::text;
NicknameCache otherPlayerName;

#define TILE_BYTES 32
#define TEXT_COLOR 11               // FontString::paletteIndices
#define HIGHLIGHT_COLOR 13

#define TEXT_WIDTH 27               // tiles
#define TEXT_HEIGHT 12
#define TEXT_MARGIN 3               // pixels between the lines
#define SHORT_TEXT_HEIGHT 4
#define SELECT_FILE_WIDTH 32
#define SELECT_FILE_TILE 0x180
#define RESULT_WIDTH 18
#define RESULT_HEIGHT 2
#define RESULT_TILE 0xEB8
#define RESULT_TILE2 0xEDC
#define RESULT_TEXT 19
#define MODE_WIDTH 28
#define MODE_TILE 0x100
#define MODE_TILE2 0x170
#define CONNECT_TILE 0xEB8
#define PLAYER_TILE 0xE34

#define LOADING_ICON_CHARACTER 0xE020       // the first of the pictures
#define LOADING_ICON_FRAMES 8
#define LOADING_ICON_SPEED 4
#define LOADING_ICON_TILE 0xE30

static inline u8* getTilePtr(s32 tile)
{
    return (u8*)(GX_VRAM_OBJ + tile * TILE_BYTES);
}

static inline u8* getSubTilePtr(s32 tile)
{
    return (u8*)(GXS_VRAM_OBJ + tile * TILE_BYTES);
}

void MenuText::setText(const u32& stringIndex, s32 tileBase, s32 palette)
{
    drawFunction = &MenuText::drawText;
    clearSprites();
    FontRenderer* renderer = Font::getFontRenderer();
    FontString* string = renderer->setupAndRender(getTilePtr(tileBase), TEXT_WIDTH, TEXT_HEIGHT, bmg, stringIndex);
    if (string == NULL)
        return;
    string->setFontTileList(Font::mvslSelectMenuTiles, 12);
    string->yOffset = getYOffset(TEXT_HEIGHT * 8, string->getLineCount(), TEXT_MARGIN);
    string->yMargin = TEXT_MARGIN;
    string->align = FontString::CENTERED;
    string->paletteIndices[1] = TEXT_COLOR;
    string->paletteIndices[2] = TEXT_COLOR;
    TextBox::loadOAMAttributes(Font::mvslSelectMenuTiles, 12, sprites, tileBase, palette, 0);
}

void MenuText::hideLoadingIcon()
{
    loadingTimer = -1;
    loadingFrame = -1;
}

void MenuText::updateLoadingIcon()
{
    if (loadingTimer < 0)
        return;
    loadingTimer++;
    if (loadingTimer < LOADING_ICON_SPEED)
        return;
    loadingTimer = 0;
    loadingFrame++;
    if (loadingFrame >= LOADING_ICON_FRAMES)
        loadingFrame = 0;
    u32 character = LOADING_ICON_CHARACTER + loadingFrame;
    CharacterCache cache;
    cache.setCharacter(character);
    FontRenderer* renderer = Font::getFontRenderer();
    FontString* string = renderer->setupAndRender(getTilePtr(LOADING_ICON_TILE), 2, 2, &cache, Font::getLoadingFont());
    if (string != NULL) {
        string->setFontTileList(Font::mvslLoadingTiles, 1);
        string->paletteIndices[0] = HIGHLIGHT_COLOR;
        string->shadow = false;
        TextBox::loadOAMAttributes(Font::mvslLoadingTiles, 1, &loadingIcon, LOADING_ICON_TILE, 2, 0);
    }
}

void MenuText::showLoadingIcon()
{
    loadingTimer = LOADING_ICON_SPEED;
    loadingFrame = LOADING_ICON_FRAMES;
    updateLoadingIcon();
}

void MenuText::setErrorText(const u32& stringIndex)
{
    setText(stringIndex, 0, 0);
}

void MenuText::setSelectFileText(const u32& stringIndex, s32 textX, s32 textY)
{
    drawFunction = &MenuText::drawSelectFileText;
    clearSprites();
    FontRenderer* renderer = Font::getFontRenderer();
    FontString* string = renderer->setupAndRender(getSubTilePtr(SELECT_FILE_TILE), SELECT_FILE_WIDTH, SHORT_TEXT_HEIGHT,
                                                  bmg, stringIndex);
    if (string != NULL) {
        string->setFontTileList(Font::selectFileTiles, 4);
        string->yOffset = getYOffset(SHORT_TEXT_HEIGHT * 8, string->getLineCount(), 0);
        string->align = FontString::CENTERED;
        loadSubOAMAttributes(Font::selectFileTiles, 4, sprites, SELECT_FILE_TILE, 0, 0);
    }
    x = textX;
    y = textY;
}

static inline void setupResultText(FontString* string, GXOamAttr* sprites, u16 tile)
{
    if (string == NULL)
        return;
    string->setFontTileList(Font::mvslResultScreenTiles, 5);
    string->yOffset = MenuText::getYOffset(RESULT_HEIGHT * 8, string->getLineCount(), 0);
    string->align = FontString::LEFT;
    TextBox::loadOAMAttributes(Font::mvslResultScreenTiles, 5, sprites, tile, 0, 0);
}

void MenuText::setResultTexts(s32 textX, s32 textY, s32 textX2, s32 textY2)
{
    drawFunction = &MenuText::drawResultTexts;
    clearSprites();
    FontRenderer* renderer = Font::getFontRenderer();
#ifdef NSMB_PC
    renderer->nicknameCache.stringifyNickname();        // (not the console's: it depends on who is who)
#endif
    setupResultText(renderer->setupAndRender(getTilePtr(RESULT_TILE), RESULT_WIDTH, RESULT_HEIGHT, bmg, RESULT_TEXT),
                    sprites, RESULT_TILE);
    renderer->renderGenericCache(0, &otherPlayerName);
    setupResultText(renderer->setupAndRender(getTilePtr(RESULT_TILE2), RESULT_WIDTH, RESULT_HEIGHT, bmg, RESULT_TEXT + 1),
                    &sprites[SECOND_RESULT], RESULT_TILE2);
    x = textX;
    y = textY;
    x2 = textX2;
    y2 = textY2;
}

void MenuText::setConnectText(const u32& stringIndex)
{
    setText(stringIndex, CONNECT_TILE, 0);
}

// The selected one has another palette and, when it is to stand out, another color.
static inline void setupModeText(MenuText* text, u32 index, s32 tile, GXOamAttr* sprites, BOOL selected, BOOL highlight)
{
    FontRenderer* renderer = Font::getFontRenderer();
    FontString* string = renderer->setupAndRender(getSubTilePtr(tile), MODE_WIDTH, SHORT_TEXT_HEIGHT, text->bmg, index);
    if (string == NULL)
        return;
    string->setFontTileList(Font::mvslModeMenuTiles, 4);
    string->yOffset = MenuText::getYOffset(SHORT_TEXT_HEIGHT * 8, string->getLineCount(), 0);
    string->align = FontString::CENTERED;
    string->paletteIndices[0] = selected && highlight ? HIGHLIGHT_COLOR : TEXT_COLOR;
    text->loadSubOAMAttributes(Font::mvslModeMenuTiles, 4, sprites, tile, selected, 0);
}

void MenuText::setModeTexts(BOOL second, BOOL highlight)
{
    drawFunction = &MenuText::drawModeTexts;
    clearSprites();
    setupModeText(this, 0, MODE_TILE, sprites, second, highlight);
    setupModeText(this, 1, MODE_TILE2, &sprites[SECOND_MODE], second == 0, highlight);
    x = 0;
    y = 0;
    x2 = 0;
    y2 = 0;
}

void MenuText::setPlayerText(const u32& stringIndex)
{
    Font::getFontRenderer()->renderGenericCache(0, &otherPlayerName);
    setText(stringIndex, PLAYER_TILE, 1);
}

void MenuText::clear()
{
    drawFunction = NULL;
    clearSprites();
}

void MenuText::draw()
{
    if (isSet(drawFunction))
        (this->*drawFunction)();
}
