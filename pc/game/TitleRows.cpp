// What the file select has on the PC only (decomp/include/PC/TitleRows.hpp).
#include "PC/TitleRows.hpp"
#include "Graphics/OAM.hpp"
#include "Graphics/SpriteList.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "PC/Achievements.hpp"
#include "Sound/SND.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "Host.hpp"

#define ROW_X 129                           // the middle of a row, as the files'
#define ROW_DELAY 2                         // frames between two rows that slide

enum File {
    FILE_HUD_TILES = 0x786,                 // UI_O_1P_game_in_d: a level's lower screen
    FILE_HUD_PALETTES,
    FILE_OPTIONS_TILES = 0x79C,             // UI_O_menu_option
    FILE_OPTIONS_PALETTES = 0x775,
    FILE_SELECT_TILES = 0x79F,              // UI_O_menu_select
    FILE_SELECT_PALETTES = 0x776,
    FILE_TITLE_TILES = 0x7A4                // UI_O_menu_title, in rows of 32 tiles
};

// The upper screen's sprite tiles count 128 bytes each. The title screen has none from here on, and no palettes from 8 on.
#define FIRST_TILE 512
#define TILES(n) (FIRST_TILE + (n))
#define TILE_SIZE 0x20
#define TILE_UNIT 0x80
#define PALETTE_SIZE 0x20

enum Palette {
    PALETTE_ROW = 8,                        // three: selected, leaving, not selected
    PALETTE_HEAD = 11,
    PALETTE_ARROW,                          // two: as it is, pressed
    PALETTE_PRESSED
};

enum Tile {
    TILE_PANEL_LEFT = TILES(0), TILE_PANEL = TILES(4), TILE_PANEL_RIGHT = TILES(8),
    TILE_SHADOW_TOP_RIGHT = TILES(12), TILE_SHADOW_RIGHT, TILE_SHADOW, TILE_SHADOW_LEFT,
    TILE_MINIGAMES = TILES(16), TILE_MARIO_VS_LUIGI = TILES(22), TILE_MARIO_VS_LUIGI_END = TILES(30),
    TILE_MARIO = TILES(31), TILE_LUIGI = TILES(35),
    TILE_LEFT = TILES(39), TILE_RIGHT = TILES(41),
    TILE_MARK = TILES(43),
    TILE_END
};
#define LOADED 0x574F5253                   // in the last tile

struct Part {
    u16 to;
    u16 from;                               // in the file
    u8 width;                               // tiles
    u8 height;
    u8 pitch;                               // of a row in the file
};
static const Part selectParts[] = {
    { TILE_PANEL_LEFT, 65, 4, 4, 4 }, { TILE_PANEL, 49, 4, 4, 4 }, { TILE_PANEL_RIGHT, 33, 4, 4, 4 },
    { TILE_SHADOW_TOP_RIGHT, 81, 1, 2, 1 }, { TILE_SHADOW_RIGHT, 83, 1, 2, 1 }, { TILE_SHADOW, 85, 4, 1, 4 }, { TILE_SHADOW_LEFT, 89, 4, 1, 4 }
};
static const Part titleParts[] = {
    { TILE_MINIGAMES, 128, 4, 2, 32 }, { TILE_MINIGAMES + 2, 132, 4, 2, 32 }, { TILE_MINIGAMES + 4, 136, 4, 2, 32 },
    { TILE_MARIO_VS_LUIGI, 78, 4, 2, 32 }, { TILE_MARIO_VS_LUIGI + 2, 82, 4, 2, 32 }, { TILE_MARIO_VS_LUIGI + 4, 86, 4, 2, 32 },
    { TILE_MARIO_VS_LUIGI + 6, 90, 4, 2, 32 }, { TILE_MARIO_VS_LUIGI_END, 94, 2, 2, 32 }
};
static const Part headParts[] = {
    { TILE_MARIO, 118, 2, 2, 2 }, { TILE_MARIO + 1, 122, 1, 2, 1 }, { TILE_MARIO + 2, 124, 2, 1, 2 }, { TILE_MARIO + 3, 126, 1, 1, 1 },
    { TILE_LUIGI, 127, 2, 2, 2 }, { TILE_LUIGI + 1, 131, 1, 2, 1 }, { TILE_LUIGI + 2, 133, 2, 1, 2 }, { TILE_LUIGI + 3, 135, 1, 1, 1 }
};
static const Part arrowParts[] = { { TILE_LEFT, 429, 2, 4, 2 }, { TILE_RIGHT, 421, 2, 4, 2 } };

// As the files' panel, without the line in its middle.
static const GXOamAttr panelPicture[] = {
    SPRITE(51, -16, SPRITE_32X32, TILE_PANEL_RIGHT, PALETTE_ROW),
    SPRITE(19, -16, SPRITE_32X32, TILE_PANEL, PALETTE_ROW),
    SPRITE(-13, -16, SPRITE_32X32, TILE_PANEL, PALETTE_ROW),
    SPRITE(-45, -16, SPRITE_32X32, TILE_PANEL, PALETTE_ROW),
    SPRITE(-53, -16, SPRITE_32X32, TILE_PANEL, PALETTE_ROW),
    SPRITE(-85, -16, SPRITE_32X32, TILE_PANEL_LEFT, PALETTE_ROW),
    SPRITE(77, -12, SPRITE_8X16, TILE_SHADOW_TOP_RIGHT, PALETTE_ROW),
    SPRITE(77, 0, SPRITE_8X16, TILE_SHADOW_RIGHT, PALETTE_ROW),
    SPRITE(45, 8, SPRITE_32X8, TILE_SHADOW, PALETTE_ROW),
    SPRITE(13, 8, SPRITE_32X8, TILE_SHADOW, PALETTE_ROW),
    SPRITE(-19, 8, SPRITE_32X8, TILE_SHADOW, PALETTE_ROW),
    SPRITE(-51, 8, SPRITE_32X8, TILE_SHADOW, PALETTE_ROW),
    LAST_SPRITE(-83, 8, SPRITE_32X8, TILE_SHADOW_LEFT, PALETTE_ROW)
};
static const GXOamAttr minigamesPicture[] = {
    SPRITE(-45, -8, SPRITE_32X16, TILE_MINIGAMES, PALETTE_ROW),
    SPRITE(-13, -8, SPRITE_32X16, TILE_MINIGAMES + 2, PALETTE_ROW),
    SPRITE(19, -8, SPRITE_32X16, TILE_MINIGAMES + 4, PALETTE_ROW),
    SPRITE(-44, -7, SPRITE_32X16, TILE_MINIGAMES, PALETTE_ROW),
    SPRITE(-12, -7, SPRITE_32X16, TILE_MINIGAMES + 2, PALETTE_ROW),
    LAST_SPRITE(20, -7, SPRITE_32X16, TILE_MINIGAMES + 4, PALETTE_ROW)
};
static const GXOamAttr marioVsLuigiPicture[] = {
    SPRITE(-71, -8, SPRITE_32X16, TILE_MARIO_VS_LUIGI, PALETTE_ROW),
    SPRITE(-39, -8, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 2, PALETTE_ROW),
    SPRITE(-7, -8, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 4, PALETTE_ROW),
    SPRITE(25, -8, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 6, PALETTE_ROW),
    SPRITE(57, -8, SPRITE_16X16, TILE_MARIO_VS_LUIGI_END, PALETTE_ROW),
    SPRITE(-70, -7, SPRITE_32X16, TILE_MARIO_VS_LUIGI, PALETTE_ROW),
    SPRITE(-38, -7, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 2, PALETTE_ROW),
    SPRITE(-6, -7, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 4, PALETTE_ROW),
    SPRITE(26, -7, SPRITE_32X16, TILE_MARIO_VS_LUIGI + 6, PALETTE_ROW),
    LAST_SPRITE(58, -7, SPRITE_16X16, TILE_MARIO_VS_LUIGI_END, PALETTE_ROW)
};
#define HEAD(tile) { \
    SPRITE(-12, -12, SPRITE_16X16, tile, PALETTE_HEAD), \
    SPRITE(4, -12, SPRITE_8X16, (tile) + 1, PALETTE_HEAD), \
    SPRITE(-12, 4, SPRITE_16X8, (tile) + 2, PALETTE_HEAD), \
    LAST_SPRITE(4, 4, SPRITE_8X8, (tile) + 3, PALETTE_HEAD) \
}
static const GXOamAttr headPictures[2][4] = { HEAD(TILE_MARIO), HEAD(TILE_LUIGI) };
static const GXOamAttr leftPicture[] = {
    SPRITE(-9, -17, SPRITE_16X32, TILE_LEFT, PALETTE_ARROW), LAST_SPRITE(-8, -16, SPRITE_16X32, TILE_LEFT, PALETTE_ARROW)
};
static const GXOamAttr rightPicture[] = {
    SPRITE(-9, -17, SPRITE_16X32, TILE_RIGHT, PALETTE_ARROW), LAST_SPRITE(-8, -16, SPRITE_16X32, TILE_RIGHT, PALETTE_ARROW)
};

static void loadParts(u32 file, const Part* parts, s32 count)
{
    FS::loadFileLZ77(file, PC_scratch);
    for (s32 i = 0; i < count; i++) {
        const Part& part = parts[i];
        for (s32 y = 0; y < part.height; y++)
            MIi_CpuCopy32(PC_scratch + (part.from + y * part.pitch) * TILE_SIZE,
                         (void*)(GX_VRAM_OBJ + part.to * TILE_UNIT + y * part.width * TILE_SIZE), part.width * TILE_SIZE);
    }
}

static inline void copyPalettes(const u8* palettes, s32 from, s32 to, s32 count)
{
    MIi_CpuCopy32(palettes + from * PALETTE_SIZE, (void*)(GX_OBJ_PLTT + to * PALETTE_SIZE), count * PALETTE_SIZE);
}

// (a save state of an older version doesn't have them)
static void loadPictures()
{
    volatile u32* mark = (volatile u32*)(GX_VRAM_OBJ + TILE_MARK * TILE_UNIT);
    if (*mark == LOADED)
        return;
    loadParts(FILE_SELECT_TILES, selectParts, sizeof(selectParts) / sizeof(Part));
    loadParts(FILE_TITLE_TILES, titleParts, sizeof(titleParts) / sizeof(Part));
    loadParts(FILE_HUD_TILES, headParts, sizeof(headParts) / sizeof(Part));
    loadParts(FILE_OPTIONS_TILES, arrowParts, sizeof(arrowParts) / sizeof(Part));
    FS::loadFileLZ77(FILE_SELECT_PALETTES, PC_scratch);
    copyPalettes(PC_scratch, 0, PALETTE_ROW, 3);
    FS::loadFileLZ77(FILE_OPTIONS_PALETTES, PC_scratch);
    copyPalettes(PC_scratch, 0, PALETTE_ARROW, 2);
    void* file = FS::loadExtFile(FILE_HUD_PALETTES);
    copyPalettes((u8*)file, 7, PALETTE_HEAD, 1);
    FS::unloadFile(file);
    *mark = LOADED;
}

// Another scene (the world map, a level) leaves the mark but not all of the pictures and palettes: the file select starts anew.
void PC_forgetTitleRows()
{
    *(volatile u32*)(GX_VRAM_OBJ + TILE_MARK * TILE_UNIT) = 0;
}

bool PC_isModeSelected(const TitleScene& scene)
{
    return scene.fileSelection >= PC_SELECT_MINIGAMES;
}

s32 PC_touchedTitleRow()
{
    s32 row = Touch::playerY[0] / PC_TOUCH_ROW_HEIGHT;
    return row < PC_TOUCH_COUNT ? row : -1;
}

void PC_changeCharacter(s32 way)
{
    PCH_event(PC_EVENT_CHARACTER, way, 0, 0);
    SND::playSFX(SFX_CURSOR, NULL);
}

s32 PC_rowFrames()
{
    return TITLE_SLIDE_FRAMES + (PC_HUD_ROW_COUNT - 1) * ROW_DELAY;
}

s32 PC_rowDistance(const TitleScene& scene, s32 row)
{
    s32 frames;
    if (scene.state == TitleScene::FILES_LEAVE)
        frames = scene.slideTimer - row * ROW_DELAY;
    else if (scene.state == TitleScene::FILES_COME && !scene.filesStay)
        frames = scene.slideTimer - (PC_HUD_ROW_COUNT - 1 - row) * ROW_DELAY;
    else
        return 0;
    return PC_clamp(frames * TITLE_FILE_DISTANCE / TITLE_SLIDE_FRAMES, 0, TITLE_FILE_DISTANCE);
}

static void drawRow(const TitleScene& scene, s32 row, s32 selection, const GXOamAttr* words, s32 y)
{
    PCHud piece(PC_HUD_ROW + row);
    u8 palette = scene.fileSelection != selection ? 2 : scene.state == TitleScene::FILES_LEAVE && !scene.goingBack ? 1 : 0;
    s32 depth = scene.menuButtons[row - SAVE_FILE_COUNT].x;
    OAM::draw(words, ROW_X + depth, y + depth, OAM::FLAGS_NONE, palette, 0, OAM::SETTINGS_NONE);
    OAM::draw(panelPicture, ROW_X + depth, y + depth, OAM::FLAGS_NONE, palette, 0, OAM::SETTINGS_NONE);
}

void PC_drawTitleRows(const TitleScene& scene)
{
    loadPictures();
    drawRow(scene, SAVE_FILE_COUNT, PC_SELECT_MINIGAMES, minigamesPicture, PC_FILES_MINIGAMES_Y);
    drawRow(scene, SAVE_FILE_COUNT + 1, PC_SELECT_MARIO_VS_LUIGI, marioVsLuigiPicture, PC_FILES_MARIO_VS_LUIGI_Y);

    bool file = scene.fileSelection < SAVE_FILE_COUNT;
    if (file) {
        u16 keys = scene.state == TitleScene::FILES_CHOOSING ? Input::getHeldKeys(Input::localConsoleID) : 0;
        {
            PCHud piece(PC_HUD_HEAD);
            OAM::draw(headPictures[PC_value(PC_LUIGI) != 0], PC_FILES_HEAD_X, PC_FILES_HEAD_Y, OAM::FLAGS_NONE, 0, 0, OAM::SETTINGS_NONE);
        }
        {
            PCHud piece(PC_HUD_HEAD_LEFT);
            OAM::draw(leftPicture, PC_FILES_LEFT_X, PC_FILES_HEAD_Y, OAM::FLAGS_NONE, (keys & PAD_KEY_LEFT) != 0, 0, OAM::SETTINGS_NONE);
        }
        {
            PCHud piece(PC_HUD_HEAD_RIGHT);
            OAM::draw(rightPicture, PC_FILES_RIGHT_X, PC_FILES_HEAD_Y, OAM::FLAGS_NONE, (keys & PAD_KEY_RIGHT) != 0, 0, OAM::SETTINGS_NONE);
        }
    }

    s32 away[PC_HUD_ROW_COUNT];
    for (s32 i = 0; i < PC_HUD_ROW_COUNT; i++)
        away[i] = PC_rowDistance(scene, i);
    s32 spread = 0;
    if (scene.state == TitleScene::FILES_STAY || (scene.state == TitleScene::FILES_COME && scene.filesStay))
        spread = PC_clamp(scene.messageY, 0, TITLE_MESSAGE_DISTANCE);
    PC_shared.values[PC_OUT_FILES] = 1u << 31 | away[0] | away[1] << 10 | away[2] << 20;
    PC_shared.values[PC_OUT_FILES_MORE] = away[3] | away[4] << 10 | spread << 20 | (file ? scene.fileSelection : 15u) << 28;
}
