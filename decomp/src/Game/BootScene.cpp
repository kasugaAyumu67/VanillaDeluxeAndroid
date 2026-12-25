// ov001
#include "Game/BootScene.hpp"
#include "Game/CorruptedSaveScene.hpp"
#include "Game/Game.hpp"
#include "Game/Task.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/TileText.hpp"
#include "Math/Math.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

enum { SFX_CURSOR = 0xE5, SFX_LOGO = 0xE8 };

enum { LOGO_FRAMES = 120, BLINK_FRAMES = 16, ACCEPT_FRAMES = 32 };
enum { MESSAGE_FRAMES = 120, MESSAGE_PAUSE_FRAME = 60, AFTER_FRAMES = 60 };
enum { LOAD_PRIORITY = 15, LOAD_STACK_SIZE = 0x1000 };

#define ERASE_KEYS (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y | PAD_BUTTON_L | PAD_BUTTON_R)
#define ACCEPT_KEYS (PAD_BUTTON_A | PAD_BUTTON_START)

// The choices, in tiles.
enum { SCREEN_WIDTH = 32, CHOICE_ROW = 19, CHOICE_WIDTH = 16 };
#define CHOICE_PALETTE 0x1000
#define CHOSEN_PALETTE 0x2000

// And where they can be touched, in pixels.
enum { TOUCH_WIDTH = 80, TOUCH_HEIGHT = 32, TOUCH_TOP = 152, TOUCH_YES_LEFT = 40, TOUCH_NO_LEFT = 136 };

bool BootScene::loaded;

const ObjectProfile BootScene::profile = { BootScene::construct, SCENE_BOOT, 7 };

inline void BootScene::noteResult(u32 result, u32 save)
{
    if (result == Save::SUCCESS)
        goodSaves |= save;
    else if (result == Save::BACKUP_BROKEN)
        brokenSaves |= save;
    else
        unreadableSaves |= save;
}

void BootScene::readSaves()
{
    u32* results = &goodSaves;
    for (s32 i = 0; i < 5; i++)
        results[i] = 0;
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        u32 save = CorruptedSaveScene::SAVE_FILE_1 << i;
        u32 result = Save::readMainSave(i, &Save::mainSave);
        if (result != Save::BOTH_BROKEN)
            noteResult(result, save);
        else if (Save::createMainSave(Save::optionSave.activeSlot, &Save::mainSave))    // i was probably meant
            goodSaves |= save;
        else
            unwritableSaves |= save;
    }
    u32 result = Save::readMGSave(&Save::minigameSave);
    if (result != Save::BOTH_BROKEN)
        noteResult(result, CorruptedSaveScene::SAVE_MINIGAMES);
    else if (Save::createMGSave())
        goodSaves |= CorruptedSaveScene::SAVE_MINIGAMES;
    else
        unwritableSaves |= CorruptedSaveScene::SAVE_MINIGAMES;
    result = Save::readOptionSave(&Save::optionSave);
    if (result != Save::BOTH_BROKEN)
        noteResult(result, CorruptedSaveScene::SAVE_OPTIONS);
    else if (Save::generateOptionSave())
        goodSaves |= CorruptedSaveScene::SAVE_OPTIONS;
    else
        unwritableSaves |= CorruptedSaveScene::SAVE_OPTIONS;
}

void BootScene::drawChoices()
{
    for (s32 i = 0; i < CHOICE_COUNT; i++) {
        u16 palette = i == choice && blinkTimer == 0 ? CHOSEN_PALETTE : CHOICE_PALETTE;
        u16* cells = (u16*)G2S_GetBG1ScrPtr() + CHOICE_ROW * SCREEN_WIDTH + i * CHOICE_WIDTH;
        for (s32 x = 0; x < CHOICE_WIDTH; x++) {
            for (s32 y = 0; y < 4; y++) {
                u16& cell = cells[y * SCREEN_WIDTH + x];
                cell = palette + (cell & 0x3FF);
            }
        }
    }
}

// The next scene comes out of the dark.
static inline void startFromBlack()
{
    Game::fader.unk5C4 = 0;
    Game::fader.targetBrightness = -16;
}

inline void BootScene::switchToNextScene()
{
    if (unreadableSaves != 0) {
        switchToFileCorruptedScene(CorruptedSaveScene::MESSAGE_READ_ERROR);
    } else if (unwritableSaves != 0) {
        switchToFileCorruptedScene(CorruptedSaveScene::MESSAGE_WRITE_ERROR);
    } else if (brokenSaves != 0) {
        if (brokenSaves & CorruptedSaveScene::SAVE_OPTIONS)
            switchToFileCorruptedScene(brokenSaves | CorruptedSaveScene::MESSAGE_OPTIONS_BROKEN);
        else
            switchToFileCorruptedScene(brokenSaves | CorruptedSaveScene::MESSAGE_BROKEN);
    } else {
        Game::controls[0] = Save::optionSave.controls;
        Game::setSoundMode((OptionSave::Sound)Save::optionSave.soundMode);
        if (Input::getHeldKeys(Input::localConsoleID) == ERASE_KEYS)
            switchToFileCorruptedScene(CorruptedSaveScene::MESSAGE_ERASE_ALL);
        else
            switchScene(SCENE_TITLE, 0);
    }
    startFromBlack();
}

static inline bool isTouched(s32 left)
{
    const Touch::State& touch = Touch::consoles[Touch::localConsoleID];
    return (u8)(touch.x - left) < TOUCH_WIDTH && (u8)(touch.y - TOUCH_TOP) < TOUCH_HEIGHT;
}

inline void BootScene::choose(u8 newChoice)
{
    if (choice == newChoice)
        blinkTimer = BLINK_FRAMES;
    choice = newChoice;
    drawChoices();
    SND::playSFX(SFX_CURSOR, NULL);
}

inline void BootScene::acceptYes()
{
    step = step == ASK ? BEGIN_ASKING_AGAIN : BEGIN_MESSAGE;
}

inline void BootScene::updateQuestion()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    bool touched = Touch::isPressed(Touch::consoles[Touch::localConsoleID]);
    if (!touched && !(keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT | ACCEPT_KEYS)))
        return;
    if ((touched && isTouched(TOUCH_YES_LEFT)) || keys & PAD_KEY_LEFT) {
        choose(CHOICE_YES);
        if (isTouched(TOUCH_YES_LEFT)) {
            delay = ACCEPT_FRAMES;
            acceptYes();
        }
    } else if ((touched && isTouched(TOUCH_NO_LEFT)) || keys & PAD_KEY_RIGHT) {
        choose(CHOICE_NO);
        if (isTouched(TOUCH_NO_LEFT)) {
            delay = ACCEPT_FRAMES;
            step = ANSWERED_NO;
        }
    } else if (keys & ACCEPT_KEYS) {
        blinkTimer = BLINK_FRAMES;
        delay = ACCEPT_FRAMES;
        drawChoices();
        SND::playSFX(SFX_CURSOR, NULL);
        if (choice == CHOICE_YES)
            acceptYes();
        else
            step = ANSWERED_NO;
    }
}

static inline void hideQuestion()
{
    GXS_SetVisiblePlane((GXS_GetVisiblePlane() & ~(GX_PLANE_BG0 | GX_PLANE_BG1)) | GX_PLANE_BG2);
}

s32 BootScene::onUpdate()
{
    s32 frames = Game::vblanksPerFrame;
    Math::tick(timer);
    if (!loaded) {
        loaded = Game::taskCleanup();
        if (!loaded)
            return 1;
        TileText::initialize();
    }
    if (!Game::fader.fadedIn())
        return 1;
    if (blinkTimer != 0) {
        blinkTimer -= frames;
        if (blinkTimer == 0)
            drawChoices();
    }
    if (delay != 0) {
        delay -= frames;
        return 1;
    }
    switch (step) {
    case WAIT:
    case WAIT_ERASED:
        if (timer == 0) {
            readSaves();
            switchToNextScene();
        }
        break;
    case ASK:
    case ASK_AGAIN:
        updateQuestion();
        break;
    case BEGIN_ASKING_AGAIN:
        choice = CHOICE_NO;
        drawChoices();
        step = ASK_AGAIN;
        break;
    case BEGIN_MESSAGE:
        G2S_SetBG1Control(GX_BGCNT(0, 0, 2, 6, 0));
        messageTimer = MESSAGE_FRAMES;
        step = SHOW_MESSAGE;
        break;
    case SHOW_MESSAGE:
        if (messageTimer != 0) {
            messageTimer -= frames;
            if (messageTimer != MESSAGE_PAUSE_FRAME && messageTimer == 0) {
                hideQuestion();
                timer = AFTER_FRAMES;
                step = WAIT_ERASED;
            }
        }
        break;
    case ANSWERED_NO:
        hideQuestion();
        timer = AFTER_FRAMES;
        step = WAIT;
        break;
    case ERASE:
        timer -= frames;
        if (timer == 0) {
            if (Save::resetSaves()) {
                startFromBlack();
                switchScene(SCENE_TITLE, 0);
            } else {
                step = FAILED;
            }
        }
        break;
    }
    return 1;
}

s32 BootScene::onRender()
{
    return 1;
}

void BootScene::onCleanupResources()
{
}

s32 BootScene::onDestroy()
{
    return 1;
}

s32 BootScene::onCreate()
{
    Game::fader.setupSceneFading(Fader::FADE_ONLY, true, false);
    if (App::getBootScene() == App::BOOT_FIRST) {
        disableVRAMBanks();
        GX_SetBankForBG(GX_VRAM_A);
        GX_SetBankForOBJ(GX_VRAM_B);
        GX_SetBankForSubBG(GX_VRAM_C);
        GX_SetBankForSubOBJ(GX_VRAM_D);
        GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
        GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
        GXS_SetGraphicsMode(0);
        GX_SetBGScrOffset(1);
        GX_SetPower(GX_POWER_ALL_2D3D);
        GX_DispOn();
        GXS_DispOn();

        G2_SetBG0Priority(1);
        G2_SetBG0Control(GX_BGCNT(0, 0, 0x17, 0, 0));
        G2_BG0Mosaic(false);
        G2_SetBG0Offset(0, 0);
        MI_UncompressLZ16(logoTiles, G2_GetBG0CharPtr());
        GX_LoadBGPltt(logoPalette, 0, sizeof(logoPalette));
        MI_UncompressLZ16(logoScreen, G2_GetBG0ScrPtr());
        G2_SetBG3Priority(0);
        G2_SetBG3Control(GX_BGCNT(0, 0, 0x11, 0, 0));
        G2_BG3Mosaic(false);
        G2_SetBG3Offset(0, 0);

        // The offsets are those of the main screen; the other's were probably meant.
        G2S_SetBG0Priority(0);
        G2S_BG0Mosaic(false);
        G2S_SetBG0Control(GX_BGCNT(0, 0, 0, 6, 0));
        G2_SetBG0Offset(0, 0);
        G2S_SetBG1Priority(0);
        G2S_BG1Mosaic(false);
        G2S_SetBG1Control(GX_BGCNT(0, 0, 1, 6, 0));
        G2_SetBG1Offset(0, 0);
        G2S_SetBG2Priority(0);
        G2S_BG2Mosaic(false);
        G2S_SetBG2Control(GX_BGCNT(0, 0, 3, 4, 0));
        G2_SetBG2Offset(0, 0);
        MI_UncompressLZ16(questionTiles, G2S_GetBG2CharPtr());
        GXS_LoadBGPltt(questionPalette, 0, sizeof(questionPalette));
        MI_UncompressLZ16(questionScreen, G2S_GetBG2ScrPtr());
        Game::visiblePlaneMain = GX_PLANE_BG0;
        GXS_SetVisiblePlane(GX_PLANE_BG2);
    }
    timer = App::getBootScene() == App::BOOT_FIRST ? LOGO_FRAMES : 0;
    step = WAIT;
    blinkTimer = 0;
    delay = 0;
    Game::setFrameLength(1);
    if (App::getBootScene() == App::BOOT_FIRST) {
        SND::loadMenuSounds(-1);
        SND::playSFX(SFX_LOGO, NULL);
    }
    loaded = Game::runTask((void (*)(void*))App::initBoot, NULL, LOAD_PRIORITY, NULL, LOAD_STACK_SIZE);
    if (App::getBootScene() == App::BOOT_FIRST)
        Game::fader.setDark();
    return 1;
}

Object* BootScene::construct()
{
    return new BootScene;
}
