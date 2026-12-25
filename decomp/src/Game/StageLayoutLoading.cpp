// ov000
#include "Game/Entrance.hpp"
#include "Game/Game.hpp"
#include "Game/Stage.hpp"
#include "Game/StageData.hpp"
#include "Graphics/OAM.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"

#define NO_FILE 0x7A5
#define NO_ID 0xFFFF

#define FOREGROUND_GRASSLAND 8          // twice as wide as a BG
#define FOREGROUND_VOLCANO 15
#define FOREGROUND_VOLCANO_CLIFF 16

#define SPRITES_VOLCANO 0x13

// Palettes that change have files of their own.
#define PALETTE_LAVA 7
#define PALETTE_LAVA_VERTICAL 0x1F
#define PALETTE_SNOW 0x11
#define PALETTE_CAVE 3

#define PICTURE_SIZE 0x2000             // 64 x 64 map entries
#define PICTURE_ROW 64
#define HALF_PICTURE 0x800              // entries

#define TALL_FUNCTION_MASK 0xF0         // of StageLayer::scrollSpeedY
#define TALL_FROM_BOTTOM 0x40           // and scrollForegroundTallFromTop behind it

class VolcanoEruption {
public:
    static bool loadResources();        // ov054
};

const u32 StageLayout::tilesetGraphicsFileIDs[TILESET_COUNT] = {
    0xBC, 0xC30B00C5, 0xBE, 0xB2, 0xB9, 0x110, 0xBE, 0x111, 0xBC, 0x108,
    0x108, 0x105, 0xBC, 0xB4, 0xB4, 0x109, 0x10B, 0xC0, 0xC40B00BF, 0x105,
    0x107, 0xBB, 0x10B, 0xCD, 0x10A, 0x10A, 0xC0, 0xBC, 0xC0, 0xC60C0104,
    0x103, 0x112, 0xC5, 0xB4, 0xBC, 0xC10800B0, 0xAF, 0xB6, 0xB7, 0xC2,
    0xCC, 0xC30B00C5, 0x10C, 0x10D, 0x10E, 0xC5, 0x10F, 0xC1, 0x108, 0xC3,
    0xB4, 0x105, 0xBE, 0xBE, 0x105, 0xB5, 0x109, 0x110, 0xC6, 0xB8,
    0x106, 0xC4, 0xC3, 0xBD, 0x107, 0xBE, 0x107, 0xBB, 0xBB, 0xBB,
    0xBB, 0xBB, 0xBB, 0xB1, 0xBA, 0xC20B00BC
};

const u32 StageLayout::tilesetPaletteFileIDs[TILESET_COUNT] = {
    0x170, 0xC30C0179, 0x172, 0x166, 0x16D, 0x1B2, 0x172, 0x1B3, 0x170, 0x1AA,
    0x1AA, 0x1A7, 0x170, 0x168, 0x168, 0x1AB, 0x1AD, 0x174, 0xC40C0173, 0x1A7,
    0x1A9, 0x16F, 0x1AD, 0x181, 0x1AC, 0x1AC, 0x174, 0x170, 0x174, 0xC60D01A6,
    0x1A5, 0x1B4, 0x179, 0x168, 0x170, 0xC1090164, 0x163, 0x16A, 0x16B, 0x176,
    0x180, 0xC30C0179, 0x1AE, 0x1AF, 0x1B0, 0x179, 0x1B1, 0x175, 0x1AA, 0x177,
    0x168, 0x1A7, 0x172, 0x172, 0x1A7, 0x169, 0x1AB, 0x1B2, 0x17A, 0x16C,
    0x1A8, 0x178, 0x177, 0x171, 0x1A9, 0x172, 0x1A9, 0x16F, 0x16F, 0x16F,
    0x16F, 0x16F, 0x16F, 0x165, 0x16E, 0xC20C0170
};

const u32 StageLayout::tilesetCellFileIDs[TILESET_COUNT] = {
    0x238, 0xC30D0240, 0x23A, 0x22C, 0x234, 0x254, 0x23A, 0x255, 0x238, 0x24A,
    0x24A, 0x249, 0x239, 0x230, 0x230, 0x24D, 0x24E, 0x23C, 0xC40D023D, 0x249,
    0x24C, 0x236, 0x24E, 0x246, 0x24F, 0x24F, 0x23C, 0x238, 0x23C, 0xC6050248,
    0x247, 0x256, 0x240, 0x230, 0x238, 0xC10A022E, 0x22D, 0x232, 0x233, 0x23E,
    0x245, 0xC30D0240, 0x250, 0x251, 0x252, 0x240, 0x253, 0x23F, 0x24A, 0x241,
    0x230, 0x249, 0x23A, 0x23A, 0x249, 0x231, 0x24D, 0x254, 0x243, 0x235,
    0x24B, 0x242, 0x241, 0x23B, 0x24C, 0x23A, 0x24C, 0x236, 0x236, 0x236,
    0x236, 0x236, 0x236, 0x22F, 0x237, 0xC20D0238
};

const u32 StageLayout::backgroundGraphicsFileIDs[TILESET_COUNT] = {
    0x7D, 0xC306008C, 0x6F, 0x6C, 0x79, 0xEE, 0x85, 0xEF, 0x7F, 0xE5,
    0xE7, 0xE3, 0x7C, 0x73, 0x73, 0xE6, 0xE9, 0x87, 0xC4060086, 0x70,
    0x83, 0x7B, 0xE9, 0xC9, 0xE7, 0xE7, 0x71, 0x7D, 0x86, 0xC60700E1,
    0xE0, 0xF0, 0x89, 0x72, 0x6E, 0xC106006A, 0xC106006A, 0x75, 0x76, 0x89,
    0xC8, 0x77, 0xEA, 0xEB, 0xEC, 0x77, 0xED, 0x88, 0xE5, 0x8A,
    0xE5, 0xE5, 0x80, 0x81, 0xE8, 0x74, 0xE6, 0xEE, 0x8D, 0x78,
    0xE4, 0x8B, 0xE7, 0x84, 0x85, 0x85, 0x82, 0x7B, 0x7B, 0x7B,
    0x7B, 0x7B, 0x7B, 0x6B, 0x7A, 0xC206007E
};

const u32 StageLayout::backgroundPaletteFileIDs[TILESET_COUNT] = {
    0x131, 0xC3070140, 0x123, 0x120, 0x12D, 0x190, 0x139, 0x191, 0x133, 0x187,
    0x189, 0x185, 0x130, 0x127, 0x127, 0x188, 0x18B, 0x13B, 0xC407013A, 0x124,
    0x137, 0x12F, 0x18B, 0x17D, 0x189, 0x189, 0x125, 0x131, 0x13A, 0xC6080183,
    0x182, 0x192, 0x13D, 0x126, 0x122, 0xC107011E, 0x11D, 0x129, 0x12A, 0x13D,
    0x17C, 0x12B, 0x18C, 0x18D, 0x18E, 0x12B, 0x18F, 0x13C, 0x187, 0x13E,
    0x187, 0x187, 0x134, 0x135, 0x18A, 0x128, 0x188, 0x190, 0x141, 0x12C,
    0x186, 0x13F, 0x189, 0x138, 0x139, 0x139, 0x136, 0x12F, 0x12F, 0x12F,
    0x12F, 0x12F, 0x12F, 0x11F, 0x12E, 0xC2070132
};

const u32 StageLayout::backgroundScreenFileIDs[TILESET_COUNT] = {
    0x1CF, 0xC30501DF, 0x1C1, 0x1BE, 0x1CB, 0x214, 0x1D7, 0x215, 0x1D1, 0x20B,
    0x20D, 0x208, 0x1CE, 0x1C5, 0x1C5, 0x20C, 0x20F, 0x1D9, 0xC40501D8, 0x1C2,
    0x1D5, 0x1CD, 0x20F, 0x203, 0x20D, 0x20D, 0x1C3, 0x1CF, 0x1D8, 0xC6060206,
    0x7A5, 0x216, 0x1DB, 0x1C4, 0x1C0, 0xC10501BC, 0x1BB, 0x1C7, 0x1C8, 0x1DB,
    0x202, 0x1C9, 0x210, 0x211, 0x212, 0x1C9, 0x213, 0x1DA, 0x20A, 0x1DC,
    0x20B, 0x20B, 0x1D2, 0x1D3, 0x20E, 0x1C6, 0x20C, 0x214, 0x1DE, 0x1CA,
    0x209, 0x1DD, 0x20D, 0x1D6, 0x1D7, 0x1D7, 0x1D4, 0x1B5, 0x1B6, 0x1B7,
    0x1B8, 0x1B9, 0x1BA, 0x1BD, 0x1CC, 0xC20501D0
};

const u32 StageLayout::foregroundGraphicsFileIDs[TILESET_COUNT] = {
    0x9E, 0xC30900AD, 0x92, 0x8F, 0x9C, 0x100, 0xA6, 0x101, 0xA0, 0xF7,
    0xF7, 0xF5, 0x9D, 0x96, 0x96, 0xF8, 0xFA, 0xA8, 0xC40900A7, 0x93,
    0xA4, 0x7A5, 0xFA, 0xCB, 0xF9, 0xF9, 0x94, 0x9E, 0xA8, 0xC60A00F3,
    0xF2, 0x102, 0x7A5, 0x95, 0x91, 0xA6, 0x8E, 0x98, 0x99, 0xAA,
    0xCA, 0x9A, 0xFB, 0xFC, 0xFD, 0x9A, 0xFE, 0xA9, 0xF7, 0xAB,
    0x95, 0xF4, 0xA1, 0xA2, 0xF4, 0x97, 0xF8, 0xFF, 0xAE, 0x9B,
    0xF6, 0xAC, 0xF1, 0xA5, 0xA6, 0xA6, 0xA3, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xC209009F
};

const u32 StageLayout::foregroundPaletteFileIDs[TILESET_COUNT] = {
    0x152, 0xC30A0161, 0x146, 0x143, 0x150, 0x1A2, 0x15A, 0x1A3, 0x154, 0x199,
    0x199, 0x197, 0x151, 0x14A, 0x14A, 0x19A, 0x19C, 0x15C, 0xC40A015B, 0x147,
    0x158, 0x7A5, 0x19C, 0x17F, 0x19B, 0x19B, 0x148, 0x152, 0x15C, 0xC60B0195,
    0x194, 0x1A4, 0x7A5, 0x149, 0x145, 0x7A5, 0x142, 0x14C, 0x14D, 0x15E,
    0x17E, 0x14E, 0x19D, 0x19E, 0x19F, 0x14E, 0x1A0, 0x15D, 0x199, 0x15F,
    0x149, 0x196, 0x155, 0x156, 0x196, 0x14B, 0x19A, 0x1A1, 0x162, 0x14F,
    0x198, 0x160, 0x193, 0x159, 0x15A, 0x15A, 0x157, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xC20A0153
};

const u32 StageLayout::foregroundScreenFileIDs[TILESET_COUNT] = {
    0x1F0, 0xC3080200, 0x1E4, 0x1E1, 0x1EE, 0x228, 0x1F8, 0x229, 0x1F2, 0x21E,
    0x21E, 0x21B, 0x1EF, 0x1E8, 0x1E8, 0x21F, 0x222, 0x1FA, 0xC40801F9, 0x1E5,
    0x1F6, 0x7A5, 0x221, 0x205, 0x220, 0x220, 0x1E6, 0x1F0, 0x1FA, 0xC6090219,
    0x218, 0x22A, 0x7A5, 0x1E7, 0x1E3, 0x7A5, 0x1E0, 0x1EA, 0x1EB, 0x1FC,
    0x204, 0x1EC, 0x223, 0x224, 0x225, 0x1EC, 0x226, 0x1FB, 0x21D, 0x1FD,
    0x1E7, 0x21A, 0x1F3, 0x1F4, 0x21A, 0x1E9, 0x21F, 0x227, 0x1FF, 0x1ED,
    0x21C, 0x1FE, 0x217, 0x1F7, 0x1F8, 0x1F8, 0x1F5, 0x7A5, 0x7A5, 0x7A5,
    0x7A5, 0x7A5, 0x7A5, 0x7A5, 0x7A5, 0xC20801F1
};

StageLayout::ForegroundSetup StageLayout::foregroundSetups[TILESET_COUNT] = {
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::setupVolcano,
    &StageLayout::setupVolcano, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::setupVolcano, &StageLayout::showForeground,
    &StageLayout::setupVolcano, &StageLayout::setupVolcano, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::setupVolcano, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground,
    &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground, &StageLayout::showForeground
};

void StageLayout::setupVolcano(s32 foregroundID)
{
    OAM::loadFilesToVRAM(SPRITES_VOLCANO);
    if (Stage::getForeground(foregroundID)->screenID == FOREGROUND_VOLCANO
        || Stage::getForeground(foregroundID)->screenID == FOREGROUND_VOLCANO_CLIFF)
        VolcanoEruption::loadResources();
    visiblePlanes = GX_PLANE_ALL;
    volcanoStep = VOLCANO_RUMBLES << 8 | 0x10;
    volcanoTimer = 0;
}

void StageLayout::showForeground(s32 foregroundID)
{
    visiblePlanes = GX_PLANE_ALL;
}

void StageLayout::loadScreens()
{
    s32 playerID = Game::localPlayerID;
    u16* picture = (u16*)Memory::rootHeapPtr->allocate(PICTURE_SIZE, -4);

    // BG1's map has the four quarters of the picture one after the other.
    u16* map = (u16*)G2_GetBG1ScrPtr();
    u32 fileID = NO_FILE;
    const StageScreen* screen = Stage::stageBlocks.backgrounds;
    for (u8 i = 0; i < Stage::stageBlocksElements[StageBlocks::BACKGROUND]; i++, screen++) {
        if (screen->screenID == NO_ID || screen->scrollSpeedY == SCREEN_STANDS)
            continue;
        fileID = backgroundScreenFileIDs[(u8)screen->screenID];
        if (fileID == NO_FILE)
            continue;
        FS::loadFileLZ77(fileID, picture);
        for (u16 row = 0; row < 32; row++) {
            const u16* from = picture + row * PICTURE_ROW;
            u16* to = map + row * 32;
            MIi_CpuCopy16(from, to, 32 * sizeof(u16));
            MIi_CpuCopy16(from + 32, to + 0x400, 32 * sizeof(u16));
            MIi_CpuCopy16(from + HALF_PICTURE, to + 0x800, 32 * sizeof(u16));
            MIi_CpuCopy16(from + HALF_PICTURE + 32, to + 0xC00, 32 * sizeof(u16));
        }
    }

    s32 foregroundID = StageView::getForegroundID(Entrance::spawnEntrance[playerID]->viewID);
    foregrounds[playerID].scrollSpeedY = Stage::getForeground(foregroundID)->scrollSpeedY;
    map = (u16*)G2_GetBG3ScrPtr();
    screen = Stage::stageBlocks.foregrounds;
    for (u8 i = 0; i < Stage::stageBlocksElements[StageBlocks::FOREGROUND]; i++, screen++) {
        u16 screenID = screen->screenID;
        if (screenID == NO_ID)
            continue;
        if (screen->scrollSpeedY != SCREEN_STANDS) {
            fileID = foregroundScreenFileIDs[(u8)screenID];
            if (fileID != NO_FILE) {
                FS::loadFileLZ77(fileID, picture);
                MIi_CpuCopy16(picture, map, PICTURE_SIZE);
            }
        }
        Stage::foregroundScreenIDs[i] = (u8)screenID;

        // The half that the BG will show something else in is kept.
        u16 scrollSpeed = foregrounds[playerID].scrollSpeedY;
        if (scrollSpeed != SCREEN_STANDS && (scrollSpeed & TALL_FUNCTION_MASK) >= TALL_FROM_BOTTOM) {
            if (fileID == NO_FILE) {
                foregrounds[playerID].scrollSpeedY = SCREEN_STANDS;
                continue;
            }
            if (tallScreens[playerID] == NULL)
                tallScreens[playerID] = new u16[HALF_PICTURE];
            map = (u16*)G2_GetBG3ScrPtr();
            if ((scrollSpeed & TALL_FUNCTION_MASK) == TALL_FROM_BOTTOM)
                MIi_CpuCopy16(map + HALF_PICTURE, tallScreens[playerID], HALF_PICTURE * sizeof(u16));
            else
                MIi_CpuCopy16(map, tallScreens[playerID], HALF_PICTURE * sizeof(u16));
        } else if (screenID == FOREGROUND_GRASSLAND) {
            if (tallScreens[playerID] == NULL)
                tallScreens[playerID] = new u16[HALF_PICTURE];
            map = (u16*)G2_GetBG3ScrPtr();
            MIi_CpuCopy16(map + HALF_PICTURE, tallScreens[playerID], HALF_PICTURE * sizeof(u16));
        }
    }
    Memory::deallocate(Memory::rootHeapPtr, picture);
}

static inline void loadToVRAM(const void* palettes, u32 offset, u32 size)
{
    Game::flushDataCache(palettes, 0x400);
    GX_BeginLoadBGExtPltt();
    GX_LoadBGExtPltt(palettes, offset, size);
    GX_EndLoadBGExtPltt();
}

template <class T> static inline void deleteArray(T*& array)
{
    if (array != NULL) {
        delete[] array;
        array = NULL;
    }
}

void StageLayout::loadPalettes()
{
    deleteArray(backgroundPalettes);
    deleteArray(tilesetPalettes);
    deleteArray(foregroundPalettes);
    void* buffer = G2_GetBG2ScrPtr();           // nothing shows it yet
    u16 id = Stage::stageBlocks.backgrounds->paletteID;
    if (id != NO_ID && backgroundPaletteFileIDs[id] != NO_FILE) {
        FS::loadFileLZ77(backgroundPaletteFileIDs[id], buffer);
        loadBackgroundPalettes(id);
        loadToVRAM(buffer, 0x7400, 0x400);
    }
    tilesetPaletteAnimation = 0;
    id = Stage::stageBlocks.tilesets->paletteID;
    if (id != NO_ID && tilesetPaletteFileIDs[id] != NO_FILE) {
        FS::loadFileLZ77(tilesetPaletteFileIDs[id], buffer);
        loadTilesetPalettes(id);
        loadToVRAM(buffer, 0x4400, 0x800);
    }
    id = Stage::stageBlocks.foregrounds->paletteID;
    if (id != NO_ID && foregroundPaletteFileIDs[id] != NO_FILE) {
        FS::loadFileLZ77(foregroundPaletteFileIDs[id], buffer);
        loadForegroundPalettes(id);
        loadToVRAM(buffer, 0x7000, 0x400);
    }
}

// Which have palettes that change, how many colors they are, and in which file. TILESET_COUNT ends a list.
static const u16 foregroundPaletteSizes[2] = { 0xE0, 0xE0 };
static const u16 backgroundPaletteSizes[2] = { 0xE0, 0xE0 };
static const u16 tilesetPaletteSizes[2] = { 0x200, 0x200 };
static const u16 lavaBackgrounds[3] = { PALETTE_LAVA, PALETTE_LAVA_VERTICAL, StageLayout::TILESET_COUNT };
static const u16 snowTilesets[3] = { PALETTE_SNOW, PALETTE_CAVE, StageLayout::TILESET_COUNT };
static const u16 lavaForegrounds[3] = { PALETTE_LAVA, PALETTE_LAVA_VERTICAL, StageLayout::TILESET_COUNT };
static const u32 lavaBackgroundFileIDs[3] = { 0x118, 0x119, NO_FILE };
static const u32 snowTilesetFileIDs[3] = { 0x11A, 0x11A, NO_FILE };
static const u32 lavaForegroundFileIDs[3] = { 0x11B, 0x11C, NO_FILE };

void StageLayout::loadForegroundPalettes(u16 id)
{
    for (u16 i = 0; lavaForegrounds[i] != TILESET_COUNT; i++) {
        if (id == lavaForegrounds[i]) {
            foregroundPalettes = new u16[foregroundPaletteSizes[i]];
            FS::loadFileLZ77(lavaForegroundFileIDs[i], foregroundPalettes);
            return;
        }
    }
}

void StageLayout::loadTilesetPalettes(u16 id)
{
    if (id == PALETTE_LAVA || id == PALETTE_LAVA_VERTICAL)
        tilesetPaletteAnimation = 1;
    if (id == PALETTE_SNOW || id == PALETTE_CAVE)
        tilesetPaletteAnimation = 2;
    for (u16 i = 0; snowTilesets[i] != TILESET_COUNT; i++) {
        if (id == snowTilesets[i]) {
            tilesetPalettes = new u16[tilesetPaletteSizes[i]];
            FS::loadFileLZ77(snowTilesetFileIDs[i], tilesetPalettes);
            for (u16 j = 0; j < 4; j++) {
                glitter[j].timer = 0;
                glitter[j].frame = 0;
            }
            return;
        }
    }
}

void StageLayout::loadBackgroundPalettes(u16 id)
{
    for (u16 i = 0; lavaBackgrounds[i] != TILESET_COUNT; i++) {
        if (id == lavaBackgrounds[i]) {
            backgroundPalettes = new u16[backgroundPaletteSizes[i]];
            FS::loadFileLZ77(lavaBackgroundFileIDs[i], backgroundPalettes);
            return;
        }
    }
}

void StageLayout::loadGraphics()
{
    u16 id = tileset;
    u8* chars = (u8*)G2_GetBG2CharPtr();
    if (id != NO_ID) {
        if (tilesetGraphicsFileIDs[id] != NO_FILE)
            FS::loadFileLZ77(tilesetGraphicsFileIDs[id], chars + 0x3000);
        loadThemeAnimation(id);
    }
    chars = (u8*)G2_GetBG1CharPtr();
    id = Stage::stageBlocks.header->backgroundTheme[0];
    if (id != NO_ID) {
        if (backgroundGraphicsFileIDs[id] != NO_FILE)
            FS::loadFileLZ77(backgroundGraphicsFileIDs[id], chars + 0x9000);
        loadThemeAnimation(id);
    }
    chars = (u8*)G2_GetBG3CharPtr();
    id = Stage::stageBlocks.header->foregroundTheme[0];
    if (id != NO_ID) {
        if (foregroundGraphicsFileIDs[id] != NO_FILE)
            FS::loadFileLZ77(foregroundGraphicsFileIDs[id], chars + 0x4000);
        loadThemeAnimation(id);
    }
}
