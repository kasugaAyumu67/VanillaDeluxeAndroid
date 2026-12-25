// ov130
#include "Minigame/ListMenuScene.hpp"
#include "Game/BuildTime.hpp"
#include "Game/ErrorScreen.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Sound.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Std.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"


namespace Minigame {

#define VISIBLE_ITEMS 10
#define FIRST_ROW 4                     // in characters of 8x8 pixels; each item takes two rows
#define FIRST_COLUMN 5
#define ROW_COUNT 24
#define COLUMN_COUNT 32
#define CURSOR_COLUMN 2
#define FONT_OFFSET 0x400               // to the first character, the space
#define CURSOR_ENTRY (1 << 12 | '>')    // in the second palette
#define TOUCH_LEFT 32

const s16 repeatDelays[] = { 20, 12, 8, 6, 4 };
#define LAST_REPEAT 4

bool ListMenuScene::preUpdate()
{
    if (!Scene::preUpdate())
        return false;
    updateSelection();
    updateChoice();
    return true;
}

bool ListMenuScene::preCreate()
{
    if (!Scene::preCreate())
        return false;
    disableVRAMBanks();
    enabled = true;
    initItems();
    GXS_DispOn();
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(0);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(true);
    GX_SetBankForBG(GX_VRAM_A | GX_VRAM_B);
    GX_SetBankForOBJ(GX_VRAM_E);
    GX_SetBankForSubBG(GX_VRAM_C);
    GX_SetBankForSubOBJ(GX_VRAM_D);
    GX_SetDispSelect(true);
    G2_SetBG1Control(GX_BGCNT(0, 0, 0, 4, 0));
    G2S_SetBG1Control(GX_BGCNT(0, 0, 0, 4, 0));
    MI_UncompressLZ16(ErrorScreen::font, (u8*)G2_GetBG1CharPtr() + FONT_OFFSET);
    MI_UncompressLZ16(ErrorScreen::font, (u8*)G2S_GetBG1CharPtr() + FONT_OFFSET);
    GX_LoadBGPltt(ErrorScreen::fontColors, 0, sizeof(ErrorScreen::fontColors));
    GXS_LoadBGPltt(ErrorScreen::fontColors, 0, sizeof(ErrorScreen::fontColors));
    selected = 0;
    drawItems();
    visiblePlanes = GX_PLANE_BG1;
    visiblePlanesSub = GX_PLANE_BG1;
    setBG1Offset(0, 0);
    setSubBG1Offset(0, 0);
    return true;
}

// Fills count characters and goes on behind them.
static inline void put(u16*& screen, u16 entry, u32 count)
{
    MIi_CpuClear16(entry, screen, count * sizeof(u16));
    screen += count;
}

static inline void putOnBoth(u16*& screen, u16*& subScreen, u16 entry, u32 count)
{
    put(screen, entry, count);
    put(subScreen, entry, count);
}

static inline void drawCursor(u16* screen, s32 row)
{
    MIi_CpuClear16(CURSOR_ENTRY, screen + (row * 2 + FIRST_ROW) * COLUMN_COUNT + CURSOR_COLUMN, sizeof(u16));
}

// The names of the list's part around the selected item. The time of the game's build stands above.
void ListMenuScene::drawItems()
{
    u16* screen = (u16*)G2_GetBG1ScrPtr();
    u16* subScreen = (u16*)G2S_GetBG1ScrPtr();
    s32 first = selected;
    if (itemCount <= VISIBLE_ITEMS)
        first = 0;
    else if (first > itemCount - VISIBLE_ITEMS)
        first = itemCount - VISIBLE_ITEMS;

    for (s32 row = 0; row < ROW_COUNT; row++) {
        if (row < FIRST_ROW) {
            if (row != 0) {
                putOnBoth(screen, subScreen, ' ', COLUMN_COUNT);
                continue;
            }
            const char* text = BuildTime::text;
            for (s32 column = 0; column < COLUMN_COUNT; column++) {
                if (*text != '\0') {
                    putOnBoth(screen, subScreen, *text, 1);
                    text++;
                } else {
                    putOnBoth(screen, subScreen, ' ', 1);
                }
            }
            continue;
        }
        s32 index = first + (row - FIRST_ROW);
        if (index < 0 || index >= itemCount) {
            putOnBoth(screen, subScreen, ' ', COLUMN_COUNT);
            continue;
        }
        const char* text = getItemName(index);
        for (s32 column = 0; column < COLUMN_COUNT; column++) {
            if (column >= FIRST_COLUMN && *text != '\0') {
                putOnBoth(screen, subScreen, *text, 1);
                text++;
            } else {
                putOnBoth(screen, subScreen, ' ', 1);
            }
        }
        putOnBoth(screen, subScreen, ' ', COLUMN_COUNT);
    }

    if (itemCount <= VISIBLE_ITEMS) {
        drawCursor((u16*)G2_GetBG1ScrPtr(), selected);
        drawCursor((u16*)G2S_GetBG1ScrPtr(), selected);
    } else if (selected <= itemCount - VISIBLE_ITEMS) {
        drawCursor((u16*)G2_GetBG1ScrPtr(), 0);
        drawCursor((u16*)G2S_GetBG1ScrPtr(), 0);
    } else {
        drawCursor((u16*)G2_GetBG1ScrPtr(), selected - itemCount + VISIBLE_ITEMS);
        drawCursor((u16*)G2S_GetBG1ScrPtr(), selected - itemCount + VISIBLE_ITEMS);
    }
}

void ListMenuScene::updateSelection()
{
    if (isMovingUp()) {
        Sound::playSFX(Sound::SFX_SYS_CURSOR);
        if (selected > 0)
            selected--;
        else
            selected = itemCount - 1;
        drawItems();
    } else if (isMovingDown()) {
        Sound::playSFX(Sound::SFX_SYS_CURSOR);
        if (selected < itemCount - 1)
            selected++;
        else
            selected = 0;
        drawItems();
    }
}

bool ListMenuScene::isMovingDown()
{
    if (Input::getFirstConsoleKeysPressed(NULL, PAD_KEY_DOWN)) {
        downTimer = 0;
        downRepeats = 0;
        downDelay = repeatDelays[downRepeats];
        return true;
    }
    if (Input::getFirstConsoleKeysHeld(NULL, PAD_KEY_DOWN)) {
        if (!Math::step<s16>(downTimer, downDelay, 1))
            return false;
        downDelay = repeatDelays[downRepeats];
        Math::step<s16>(downRepeats, LAST_REPEAT, 1);
        downTimer = 0;
        return true;
    }
    downTimer = 0;
    downRepeats = 0;
    downDelay = 0;
    return false;
}

bool ListMenuScene::isMovingUp()
{
    if (Input::getFirstConsoleKeysPressed(NULL, PAD_KEY_UP)) {
        upTimer = 0;
        upRepeats = 0;
        upDelay = repeatDelays[upRepeats];
        return true;
    }
    if (Input::getFirstConsoleKeysHeld(NULL, PAD_KEY_UP)) {
        if (!Math::step<s16>(upTimer, upDelay, 1))
            return false;
        upTimer = 0;
        upDelay = repeatDelays[upRepeats];
        Math::step<s16>(upRepeats, LAST_REPEAT, 1);
        return true;
    }
    upTimer = 0;
    upRepeats = 0;
    upDelay = 0;
    return false;
}

void ListMenuScene::updateChoice()
{
    if (Input::getFirstConsoleKeysPressed(NULL, PAD_BUTTON_A)) {
        Sound::playSFX(Sound::SFX_SYS_DECIDE);
        select(selected);
        return;
    }
    if (!Touch::getFirstConsolePressed(NULL))
        return;
    s32 count = itemCount;
    u8 x = Touch::consoles[0].x;
    u8 y = Touch::consoles[0].y;
    if (count >= VISIBLE_ITEMS)
        count = VISIBLE_ITEMS;
    for (s32 i = 0; i < count; i++) {
        s32 top = (FIRST_ROW + i * 2) * 8 - 4;
        s32 right = strlen(getItemName(i)) * 8 + TOUCH_LEFT;        // the name of the first ones, also when the list moved
        if (x < TOUCH_LEFT || x > right || y < top || y >= top + 16 || !enabled)
            continue;
        Sound::playSFX(Sound::SFX_SYS_DECIDE);
        if (itemCount < VISIBLE_ITEMS)
            select(i);
        else if (selected <= itemCount - VISIBLE_ITEMS)
            select(i + selected);
        else
            select(i + itemCount - VISIBLE_ITEMS);
    }
}

}
