#include "Game/ErrorScreen.hpp"
#include "Entity/Process.hpp"
#include "Game/BuildTime.hpp"
#include "Nitro/Card.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pad.hpp"
#include "System/App.hpp"
#include "System/Heap.hpp"

const u16 ErrorScreen::fontColors[3] = { 0, 0, 32767 };

#define PAD_BUTTON_DEBUG 0x2000             // only development consoles have it
#define PALETTE_A 13
#define PALETTE_B 14
#define STACK_DUMP_SIZE 0x160
#define SCREEN_SIZE 0x800
#define SPACE_TILE 0x7F
#define FONT_OFFSET 0x400                   // to the first character, the space
#define COLOR_BLUE GX_RGB(0, 0, 31)

namespace ErrorScreen {

enum Step {
    WAIT_FIRST_KEYS,
    RELEASE_FIRST_KEYS,
    WAIT_SECOND_KEYS,
    RELEASE_SECOND_KEYS,
    WAIT_THIRD_KEYS,
    START,
    SHOW
};

const char registerNames[] = "CPS" "R00" "R01" "R02" "R03" "R04" "R05" "R06" "R07" "R08" "R09" "R10" "R11" "R12"
    "SP " "LR " "PC4" "SPs";

u8 step;
u32 keys;
u32 programCounter;
u16* subScreen;
u16* mainScreen;
u32 stackPointer;
const char* assertFile;
const char* assertMessage;
u32 assertLine;

static inline u16* at(u16* screen, u32 column, u32 row)
{
    return screen + row * 32 + column;
}

static inline void setBackdrop(u32 palettes)
{
    *(volatile u16*)palettes = COLOR_BLUE;
    *(volatile u16*)(palettes + 12 * sizeof(u16)) = COLOR_BLUE;
}

void show()
{
    OS_DisableIrq();
    while (true)
        update();
}

void update()
{
    u8 next = step;
    u32 held = PAD_Read() & 0x3FF;
    u32 pressed = held & (held ^ keys);
    keys = held;

    switch (next) {
    case WAIT_FIRST_KEYS:
        if (pressed & PAD_BUTTON_DEBUG)
            next = START;
        if (held == (PAD_BUTTON_L | PAD_BUTTON_R | PAD_KEY_LEFT | PAD_BUTTON_A))
            next++;
        break;
    case RELEASE_FIRST_KEYS:
    case RELEASE_SECOND_KEYS:
        if (held == 0)
            next++;
        break;
    case WAIT_SECOND_KEYS:
        if (held & ~(PAD_BUTTON_B | PAD_KEY_DOWN))
            next = WAIT_FIRST_KEYS;
        else if (held == (PAD_BUTTON_B | PAD_KEY_DOWN))
            next++;
        break;
    case WAIT_THIRD_KEYS:
        if (held & ~(PAD_BUTTON_SELECT | PAD_BUTTON_START))
            next = WAIT_FIRST_KEYS;
        else if (held == (PAD_BUTTON_SELECT | PAD_BUTTON_START))
            next++;
        break;
    case START:
        setup();
        printState();
        next++;
        // fall through
    case SHOW:
        printState();
        printStack();
        // Select, a direction and A look for damage in one of the heaps.
        if ((held & PAD_BUTTON_SELECT) && (pressed & PAD_BUTTON_A) && OS_GetProcMode() == OS_PROCMODE_SYS) {
            if (held & PAD_KEY_LEFT)
                Memory::rootHeapPtr->test();
            else if (held & PAD_KEY_RIGHT)
                Memory::gameHeapPtr->test();
            else if (held & PAD_KEY_UP)
                Memory::currentHeapPtr->test();
        }
        break;
    }
    waitVBlank();
    step = next;
}

void waitVBlank()
{
    while (REG_VCOUNT >= GX_LCD_HEIGHT) {
    }
    while (REG_VCOUNT < GX_LCD_HEIGHT) {
    }
}

void setup()
{
    App::initGraphics();
    REG_POWCNT1 |= 1;
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetBankForBG(GX_VRAM_G);
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetVisiblePlane(GX_PLANE_BG1);
    GXS_SetVisiblePlane(GX_PLANE_BG1);
    REG_BG1CNT = (REG_BG1CNT & 0x43) | 0x400;           // the entries come 0x2000 behind the characters
    REG_DB_BG1CNT = (REG_DB_BG1CNT & 0x43) | 0x400;
    MI_UncompressLZ16(font, (u8*)G2_GetBG1CharPtr() + FONT_OFFSET);
    MI_UncompressLZ16(font, (u8*)G2S_GetBG1CharPtr() + FONT_OFFSET);
    GX_LoadBGPltt(palettes, PALETTE_A * 32, sizeof(palettes));
    GXS_LoadBGPltt(palettes, PALETTE_A * 32, sizeof(palettes));
    setBackdrop(GX_PLTT);
    setBackdrop(GXS_PLTT);
    mainScreen = (u16*)G2_GetBG1ScrPtr();
    subScreen = (u16*)G2S_GetBG1ScrPtr();
    clear();
    GX_DispOn();
    GXS_DispOn();
}

void clear()
{
    u16* sub = subScreen;
    fill(SPACE_TILE << 16 | SPACE_TILE, mainScreen, SCREEN_SIZE);
    fill(SPACE_TILE << 16 | SPACE_TILE, sub, SCREEN_SIZE);
}

void fill(u32 value, void* to, u32 size)
{
    MIi_CpuClearFast(value, to, size);
}

void printState()
{
    u16* screen = mainScreen;
    TextStyle style = { PALETTE_A << 12, PALETTE_A << 12 };
    print(&style, screen, BuildTime::text);
    if (CARD_IsPulledOut()) {
        print(&style, at(screen, 4, 10), "GAME CARD is pulled out");
        return;
    }

    s32 list = Game::currentExecutingProcessList;
    if (list != LIST_NONE && list < LIST_RENDER + 1)
        printf(&style, at(screen, 0, 6), "LoopProc %1u:%s", list,
               ProcessManager::getProcessListName((ProcessListType)list));
    u16 objectID = 0xFFFF;
    if (Game::currentProcessNode == NULL)
        objectID = Base::debugObjectID;
    else if (Game::currentProcessNode->base != NULL)
        objectID = Game::currentProcessNode->base->id;
    if (objectID != 0xFFFF)
        printf(&style, at(screen, 0, 7), "ProfName[%d]Step[%u]", objectID, Base::debugProfileStep);

    const ExceptionContext* context = (const ExceptionContext*)App::exceptionContext;
    if (context != NULL) {
        for (u32 i = 0; i < ExceptionContext::REGISTER_COUNT; i++)
            printf(&style, at(screen, 20, 2 + i), "%.3s:%08X", &registerNames[i * 3], context->registers[i]);
        context = (const ExceptionContext*)App::exceptionContext;
        printf(&style, at(screen, 20, 20), "SPSR%08X", context->spsr);
        printf(&style, at(screen, 20, 21), "CP15%08X", context->cp15);
    } else {
        printf(&style, at(screen, 20, 16), "SP  %08X", stackPointer);
        printf(&style, at(screen, 20, 18), "PC4 %08X", programCounter);
    }
    if (assertFile != NULL) {
        printf(&style, at(screen, 0, 18), "%s:%u", assertFile, assertLine);
        print(&style, at(screen, 0, 19), assertMessage);
    }

    const OSThread* thread = OSi_ThreadInfo.current;
    printf(&style, at(screen, 0, 2), "ID:%u mode:%02x", thread->id, OS_GetProcMode());
    printf(&style, at(screen, 0, 3), "S:%08x-%08x", thread->stackTop, thread->stackBottom);
    u32 status = OS_GetIrqStackStatus();
    if (status != 0) {
        printf(&style, at(screen, 0, 4), "IrqStkErr%u", status);
        return;
    }
    status = 0;
    for (thread = OSi_ThreadInfo.list; thread != NULL; thread = thread->next) {
        status = OS_GetStackStatus(thread);
        if (status != 0)
            break;
    }
    if (thread != NULL)
        printf(&style, at(screen, 0, 4), "StkErr%u:%u:%x", status, thread->id, thread->stackWarningOffset);
}

void printStack()
{
    u16* screen = subScreen;
    TextStyle style = { PALETTE_A << 12, PALETTE_A << 12 };
    const ExceptionContext* context = (const ExceptionContext*)App::exceptionContext;
    u32 sp = context != NULL ? context->registers[ExceptionContext::SP] : stackPointer;
    printf(&style, at(screen, 0, 1), "SP = %08X", sp);
    if (isMemory(sp, sizeof(u32)))
        printMemory(at(screen, 0, 2), sp, STACK_DUMP_SIZE);
}

void printMemory(u16* screen, u32 address, u32 size)
{
    u32 end = address + (size & ~3);
    u16 tileFlags = PALETTE_A << 12;
    TextStyle style = { tileFlags, tileFlags };
    for (u32 word = address & ~3; word < end; word += sizeof(u32)) {
        if (!isMemory(word, sizeof(u32)))
            break;
        style.tileFlags = tileFlags;
        printf(&style, screen, "%08x", *(const u32*)word);
        tileFlags ^= (PALETTE_A ^ PALETTE_B) << 12;
        screen += 8;
    }
}

bool isMemory(u32 address, u32 size)
{
    u32 end = address + size;
    u32 dtcm = OS_GetDTCMAddress();
    u32 mainEnd = OSi_MainExArenaEnabled ? 0x027E0000 : 0x023FF000;
    if (address >= OS_MAIN_MEMORY && end <= mainEnd)
        return true;
    return address >= dtcm && end <= dtcm + OS_DTCM_SIZE;
}

void printf(const TextStyle* style, u16* screen, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(screen, style->tileFlags, format, args);
    va_end(args);
}

void print(const TextStyle* style, u16* screen, const char* text)
{
    print(screen, style->tileFlags, text);
}

void vprintf(u16* screen, u16 tileFlags, const char* format, va_list args)
{
    char text[0x81];
    OS_VSNPrintf(text, sizeof(text), format, args);
    print(screen, tileFlags, text);
}

void print(u16* screen, u16 tileFlags, const char* text)
{
    for (; *text != '\0'; text++)
        printChar(screen++, tileFlags, *text);
}

void printChar(u16* screen, u16 tileFlags, char character)
{
    *screen = tileFlags + character;
}

}
