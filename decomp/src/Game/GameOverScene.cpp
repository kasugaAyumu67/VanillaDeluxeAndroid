// ov004
#include "Game/GameOverScene.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/SpriteFiles.hpp"
#include "Graphics/UI.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "WorldMap/WorldMapScene.hpp"

enum { FILE_LETTERS_PALETTE = 0x75C, FILE_LAYOUT = 0x78B };
enum { SFX_CURSOR = 0xE5, SFX_ACCEPT = 0xE9 };
enum { TEXT_CONTINUE = 12 };
enum { LIVES_AFTER_GAME_OVER = 5 };
enum { LETTER_FRAMES = 300, MUSIC_DELAY = 20 };

const s32 GameOverLetter::bounceSpeeds[BOUNCE_COUNT] = { 0, 676, 360, 266 };
const s32 GameOverLetter::bounceGravities[BOUNCE_COUNT] = { 3, 52, 52, 52 };
const s32 GameOverLetter::startY[LETTER_COUNT] = { -100, -120, -140, -160, -40, -60, -80, -100 };

GXOamAttr* const GameOverLetter::pictures[LETTER_COUNT] = {
    SpriteFiles::gameOverG, SpriteFiles::gameOverA, SpriteFiles::gameOverM, SpriteFiles::gameOverE,
    SpriteFiles::gameOverO, SpriteFiles::gameOverV, SpriteFiles::gameOverE, SpriteFiles::gameOverR
};

const ObjectProfile GameOverScene::profile = { GameOverScene::construct, SCENE_GAME_OVER, 0x15 };
const ObjectProfile GameOverScreen::profile = { GameOverScreen::construct, GameOverScreen::objectID, 0x132 };

const GameOverLetter::StateFunction GameOverLetter::stateFunctions[STATE_COUNT] = {
    &GameOverLetter::beginState, &GameOverLetter::fallState, &GameOverLetter::restState
};

s32 GameOverScene::onUpdate()
{
    return 1;
}

s32 GameOverScene::onRender()
{
    return 1;
}

void GameOverScene::onCleanupResources()
{
}

s32 GameOverScene::onDestroy()
{
    FS::Cache::clear();
    SND::stopSounds();
    Game::fader.enableSubScreenFading();
    return 1;
}

s32 GameOverScene::onCreate()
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
    OAM::loadFilesToVRAM(SpriteFiles::TEXT_WINDOW);
    OAM::loadFilesToVRAM(SpriteFiles::GAME_OVER);
    FS::loadOBJPalette(FILE_LETTERS_PALETTE, 0, true);
    SND::loadMenuSounds(BGM_GAMEOVER);
    Actor::spawnActor(GameOverScreen::objectID, 0, NULL, NULL, NULL, NULL);
    Game::fader.disableSubScreenFading();
    return 1;
}

GameOverScene::~GameOverScene()
{
}

GameOverScene::GameOverScene()
{
}

Object* GameOverScene::construct()
{
    return new GameOverScene;
}

void GameOverLetter::restState()
{
}

void GameOverLetter::fallState()
{
    exactY -= ((time * bounceSpeeds[bounce] - time * time * bounceGravities[bounce]) >> 1) * 5;
    y = exactY >> 12;
    if (exactY > restY << 12 && lastY < exactY) {
        time = 0;
        bounce++;
        if (bounce >= BOUNCE_COUNT) {
            state = STATE_REST;
            return;
        }
    }
    lastY = exactY;
    time++;
}

void GameOverLetter::beginState()
{
    const BNCL::Object* place = UI::bncl->getObject(index);
    x = place->x.position;
    restY = place->y.position;
    y = startY[index];
    exactY = startY[index] << 12;
    bounce = 0;
    time = 0;
    state = STATE_FALL;
}

void GameOverLetter::updateState()
{
    if (stateFunctions[state] != NULL)
        (this->*stateFunctions[state])();
}

s32 GameOverScreen::onUpdate()
{
    switch (step) {
    case STEP_LETTERS:
        updateLetters();
        break;
    case STEP_QUESTION:
        updateQuestion();
        break;
    case STEP_LEAVE:
        break;
    }
    return 1;
}

void GameOverScreen::updateQuestion()
{
    u16 keys = Input::getPressedKeys(Input::localConsoleID);
    if (keys & PAD_BUTTON_A) {
        SND::playSFX(SFX_ACCEPT);
        if (choice == CHOICE_CONTINUE) {
            if (Save::loadMainSave(Save::optionSave.activeSlot, LIVES_AFTER_GAME_OVER, &Save::mainSave))
                Scene::switchScene(SCENE_WORLD_MAP, Save::mainSave.currentWorld | WorldMapScene::SETTING_RESET_HOUSES);
        } else {
            Scene::switchScene(SCENE_TITLE, 0);
        }
        step = STEP_LEAVE;
    } else if (keys & PAD_KEY_UP) {
        if (choice != CHOICE_CONTINUE) {
            SND::playSFX(SFX_CURSOR);
            choice = CHOICE_CONTINUE;
        }
    } else if (keys & PAD_KEY_DOWN) {
        if (choice != CHOICE_QUIT) {
            SND::playSFX(SFX_CURSOR);
            choice = CHOICE_QUIT;
        }
    }
}

void GameOverScreen::updateLetters()
{
    if (musicTimer != 0) {
        musicTimer--;
        if (musicTimer == 0)
            SND::playBGM(BGM_GAMEOVER, false);
    }
    for (s32 i = 0; i < GameOverLetter::LETTER_COUNT; i++)
        letters[i].updateState();
    if (letterTimer > 0)
        letterTimer--;
    else
        step = STEP_QUESTION;
}

void GameOverLetter::render()
{
    if (state == STATE_FALL)
        OAM::draw(pictures[index], x, y, OAM::FLAGS_NONE, 0, 0, NULL, 0, NULL, OAM::SETTINGS_NONE);
    else if (state == STATE_REST)
        UI::draw(index, pictures[index], 0, 0, 0);
}

s32 GameOverScreen::onRender()
{
    switch (step) {
    case STEP_LETTERS:
        for (s32 i = 0; i < GameOverLetter::LETTER_COUNT; i++)
            letters[i].render();
        break;
    case STEP_QUESTION:
    case STEP_LEAVE:
        textBox.renderArrows(choice, 0, 0);
        textBox.renderText(0, 0);
        TextBox::renderOpaqueBox(0, 0, NULL);
        break;
    }
    return 1;
}

s32 GameOverScreen::onDestroy()
{
    return 1;
}

s32 GameOverScreen::onCreate()
{
    UI::bncl = (BNCL*)FS::Cache::loadFile(FILE_LAYOUT, false);
    for (s32 i = 0; i < GameOverLetter::LETTER_COUNT; i++)
        letters[i].index = i;
    musicTimer = MUSIC_DELAY;
    step = STEP_LETTERS;
    letterTimer = LETTER_FRAMES;
    choice = CHOICE_CONTINUE;
    textBox.setDefaultBox();
    textBox.loadSingleplayerDialogOptions();
    void* texts = FS::loadExtFile(Font::getScriptFileID(Font::SCRIPT_GAME));
    textBox.setStandardBox();
    textBox.loadText(texts, TEXT_CONTINUE);
    FS::unloadFile(texts);
    return 1;
}

GameOverLetter::~GameOverLetter()
{
}

GameOverLetter::GameOverLetter() : state(STATE_BEGIN), bounce(0), time(0)
{
}

GameOverScreen::~GameOverScreen()
{
}

GameOverScreen::GameOverScreen()
{
}

Object* GameOverScreen::construct()
{
    return new GameOverScreen;
}
