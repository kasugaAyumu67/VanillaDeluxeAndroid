// ov052
#include "VS/VSResultScene.hpp"
#include "Game/Game.hpp"
#include "Game/LoadingAnimation.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/UI.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Sound/SND.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Touch.hpp"
#include "VS/VSMenuScene.hpp"
#include "VS/VSStage.hpp"
#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/View.hpp"
#endif


#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9

#define FILE_SPRITE_TILES_MAIN 0xC903
#define FILE_TILES 0xC904
#define FILE_PALETTES 0xC905
#define FILE_WINNER_PALETTES 0xC907
#define FILE_PALETTES_MAIN 0xC908
#define FILE_BACK_SCREEN 0xC909
#define FILE_SPRITE_PALETTES 0xC90A
#define FILE_SPRITE_PALETTES_MAIN 0xC90B
#define FILE_BOXES 0xC917
#define FILE_LAYOUT 0xC918
#define FILE_LOSER_LAYOUT 0xC919
#define FILE_SPRITE_TILES 0xC91A
#define FILE_WINNER_LAYOUT 0xC91B
#define FILE_TILES_MAIN 0xC921
#define FILE_LOSER_FLAG_SCREEN 0xC922
#define FILE_WINNER_FLAG_SCREEN 0xC923
#define FILE_BACK_SCREEN_MAIN 0xC924
#define FILE_LOSER_WORD_SCREEN 0xC925
#define FILE_LUIGI_LOSES_SCREEN 0xC926
#define FILE_MARIO_LOSES_SCREEN 0xC927
#define FILE_WINNER_WORD_SCREEN 0xC928
#define FILE_MARIO_WINS_SCREEN 0xC929
#define FILE_LUIGI_WINS_SCREEN 0xC92A

#define SPRITE_TILES_MAIN (GX_VRAM_OBJ + 0x1A000)

#define MARKER_FANFARE_OVER 0
#define MUSIC_FADE_FRAMES 30

#define START_FRAMES 60
#define LEAVE_FRAMES 30
#define PRESS_FRAMES 3                  // and pixels
#define BUTTON_AWAY FX32(256)

#define PALETTE_SIZE (16 * sizeof(u16))
#define PALETTE(number) (void*)(GX_PLTT + (number) * PALETTE_SIZE)
#define PALETTE_SUB(number) (void*)(GXS_PLTT + (number) * PALETTE_SIZE)
#define PALETTE_CYCLED 10               // the one whose colors change behind the winner
#define PALETTE_LOSER 11                // what is there for the loser

#define LETTERS_FRAMES 8
#define LETTERS_PAUSE 180
#define COLORS_FRAMES 6

// The large word in the map of BG1.
enum {
    MAP_WIDTH = 32,
    WINNER_WORD = MAP_WIDTH,
    LOSER_WORD = 19 * MAP_WIDTH,
    WORD_SIZE = 4 * MAP_WIDTH,
    TILE_WITHOUT_PALETTE = 0xFFF,
    FIRST_WINNER_PALETTE = 2,
    LAST_WINNER_PALETTE = 5
};

enum ButtonPalette { PALETTE_SELECTED, PALETTE_NOT_SELECTED, PALETTE_PRESSED, PALETTE_NOT_SELECTED_CHILD };

const u8 VSResultScene::backgroundPalettes[BUTTON_COUNT * 2] = {
    5 * PALETTE_SIZE, 2 * PALETTE_SIZE, 1 * PALETTE_SIZE, 3 * PALETTE_SIZE
};
const u8 VSResultScene::loserLetterPalettes[6] = { 6, 7, 8, 9, 8, 7 };

s32 VSResultScene::winnerOwnObjects[3] = { 0, 1, 2 };
s32 VSResultScene::winnerOtherObjects[2] = { 3, 4 };
s32 VSResultScene::loserOtherObjects[3] = { 0, 1, 2 };
s32 VSResultScene::loserOwnObjects[2] = { 3, 4 };
GXOamAttr* VSResultScene::largeMarioCoins[3] = { largeMarioCoin1, largeMarioCoin2, largeMarioCoin3 };
GXOamAttr* VSResultScene::largeLuigiCoins[3] = { largeLuigiCoin1, largeLuigiCoin2, largeLuigiCoin3 };
GXOamAttr* VSResultScene::smallMarioCoins[3] = { smallMarioCoin1, smallMarioCoin2, smallMarioCoin3 };
GXOamAttr* VSResultScene::smallLuigiCoins[3] = { smallLuigiCoin1, smallLuigiCoin2, smallLuigiCoin3 };

s32 VSResultScene::winner;

void VSResultScene::awaitOther()
{
    if (!Net::checkMarker(MARKER_FANFARE_OVER))
        return;
    Net::clearMarker(MARKER_FANFARE_OVER);
    canChoose = true;
    SND::playBGM(BGM_VS_FAN_LOOP, false);
    musicFunction = NULL;
}

void VSResultScene::awaitFanfare()
{
    if (!SND::isBGMStopped())
        return;
    Net::setMarker(MARKER_FANFARE_OVER);
    musicFunction = &VSResultScene::awaitOther;
}

void VSResultScene::updateLoserColors()
{
    lettersTimer--;
    if (lettersTimer >= 0)
        return;
    lettersStep++;
    if (lettersStep == (s32)sizeof(loserLetterPalettes)) {
        lettersStep = 0;
        lettersTimer = LETTERS_PAUSE;
    }
    else {
        lettersTimer = LETTERS_FRAMES;
    }

    u8 palette = loserLetterPalettes[lettersStep];
    u16* tile = (u16*)G2_GetBG1ScrPtr() + LOSER_WORD;
    for (u16* end = tile + WORD_SIZE; tile != end; tile++)
        *tile = (*tile & TILE_WITHOUT_PALETTE) | palette << 12;
}

void VSResultScene::updateWinnerColors()
{
    lettersTimer--;
    if (lettersTimer < 0) {
        if (lettersStep == LAST_WINNER_PALETTE)
            lettersStep = FIRST_WINNER_PALETTE;
        else
            lettersStep++;
        lettersTimer = LETTERS_FRAMES;
        u16* tiles = (u16*)G2_GetBG1ScrPtr() + WINNER_WORD;
        for (s32 i = 0; i < WORD_SIZE; i++)
            tiles[i] = (tiles[i] & TILE_WITHOUT_PALETTE) | lettersStep << 12;
    }

    colorsTimer--;
    if (colorsTimer < 0) {
        if (colorsStep == WINNER_PALETTE_COUNT - 1)
            colorsStep = 0;
        else
            colorsStep++;
        colorsTimer = COLORS_FRAMES;
        MIi_CpuCopy32(winnerPalettes + colorsStep * PALETTE_SIZE, PALETTE(PALETTE_CYCLED), PALETTE_SIZE);
    }
}

void VSResultScene::colorBackground(s32 button)
{
    if (state == LEAVING)
        button += BUTTON_COUNT;
    MIi_CpuCopy32((void*)(GXS_PLTT + backgroundPalettes[button]), PALETTE_SUB(0), PALETTE_SIZE);
}

void VSResultScene::renderLeaving()
{
    renderChoosing();
}

void VSResultScene::renderButtonComesUp()
{
    renderChoosing();
}

void VSResultScene::renderButtonGoesDown()
{
    renderChoosing();
}

static inline void drawCoins(const s32* objects, GXOamAttr** pictures, u8 count)
{
    UI::draw(objects[count - 1], pictures[count - 1], 0, 0, 0);
}

void VSResultScene::renderChoosing()
{
    text.draw();
    if (winner == player) {
        if (vsCharacters[player] == MARIO) {
            drawCoins(winnerOwnObjects, largeMarioCoins, VSMenuScene::wins[player]);
            if (VSMenuScene::wins[player ^ 1] != 0)
                drawCoins(winnerOtherObjects, smallLuigiCoins, VSMenuScene::wins[player ^ 1]);
        }
        else {
            drawCoins(winnerOwnObjects, largeLuigiCoins, VSMenuScene::wins[player]);
            if (VSMenuScene::wins[player ^ 1] != 0)
                drawCoins(winnerOtherObjects, smallMarioCoins, VSMenuScene::wins[player ^ 1]);
        }
    }
    else {
        if ((vsCharacters[player] ^ 1) == MARIO) {
            drawCoins(loserOtherObjects, smallMarioCoins, VSMenuScene::wins[player ^ 1]);
            if (VSMenuScene::wins[player] != 0)
                drawCoins(loserOwnObjects, largeLuigiCoins, VSMenuScene::wins[player]);
        }
        else {
            drawCoins(loserOtherObjects, smallLuigiCoins, VSMenuScene::wins[player ^ 1]);
            if (VSMenuScene::wins[player] != 0)
                drawCoins(loserOwnObjects, largeMarioCoins, VSMenuScene::wins[player]);
        }
    }

    u8 otherPalette = Game::localPlayerID != 0 ? PALETTE_NOT_SELECTED_CHILD : PALETTE_NOT_SELECTED;
    u8 continuePalette, quitPalette;
    if (button == BUTTON_CONTINUE) {
        continuePalette = buttonPalette;
        quitPalette = otherPalette;
    }
    else {
        continuePalette = otherPalette;
        quitPalette = buttonPalette;
    }
#ifdef NSMB_PC
    if (!canChoose)
        return;
    PC_message = winner == player ? PC_MESSAGE_WON : PC_MESSAGE_LOST;
    PCHud piece(PC_HUD_RESULT_BUTTONS);
#endif
    UI::drawSub(BUTTON_CONTINUE, continueButton, continuePalette, buttonPositions[BUTTON_CONTINUE].x >> 12,
                buttonPositions[BUTTON_CONTINUE].y >> 12);
    UI::drawSub(BUTTON_QUIT, quitButton, quitPalette, buttonPositions[BUTTON_QUIT].x >> 12,
                buttonPositions[BUTTON_QUIT].y >> 12);
}

void VSResultScene::renderButtonsEntering()
{
    renderChoosing();
}

void VSResultScene::renderStarting()
{
}

s32 VSResultScene::onRender()
{
    static Function functions[STATE_COUNT] = {
        &VSResultScene::renderStarting,
        &VSResultScene::renderButtonsEntering,
        &VSResultScene::renderChoosing,
        &VSResultScene::renderButtonGoesDown,
        &VSResultScene::renderButtonComesUp,
        &VSResultScene::renderLeaving
    };
    Touch::updatePlayers();
    (this->*functions[state])();
    return 1;
}

void VSResultScene::updateLeaving()
{
    if (timer != 0) {
        timer--;
        return;
    }
    if (button == BUTTON_CONTINUE) {
        switchScene(SCENE_VS_MENU, 0);
        SND::stopBGM(MUSIC_FADE_FRAMES);
        return;
    }
    if (Wifi::isChild())
        Game::controls[0] = Game::controls[1];      // its own again
    Net::stopConnection();
    if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT)
        StopScreen::show();
    switchScene(SCENE_TITLE, 0);
    SND::stopBGM(MUSIC_FADE_FRAMES);
}

void VSResultScene::updateButtonComesUp()
{
    fx32 depth = frameTimer << 12;
    buttonPositions[button].x = depth;
    buttonPositions[button].y = depth;
    frameTimer--;
    if (frameTimer == 0) {
        state = LEAVING;
        timer = LEAVE_FRAMES;
    }
}

void VSResultScene::updateButtonGoesDown()
{
    fx32 depth = (PRESS_FRAMES - frameTimer) << 12;
    buttonPositions[button].x = depth;
    buttonPositions[button].y = depth;
    frameTimer--;
    if (frameTimer == 0) {
        state = BUTTON_COMES_UP;
        frameTimer = PRESS_FRAMES;
    }
}

void VSResultScene::updateChoosing()
{
    u8 oldState = state;
    u8 oldButton = button;
    if (Touch::isPlayerPressed(0)) {
        s32 box = UI::bnbl->getBox(Touch::playerX[0], Touch::playerY[0]);
        switch (box) {
        case BUTTON_CONTINUE:
        case BUTTON_QUIT:
            button = box;
            state = LEAVING;
            timer = LEAVE_FRAMES;
            SND::playSFX(SFX_ACCEPT);
            break;
        }
    }
    else {
        u16 keys = Input::getPressedKeys(0);
        if (keys & PAD_BUTTON_A) {
            state = BUTTON_GOES_DOWN;
            buttonPalette = PALETTE_PRESSED;
            frameTimer = PRESS_FRAMES;
            SND::playSFX(SFX_ACCEPT);
        }
        else if (keys & PAD_KEY_UP) {
            if (oldButton == BUTTON_QUIT) {
                button = BUTTON_CONTINUE;
                if (Game::localPlayerID == 0)
                    SND::playSFX(SFX_CURSOR);
            }
        }
        else if (keys & PAD_KEY_DOWN) {
            if (oldButton == BUTTON_CONTINUE) {
                button = BUTTON_QUIT;
                SND::playSFX(SFX_CURSOR);
            }
        }
    }
    if (oldState != state || oldButton != button)
        colorBackground(button);
}

void VSResultScene::updateButtonsEntering()
{
    if (frameTimer == 0 && canChoose) {
        bool arrived = Math::lerpFx32(buttonPositions[BUTTON_CONTINUE].x, 0, FX32(0.25), FX32(48), FX32(0.5)) == 0;
        buttonPositions[BUTTON_QUIT].x = -buttonPositions[BUTTON_CONTINUE].x;
        if (arrived)
            state = CHOOSING;
    }
    if (frameTimer > 0)
        frameTimer--;
}

void VSResultScene::updateStarting()
{
    frameTimer = START_FRAMES;
    state = BUTTONS_ENTERING;
}

s32 VSResultScene::onUpdate()
{
    static Function functions[STATE_COUNT] = {
        &VSResultScene::updateStarting,
        &VSResultScene::updateButtonsEntering,
        &VSResultScene::updateChoosing,
        &VSResultScene::updateButtonGoesDown,
        &VSResultScene::updateButtonComesUp,
        &VSResultScene::updateLeaving
    };
    Touch::updatePlayers();
    if (winner == player)
        updateWinnerColors();
    else
        updateLoserColors();
    (this->*functions[state])();
    if (isSet(musicFunction))
        (this->*musicFunction)();
    return 1;
}

void VSResultScene::onCleanupResources()
{
}

s32 VSResultScene::onDestroy()
{
    text.unloadFile();
    Net::clearMarker(MARKER_FANFARE_OVER);
    if (button != BUTTON_CONTINUE) {
        FS::Cache::clear();
        if (VSStage::filesLoaded) {
            VSStage::unloadFiles();
            VSStage::filesLoaded = false;
        }
    }
    G2_SetBG0Offset(0, 0);
    return 1;
}

s32 VSResultScene::onCreate()
{
    player = Net::localAid;
    Fader::alphaBlendingPlane1 = GX_PLANE_NONE;
    Fader::alphaBlendingPlane2 = (GX_PLANE_ALL | GX_PLANE_BACKDROP) & ~GX_PLANE_BG0;
    Fader::alphaBlendingEVA = 16;
    Fader::alphaBlendingEVB = 16;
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
    GX_SetBankForSubBG(GX_VRAM_H);
    GX_SetBankForSubOBJ(GX_VRAM_I);

    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, 0, GX_BG0_AS_2D);
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(1);
    G2_SetBG0Control(GX_BGCNT(0, 0, 0, 1, 1));
    G2_SetBG1Control(GX_BGCNT(0, 0, 1, 1, 1));
    G2_SetBG2Control(GX_BGCNT(0, 0, 2, 1, 0));
    G2_SetBG3Control(GX_BGCNT(0, 0, 3, 1, 0));
    FS::loadFileLZ77(FILE_TILES_MAIN, G2_GetBG0CharPtr());
    FS::loadFileLZ77(FILE_PALETTES_MAIN, PALETTE(0));

    if (winner == player) {
        if (vsCharacters[player] == MARIO)
            FS::loadFileLZ77(FILE_MARIO_WINS_SCREEN, G2_GetBG0ScrPtr());
        else
            FS::loadFileLZ77(FILE_LUIGI_WINS_SCREEN, G2_GetBG0ScrPtr());
    }
    else {
        if (vsCharacters[player] == MARIO)
            FS::loadFileLZ77(FILE_MARIO_LOSES_SCREEN, G2_GetBG0ScrPtr());
        else
            FS::loadFileLZ77(FILE_LUIGI_LOSES_SCREEN, G2_GetBG0ScrPtr());
    }

    if (winner == player) {
        FS::loadFileLZ77(FILE_WINNER_WORD_SCREEN, G2_GetBG1ScrPtr());
        FS::loadFileLZ77(FILE_WINNER_FLAG_SCREEN, G2_GetBG2ScrPtr());
        UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_WINNER_LAYOUT, false);
        winnerPalettes = (u8*)FS::Cache::loadFile(FILE_WINNER_PALETTES, false);
        lettersStep = FIRST_WINNER_PALETTE;
        lettersTimer = LETTERS_FRAMES;
        colorsStep = 0;
        colorsTimer = COLORS_FRAMES;
    }
    else {
        FS::loadFileLZ77(FILE_LOSER_WORD_SCREEN, G2_GetBG1ScrPtr());
        FS::loadFileLZ77(FILE_LOSER_FLAG_SCREEN, G2_GetBG2ScrPtr());
        UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_LOSER_LAYOUT, false);
        MIi_CpuCopy32(PALETTE(PALETTE_LOSER), PALETTE(PALETTE_CYCLED), PALETTE_SIZE);
        lettersStep = 0;
        lettersTimer = 0;
    }
    FS::loadFileLZ77(FILE_BACK_SCREEN_MAIN, G2_GetBG3ScrPtr());
    if (vsCharacters[player] == LUIGI)
        MIi_CpuCopy32(PALETTE(1), PALETTE(0), PALETTE_SIZE);
    FS::loadFileLZ77(FILE_SPRITE_TILES_MAIN, (void*)SPRITE_TILES_MAIN);
    FS::loadFileLZ77(FILE_SPRITE_PALETTES_MAIN, (void*)GX_OBJ_PLTT);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_128K);
    Game::visiblePlaneMain = GX_PLANE_ALL;
    GX_SetVisiblePlane(GX_PLANE_ALL);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    G2_SetBG0Offset(4, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);
    GFX::bgX[1] = 0;
    GFX::bgY[1] = 0;
    G2_BG0Mosaic(false);
    G2_BG1Mosaic(false);
    G2_BG2Mosaic(false);
    G2_BG3Mosaic(false);

    GXS_SetGraphicsMode(0);
    G2S_SetBG2Control(GX_BGCNT(0, 0, 14, 0, 0));
    FS::loadFileLZ77(FILE_TILES, G2S_GetBG2CharPtr());
    FS::loadFileLZ77(FILE_PALETTES, PALETTE_SUB(0));
    MIi_CpuCopy32(PALETTE_SUB(0), PALETTE_SUB(5), PALETTE_SIZE);
    FS::loadFileLZ77(FILE_BACK_SCREEN, G2S_GetBG2ScrPtr());
    FS::loadFileLZ77(FILE_SPRITE_TILES, (void*)GXS_VRAM_OBJ);
    FS::loadFileLZ77(FILE_SPRITE_PALETTES, (void*)GXS_OBJ_PLTT);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    UI::bnclSub = (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false);
    UI::bnbl = (BNBL*)FS::Cache::loadFile(FILE_BOXES, false);
    GXS_SetVisiblePlane(GX_PLANE_BG2 | GX_PLANE_OBJ);
    G2S_SetBG2Priority(2);
    G2S_SetBG2Offset(0, 0);
    G2S_BG2Mosaic(false);

    state = STARTING;
    button = BUTTON_CONTINUE;
    buttonPositions[BUTTON_CONTINUE].x = -BUTTON_AWAY;
    buttonPositions[BUTTON_CONTINUE].y = 0;
    buttonPositions[BUTTON_QUIT].x = BUTTON_AWAY;
    buttonPositions[BUTTON_QUIT].y = 0;
    buttonPalette = PALETTE_SELECTED;
    text.loadFile(Font::SCRIPT_VS);
    if (winner == player) {
        text.setResultTexts(90, 68, 90, 148);
        SND::playBGM(BGM_VS_WIN, false);
    }
    else {
        text.setResultTexts(90, 84, 90, 20);
        SND::playBGM(BGM_VS_LOSE, false);
    }
    musicFunction = &VSResultScene::awaitFanfare;
    canChoose = false;
    return 1;
}

VSResultScene::~VSResultScene()
{
}

VSResultScene::VSResultScene()
{
}

Object* VSResultScene::construct()
{
    return new VSResultScene;
}

ObjectProfile VSResultScene::profile = { construct, SCENE_VS_RESULT, 17 };
