// ov005
#include "Game/CorruptedSaveScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/OAM.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"

enum { FILE_DIALOG_PALETTE = 0x75C };
enum { SPRITE_FILES = 0 };                  // what loadFilesToVRAM() has for this
enum { SFX_CURSOR = 0xE5, SFX_ACCEPT = 0xE9, SFX_MESSAGE = 0xEE };

enum { TEXT_FRAMES = 120 };
enum { NAME_LINES = 3 };                    // that the text has room for in its middle

const u32 CorruptedSaveScene::specificSaveMasks[SPECIFIC_SAVE_COUNT] = {
    SAVE_FILE_1, SAVE_FILE_1 << 1, SAVE_FILE_1 << 2, SAVE_MINIGAMES
};
const u32 CorruptedSaveScene::specificSaveStringIDs[SPECIFIC_SAVE_COUNT] = { 1, 2, 3, 4 };

const ObjectProfile CorruptedSaveScene::profile = { CorruptedSaveScene::construct, SCENE_FILE_CORRUPTED, 0x12 };

void CorruptedSaveScene::centerText()
{
    if (lineCount == NAME_LINES)
        return;
    textBox.calculateYOffset(lineCount + textBox.getLineCount() - NAME_LINES);
}

void CorruptedSaveScene::appendSpecificSaveName()
{
    s32 count = 0;
    Font::getFontRenderer()->clearGenericCache(4);
    for (s32 i = 0; i < SPECIFIC_SAVE_COUNT; i++) {
        if (specificSave & specificSaveMasks[i]) {
            u32 stringID = specificSaveStringIDs[i];
            Font::getFontRenderer()->loadAndRenderGenericCache(count, textFile, stringID);
            count++;
        }
    }
    lineCount = count;
}

void CorruptedSaveScene::setMessage(u32 newMessageID)
{
    messageID = newMessageID;
    if (messageID == MESSAGE_ERASE_ALL || messageID == MESSAGE_ERASE_ALL_SURE) {
        dialogSelection = SELECTION_NO;
        textBox.setDialogBox();
    } else {
        textBox.setStandardBox();
    }
    textBox.loadText(textFile, messageID);
}

bool CorruptedSaveScene::eraseSaveData()
{
    bool written = true;
    if (specificSave & SAVE_OPTIONS) {
        written &= Save::createOptionSave(&Save::optionSave);
        if (specificSave == SAVE_OPTIONS)
            return written;
    }
    for (s32 i = 0; i < SAVE_FILE_COUNT; i++) {
        if (specificSave & SAVE_FILE_1 << i)
            written &= Save::createMainSave(i, &Save::mainSave);
    }
    if (specificSave & SAVE_MINIGAMES) {
        Save::clearMGSave(&Save::minigameSave);
        written &= Save::writeMGSave(&Save::minigameSave);
    }
    return written;
}

inline void CorruptedSaveScene::startErasing()
{
    setMessage(MESSAGE_ERASING);
    updateStep = STEP_ERASING;
    delayTimer = TEXT_FRAMES;
    App::sleepControl |= App::WRITING_SAVE;
}

void CorruptedSaveScene::dialogState()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_KEY_LEFT) {
        if (dialogSelection > SELECTION_YES) {
            dialogSelection = SELECTION_YES;
            SND::playSFX(SFX_CURSOR, NULL);
        }
    } else if (keys & PAD_KEY_RIGHT) {
        if (dialogSelection < SELECTION_NO) {
            dialogSelection = SELECTION_NO;
            SND::playSFX(SFX_CURSOR, NULL);
        }
    } else if (keys & PAD_BUTTON_A) {
        SND::playSFX(SFX_ACCEPT, NULL);
        if (dialogSelection != SELECTION_YES) {
            switchScene(SCENE_TITLE, 0);
            updateStep = STEP_ERROR;
        } else if (updateStep == STEP_ASK) {
            updateStep = STEP_ASK_AGAIN;
            setMessage(MESSAGE_ERASE_ALL_SURE);
        } else if (updateStep == STEP_ASK_AGAIN) {
            startErasing();
        }
    }
}

void CorruptedSaveScene::eraseState()
{
    if (eraseSaveData()) {
        u32 others = settings & SAVE_PLAYED;
        if (specificSave == SAVE_OPTIONS && others != 0) {
            updateStep = STEP_OPTIONS_ERASED;
            specificSave = others;
        } else {
            updateStep = STEP_ERASED;
        }
        setMessage(MESSAGE_ERASED);
        delayTimer = TEXT_FRAMES;
        Game::controls[0] = Save::optionSave.controls;
        Game::setSoundMode((OptionSave::Sound)Save::optionSave.soundMode);
    } else {
        setMessage(MESSAGE_WRITE_ERROR);
        updateStep = STEP_ERROR;
    }
    App::sleepControl &= ~App::WRITING_SAVE;
}

void CorruptedSaveScene::promptState()
{
    if (!(Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A))
        return;
    SND::playSFX(SFX_ACCEPT, NULL);
    switch (updateStep) {
    case STEP_BROKEN_PROMPT:
        startErasing();
        break;
    case STEP_ERASED_PROMPT:
        updateStep = STEP_ERROR;
        switchScene(SCENE_TITLE, 0);
        break;
    case STEP_OPTIONS_ERASED_PROMPT:
        if (specificSave == SAVE_PLAYED) {
            setMessage(MESSAGE_BROKEN);
        } else {
            appendSpecificSaveName();
            setMessage(MESSAGE_SOME_BROKEN);
            centerText();
        }
        updateStep = STEP_BROKEN;
        delayTimer = TEXT_FRAMES;
        break;
    default:
        updateStep = (Step)(updateStep + 1);
        break;
    }
}

void CorruptedSaveScene::delayState()
{
    if (delayTimer > 0)
        delayTimer--;
    else
        updateStep = (Step)(updateStep + 1);
}

void CorruptedSaveScene::terminateState()
{
    App::forceDisplayOn();
    App::halt();
}

s32 CorruptedSaveScene::onUpdate()
{
    if (!Game::fader.fadedIn())
        return 1;
    switch (updateStep) {
    case STEP_ERROR:
        updateStep = STEP_TERMINATE;        // once the text is on the screen
        break;
    case STEP_TERMINATE:
        terminateState();
        break;
    case STEP_BROKEN:
    case STEP_ERASING:
    case STEP_ERASED:
    case STEP_OPTIONS_ERASED:
        delayState();
        break;
    case STEP_BROKEN_PROMPT:
    case STEP_ERASED_PROMPT:
    case STEP_OPTIONS_ERASED_PROMPT:
        promptState();
        break;
    case STEP_ERASE:
        eraseState();
        break;
    case STEP_ASK:
    case STEP_ASK_AGAIN:
        dialogState();
        break;
    }
    return 1;
}

s32 CorruptedSaveScene::onRender()
{
    switch (updateStep) {
    case STEP_ASK:
    case STEP_ASK_AGAIN:
        textBox.renderArrows(dialogSelection, 0, 0);
        break;
    case STEP_BROKEN_PROMPT:
    case STEP_ERASED_PROMPT:
    case STEP_OPTIONS_ERASED_PROMPT:
        TextBox::renderAButton(0, 0);
        break;
    default:
        break;
    }
    textBox.renderText(0, 0);
    TextBox::renderOpaqueBox(0, 0, NULL);
    return 1;
}

void CorruptedSaveScene::onCleanupResources()
{
}

s32 CorruptedSaveScene::onDestroy()
{
    FS::unloadFile(textFile);
    FS::Cache::clear();
    Game::fader.enableSubScreenFading();
    softResetEnabled = true;
    return 1;
}

s32 CorruptedSaveScene::onCreate()
{
    GX_SetPower(GX_POWER_ALL_2D3D);
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(GX_VRAM_B | GX_VRAM_C);
    GX_SetBankForBG(GX_VRAM_D);
    GX_SetBankForTexPltt(GX_VRAM_E);
    GX_SetBankForOBJ(GX_VRAM_A);
    GX_SetBankForBGExtPltt(GX_VRAM_G);
    GX_SetBankForOBJExtPltt(GX_VRAM_F);
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    GX_SetOBJVRamModeBmp(0x20);
    NNS_GfdInitFrmTexVramManager(2, true);
    NNS_GfdInitFrmPlttVramManager(0x10000, true);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 5, GX_BG0_AS_3D);
    GX_SetDispSelect(true);
    GX_SetVisiblePlane(GX_PLANE_OBJ);
    Game::visiblePlaneMain = GX_PLANE_OBJ;
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(3);
    G2_SetBG2Priority(1);
    G2_SetBG3Priority(2);

    FS::Cache::activeFileCache = 0;
    OAM::setFilesUnloaded();
    OAM::curTileOffset = 0;
    OAM::loadFilesToVRAM(SPRITE_FILES);
    FS::loadOBJPalette(FILE_DIALOG_PALETTE, 0, true);
    textFile = FS::loadExtFile(Font::getScriptFileID(Font::SCRIPT_ERROR));
    textBox.setDefaultBox();
    textBox.loadSingleplayerDialogOptions();

    u8 message = settings;
    specificSave = settings & SAVE_PLAYED;
    switch (message) {
    case MESSAGE_BROKEN:
        updateStep = STEP_BROKEN;
        delayTimer = TEXT_FRAMES;
        if (specificSave != SAVE_PLAYED) {
            message = MESSAGE_SOME_BROKEN;
            appendSpecificSaveName();
        }
        break;
    case MESSAGE_SOME_BROKEN:
        updateStep = STEP_BROKEN;
        delayTimer = TEXT_FRAMES;
        appendSpecificSaveName();
        break;
    case MESSAGE_OPTIONS_BROKEN:
        updateStep = STEP_BROKEN;
        delayTimer = TEXT_FRAMES;
        specificSave = SAVE_OPTIONS;
        break;
    case MESSAGE_ERASE_ALL:
        updateStep = STEP_ASK;
        specificSave = SAVE_ALL;
        break;
    default:
        updateStep = STEP_ERROR;
        break;
    }
    setMessage(message);
    if (message == MESSAGE_SOME_BROKEN)
        centerText();
    SND::playSFX(SFX_MESSAGE, NULL);
    Game::fader.disableSubScreenFading();
    softResetEnabled = false;
    return 1;
}

CorruptedSaveScene::~CorruptedSaveScene()
{
}

CorruptedSaveScene::CorruptedSaveScene()
{
}

Object* CorruptedSaveScene::construct()
{
    return new CorruptedSaveScene;
}
