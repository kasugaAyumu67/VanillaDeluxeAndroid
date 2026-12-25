// ov000
#include "Game/StageScene.hpp"
#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Game/Game.hpp"
#include "Game/NormalStage.hpp"
#include "Game/ObjectMemory.hpp"
#include "Game/OptionsMenu.hpp"
#include "Game/StageActor.hpp"
#include "Game/StageData.hpp"
#include "Game/StageFX.hpp"
#include "Game/StageLayout.hpp"
#include "Game/StageObjects.hpp"
#include "Game/StageProgress.hpp"
#include "Game/StageZoom.hpp"
#include "Game/VSLevelArchive.hpp"
#include "Game/ViewShaker.hpp"
#include "Graphics/Fader.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Graphics/MenuText.hpp"
#include "Graphics/SubScroll.hpp"
#include "Graphics/Texture.hpp"
#include "Graphics/UI.hpp"
#include "Net/Net.hpp"
#include "Net/Wifi.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"
#include "Physics/ActiveCollider.hpp"
#include "Physics/CollisionMgr.hpp"
#include "Physics/PlatformMgr.hpp"
#include "Player/Player.hpp"
#include "Sound/SND.hpp"
#include "Sound/SNDInternal.hpp"
#include "System/App.hpp"
#include "System/Cache.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"
#include "VS/VSMenuScene.hpp"
#include "VS/VSStage.hpp"
#include "WorldMap/WorldMapScene.hpp"

#ifdef NSMB_PC
#include "PC/Link.hpp"
#include "PC/View.hpp"
#endif

u8 Stage::openedWithAllObjects;
u8 Stage::clearedAtAreaOpen1;
u8 Stage::clearedAtAreaOpen2;

const u16 Stage::objectIDTable[326] = {
    21, 21, 21, 21, 21, 21, 21, 21, 21, 21, 325, 325, 325, 325, 325, 325, 325, 325, 325, 325, 22, 239, 69, 23, 24,
    25, 26, 248, 35, 115, 43, 28, 36, 237, 151, 116, 37, 40, 41, 114, 39, 265, 44, 45, 46, 268, 104, 129, 50, 51,
    52, 53, 54, 55, 57, 58, 65, 66, 131, 68, 325, 325, 133, 132, 73, 135, 244, 74, 161, 162, 164, 165, 166, 169,
    170, 171, 172, 173, 174, 175, 177, 325, 179, 240, 49, 47, 180, 325, 245, 91, 111, 182, 75, 77, 90, 254, 301,
    325, 270, 183, 271, 20, 103, 79, 225, 226, 80, 242, 246, 110, 247, 227, 325, 112, 234, 185, 81, 261, 235, 228,
    99, 325, 100, 101, 102, 229, 230, 186, 269, 266, 136, 158, 159, 325, 325, 325, 98, 325, 325, 325, 93, 231,
    232, 251, 252, 253, 187, 188, 83, 94, 95, 325, 86, 325, 325, 87, 325, 88, 89, 325, 325, 325, 189, 325, 137,
    138, 139, 140, 141, 255, 325, 256, 325, 196, 195, 233, 325, 325, 325, 325, 96, 325, 325, 59, 325, 60, 84, 198,
    325, 202, 325, 250, 92, 56, 38, 272, 273, 206, 274, 275, 325, 325, 325, 105, 106, 107, 207, 29, 325, 70, 33,
    143, 144, 145, 325, 325, 325, 325, 276, 147, 113, 325, 85, 47, 48, 325, 117, 118, 257, 119, 325, 278, 258,
    184, 279, 67, 181, 120, 190, 191, 325, 262, 193, 123, 194, 204, 208, 61, 42, 209, 148, 76, 249, 325, 149, 280,
    210, 30, 150, 281, 220, 221, 222, 223, 62, 152, 153, 325, 124, 224, 211, 154, 212, 155, 200, 259, 277, 125,
    199, 213, 282, 126, 197, 157, 127, 63, 142, 64, 325, 82, 260, 243, 263, 283, 284, 128, 163, 167, 168, 214,
    215, 134, 264, 130, 216, 285, 286, 217, 218, 219, 287, 291, 192, 292, 293, 288, 289, 290, 294, 295, 296, 297,
    298, 201, 299, 300
};

u8 Stage::megaInteractionFlags;
bool Stage::freezeFlag;
u8 Stage::eventData[2];
u32 Stage::megaInteractionViews;
u32 Stage::globalCollisionTrigger;
u32 Stage::megaGroundPoundViews[2];
u8 Stage::actorHideFlag;
u8 Stage::actorFreezeFlag;
bool Stage::paused;
bool Stage::phantomHandsTargetEnabled;
u8 Stage::busyFlags;
u8 Stage::closedEntrances;
u16 Stage::phantomHandsDisableMask;
fx32 Stage::timeLeft;
Actor* Stage::anonymousActor;
fx32 Stage::megaGoalX;
u32 Stage::requests;
BNCL* StageScene::counterLayout;
Vec3 Stage::phantomHandsTarget;
s32 Stage::waterAlpha;

#define SFX_CURSOR 0xE5
#define SFX_ACCEPT 0xE9
#define SFX_BACK 0xEA
#define SFX_PAUSE 0xEB
#define SFX_COUNT_DOWN 0xED
#define SFX_COUNT_TIME 0x13B
#define SFX_HURRY_UP 0x13E

#define TEXT_NONE -1
#define TEXT_BUY_PICTURE 0xD            // with the price
#define TEXT_TOO_FEW_STAR_COINS 0xE
#define TEXT_STUCK 0xF
#define TEXT_COLOR 0xB

#define HURRY_UP_SECONDS 100
#define CLOCK_SPEED 0x5C                // each frame: a second of the clock is shorter than a real one
#define TIME_BONUS 50                   // points for a second
#define SECONDS_COUNTED 3               // each frame

#define ENDING_ZOOM_FRAMES 37
#define ENDING_FADE_FRAMES 120

#define MENU_SPEED FX32(0.125)
#define MENU_LISTENS 0x3C
#define COUNTER_HEIGHT 20
#define COUNTER_SPEED 2
#define STAR_COIN_COUNT_FRAMES 4
#define STAR_COIN_REST_ANGLE 0xE434
#define STAR_COIN_SWING_SPEED 0xCCC

#define NODE_PICTURE_SHOP 0x17          // the Toad house that sells pictures for the bottom screen
#define NODE_FINAL_CASTLE 0x10          // of Game::currentNodeSettings
#define WORLD_8 7

#define GROUND_POUNDS_0 (COLLISION_GROUND_POUND_0 | COLLISION_AIR_GROUND_POUND_0)
#define GROUND_POUNDS_1 (COLLISION_GROUND_POUND_1 | COLLISION_AIR_GROUND_POUND_1)

#define OBJECT_LIST_END 0x181
#define PALETTE_KINDS 4                 // that go with the backgrounds
#define SETUP_HEAP_SIZE 0x60
#define MARKER_STAGE_READY 0
#define WIFI_ICON_PALETTE 8

// The two modes' own parts of the scene (ov052, ov054).


namespace Stage {

u32 endFlags;
s32 secondsLeftAtEnd;
fx32 endingLift[2];
u8 clockStops;
u8 closingPictures;
bool inventoryLocked;
u32 megaGroundPoundRequestViews[2];
u32 megaInteractionRequestViews;
u32 selectToggle;
Vec3 spawnPositions[2];
u32 textureState[10];                   // of the texture memory's manager
u32 paletteState[2];

const u16 vsObjects[] = { 0x21, OBJECT_LIST_END };          // the battle stars

}

TextBox StageScene::textBox;
void* StageScene::texts;
s32 StageScene::shownText;
u8 StageScene::menuPage;
u8 StageScene::menuLine;
u8 StageScene::menuChoice;
bool StageScene::canLeave;
bool StageScene::menuForced;
bool StageScene::offerAccepted;
bool StageScene::starCoinSwings;

const s32 StageScene::vsPageTexts[2] = { 0xF, 0x10 };

StageScene::Function StageScene::updateFunctions[STATE_COUNT] = {
    &StageScene::updateStarting,
    &StageScene::updatePlaying,
    &StageScene::updatePaused,
    &StageScene::updateEnding
};
StageScene::Function StageScene::renderFunctions[STATE_COUNT] = {
    &StageScene::renderNothing,
    &StageScene::renderNothing,
    &StageScene::renderPaused,
    &StageScene::renderNothing
};

const ObjectProfile StageScene::profile = { StageScene::construct, 3, 10 };

namespace Stage {

const u16 commonObjects[] = {
    0x15,                               // Mario
    0x1F,                               // items
    0x53,
    OBJECT_LIST_END
};
const u16 singlePlayerObjects[] = { 0xED, 0x9E, 0x9F, 0x12E, OBJECT_LIST_END };

}

const StageScene::PageLayout StageScene::vsPageLayouts[2] = {
    { PageLayout::LINES, false },
    { PageLayout::YES_NO, true }
};

namespace Stage {

const u32 backgroundPalettes[PALETTE_KINDS] = {
    0xC0140115,
    0xC0100113,
    0xC0120116,
    0xC0130117
};
const u32 objectPalettes[PALETTE_KINDS] = {
    0xC006069F,
    0xC003069E,
    0xC00406A0,
    0xC00506A1
};

}

const s32 StageScene::pageTexts[4][2] = {
    { 0xA, 0xB },
    { 7, 7 },
    { 7, 7 },
    { 6, 6 }
};

const StageScene::PictureOffer StageScene::pictureOffers[4] = {
    { PAGE_BUY_BG1, 20 },
    { PAGE_BUY_BG2, 20 },
    { PAGE_BUY_BG3, 20 },
    { PAGE_BUY_BG4, 20 }
};

GXOamAttr* const StageScene::digits[10] = {
    CounterPictures::zero,
    CounterPictures::one,
    CounterPictures::two,
    CounterPictures::three,
    CounterPictures::four,
    CounterPictures::five,
    CounterPictures::six,
    CounterPictures::seven,
    CounterPictures::eight,
    CounterPictures::nine
};

const StageScene::EndingView StageScene::endingViews[4] = {
    { FX32(0.375), FX32(0.4140625), 56, 96 },
    { FX32(0.375), FX32(0.4140625), 56, 96 },
    { FX32(0.375), FX32(0.3125), 46, 96 },
    { FX32(0.375), FX32(0.4140625), 46, 96 }
};

const StageScene::PageLayout StageScene::pageLayouts[PAGE_COUNT] = {
    { PageLayout::LINES, false },
    { PageLayout::YES_NO, true },
    { PageLayout::NOTHING, false },
    { PageLayout::YES_NO, true },
    { PageLayout::YES_NO, true },
    { PageLayout::YES_NO, true },
    { PageLayout::YES_NO, true },
    { PageLayout::YES_NO, true },
    { PageLayout::A_BUTTON, false },
    { PageLayout::A_BUTTON, false }
};

StageScene::~StageScene()
{
}

// The player is through with coming in.
void Stage::onPlayerCameIn()
{
    if (Game::isVS())
        return;
    if (requests & REQUEST_UNLOCK_AFTER_ENTRANCE) {
        actorFreezeFlag = 0;
        requests &= ~REQUEST_UNLOCK_AFTER_ENTRANCE;
    }
    requests |= STAGE_PLAYER_CAME_IN;
    requests &= ~REQUEST_UNLOCK_PLAYER_0;
}

// Asks whether the player wants a picture for the bottom screen.
void StageScene::offerPicture(s32 index, bool enoughStarCoins)
{
    menuChoice = CHOICE_NO;
    menuPage = pictureOffers[index].page;
    Font::getFontRenderer()->numberCache.stringifyNumber(pictureOffers[index].price);

    u32 text = TEXT_BUY_PICTURE;
    if (enoughStarCoins) {
        starCoinSwings = true;
    }
    else {
        menuPage = PAGE_TOO_FEW_STAR_COINS;
        text = TEXT_TOO_FEW_STAR_COINS;
    }
    loadText(text, enoughStarCoins, texts);
    menuForced = true;
}

void StageScene::renderPage(s32 type, u8 selected)
{
    switch (type) {
    case PageLayout::LINES:
    case PageLayout::YES_NO:
        textBox.renderArrows(selected, 0, 0);
        break;
    case PageLayout::A_BUTTON:
        TextBox::renderAButton(0, 0);
        break;
    }
    textBox.renderText(0, 0);
}

void StageScene::loadPageText()
{
    if (Game::isVS()) {
        loadText(vsPageTexts[menuPage], menuPage == PAGE_LEAVE, texts);
        return;
    }
    FontString* string = loadText(pageTexts[menuPage][canLeave], menuPage == PAGE_LEAVE || menuPage == PAGE_QUIT, texts);
    if (string != NULL)
        string->paletteIndices[2] = TEXT_COLOR;
}

// NULL when the text is there already.
FontString* StageScene::loadText(u32 text, bool hasChoice, void* bmg)
{
    if (shownText == (s32)text)
        return NULL;
    shownText = text;
    if (hasChoice)
        textBox.setDialogBox();
    else
        textBox.setStandardBox();
    return textBox.loadText(bmg, text);
}

// The palettes of a view's background, and of the objects that have them match it.
void Stage::loadBackgroundPalettes(u8 viewID)
{
    u32 kind = StageLayout::getObjectPalette(viewID);
    FS::loadBGExtPaletteCached(backgroundPalettes[kind], 0x4000);
    FS::loadOBJExtPaletteCached(backgroundPalettes[kind], 0);
    FS::loadOBJExtPaletteCached(objectPalettes[kind], 0x400);
}

void Stage::loadAreaObjectResources()
{
    FS::Cache::activeFileCache = 1;
    Memory::rootHeapPtr->maxAllocationUnitSize();
    loadObjectResources();
    Memory::rootHeapPtr->maxAllocationUnitSize();
}

// The next area's textures go where the one's before were, after those of loadCommonObjectResources().
void Stage::restoreTextureState()
{
    NNS_GfdSetFrmTexVramState(textureState);
    NNS_GfdSetFrmPlttVramState(paletteState);
}

// For the objects that no area's file has but that can come up in all of them.
void Stage::loadCommonObjectResources()
{
    Memory::rootHeapPtr->maxAllocationUnitSize();
    FS::Cache::activeFileCache = 0;

    const u16* ids = commonObjects;
    for (s32 i = 0; i < 2; i++) {
        for (; *ids != OBJECT_LIST_END; ids++) {
            const ActorProfile* profile = (const ActorProfile*)Game::currentProcessTable[*ids];
            if (profile->loadResources != NULL)
                profile->loadResources();
        }
        ids = Game::isVS() ? vsObjects : singlePlayerObjects;
    }
    Fireballs::loadResources();
    FadeMask::loadMaskModelFile();
    Memory::rootHeapPtr->maxAllocationUnitSize();
    NNS_GfdGetFrmTexVramState(textureState);
    NNS_GfdGetFrmPlttVramState(paletteState);
}

void Stage::switchScene(u16 sceneID, u32 settings)
{
    App::sleepControl |= App::UNLOADING_STAGE;
    Scene::switchScene(sceneID, settings);
    if (sceneID == SCENE_STAGE || sceneID == SCENE_VS_MENU) {
        status = 0;
    }
    else {
        Game::fader.enableSubScreenFading();
        status = STATUS_LEAVING;
    }
}

void Stage::exitLevel(ExitFlag flag)
{
    if (Game::vsMode == Game::VS_TWO_CARDS) {
        switchScene(SCENE_VS_MENU, 1);
    }
    else if (Game::vsMode == Game::VS_ONE_CARD) {
        switchScene(SCENE_VS_MENU, 0);
    }
    else {
        u32 settings = Game::worldMapSettings | WorldMapScene::SETTING_FROM_STAGE;
        u32 world = settings & WorldMapScene::SETTING_WORLD_MASK;
        if (flag & EXIT_MUSHROOM_HOUSE) {
            Game::mapFlags |= Game::MAP_MUSHROOM_HOUSE;
        }
        else if (flag & EXIT_LEVEL_BEATEN) {
            Game::setStageCompleted();
            if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE)) {
                Game::resetStageCheckpoint();
                Game::checkpointCollected = false;
            }
            if (flag & EXIT_WARP_CANNON) {
                settings |= WorldMapScene::SETTING_NEXT_WORLD;
                Game::mapFlags &= ~Game::MAP_STAGE_COMPLETED;
                if (!(Save::mainSave.worldFlags[world] & MainSave::WORLD_UNLOCKED))
                    settings |= WorldMapScene::SETTING_OFFERS_SAVE;
            }
        }
        else if (flag & EXIT_RETURN_TO_MAP) {
            Game::mapFlags |= Game::MAP_STAGE_LEFT;
        }

        if (Save::mainSave.currentWorld == WORLD_8 && (Game::currentNodeSettings & NODE_FINAL_CASTLE)
                && (flag & EXIT_LEVEL_BEATEN)) {
            Save::mainSave.worldFlags[WORLD_8] |= MainSave::WORLD_FINISHED;
            Fader::fadeFrames = ENDING_FADE_FRAMES;
            switchScene(SCENE_ENDING, 0);
        }
        else {
            switchScene(SCENE_WORLD_MAP, settings);
        }
    }
    SND::stopBGM(30);
    Game::fader.enableMainScreenFading();
}

void StageScene::updateEnding()
{
    Input::updatePlayerInput();
    Touch::updatePlayers();
    Game::actorTimer++;
    particles.updateParticles();
    Fireballs::destroyEnemyFireballs();
    Effects::update();
    Projectiles::update();
    Stage::updateZoom();
    ViewShaker::update();
    Stage::updateObjects();

    const EndingView& view = endingViews[Game::getLocalPlayer()->getHeight()];
    fx32 zoom = view.zoom;
    fx32 lift = view.lift;
    if (Stage::endFlags & Stage::END_BEGINS_ZOOM) {
        Stage::endFlags &= ~Stage::END_BEGINS_ZOOM;
        Stage::endFlags |= Stage::END_ZOOMS;
        step = ENDING_ZOOM_FRAMES;
        Stage::setZoom(zoom, ENDING_ZOOM_FRAMES, Stage::stageClearerID, 0);
    }
    if (Stage::endFlags & Stage::END_ZOOMS) {
        Stage::endingLift[Stage::stageClearerID] -= FX_Mul(lift, FX32(0.5));
        if (--step == 0)
            Stage::endFlags &= ~Stage::END_ZOOMS;
    }

    if (Stage::endFlags & Stage::END_COUNTS_TIME) {
        if (Stage::timeLeft != 0) {
            SND::playSFXContinuous(SFX_COUNT_TIME, NULL);
            s32 bonus = 0;
            for (s32 i = 0; i < SECONDS_COUNTED; i++) {
                bonus += TIME_BONUS;
                Stage::timeLeft -= FX32(1);
                if (Stage::timeLeft < 0) {
                    Stage::timeLeft = 0;
                    break;
                }
            }
            Game::addPlayerScore(0, bonus);
        }
        else {
            Stage::endFlags &= ~Stage::END_COUNTS_TIME;
        }
    }

    if (Stage::endFlags & Stage::END_SHOWS_CLEAR) {
        Stage::endFlags &= ~Stage::END_SHOWS_CLEAR;
        u32 playerID = Game::localPlayerID;
        bool won = (Stage::endFlags & Stage::END_PLAYER_0 << playerID) != 0;
        Vec3 position(128, endingViews[Game::getLocalPlayer()->getHeight()].clearY, 0);
        if (won)
            Actor::spawnActor(OBJECT_STAGE_FX, StageFX::getSettings(StageFX::CLEAR, Game::getPlayerCharacter(playerID), 0),
                              &position, NULL, NULL, NULL);
    }
    if (Stage::endFlags & Stage::END_SHOWS_LOSE) {
        Stage::endFlags &= ~Stage::END_SHOWS_LOSE;
        u32 playerID = Game::localPlayerID;
        bool won = (Stage::endFlags & Stage::END_PLAYER_0 << playerID) != 0;
        Vec3 position(128, endingViews[Game::getLocalPlayer()->getHeight()].loseY, 0);
        if (!won)
            Actor::spawnActor(OBJECT_STAGE_FX, StageFX::getSettings(StageFX::LOSE, Game::getPlayerCharacter(playerID), 0),
                              &position, NULL, NULL, NULL);
    }

    if (Stage::endFlags & Stage::END_OVER)
        Stage::exitLevel(Stage::EXIT_LEVEL_BEATEN);
}

// Left and right choose between yes and no.
static inline void updateMenuChoice(u16 keys)
{
    if (((keys & PAD_KEY_RIGHT) && StageScene::menuChoice == StageScene::CHOICE_YES)
            || ((keys & PAD_KEY_LEFT) && StageScene::menuChoice == StageScene::CHOICE_NO)) {
        SND::playSFX(SFX_CURSOR, NULL);
        StageScene::menuChoice ^= 1;
    }
}

// The pause menu of Mario vs. Luigi, for the console that opened it. False once the game is given up.
inline bool StageScene::updateVSPage()
{
    if (menuPage == PAGE_PAUSED) {
        u16 repeated = Input::getRepeatedKeys(pausingConsole);
        if (repeated & PAD_KEY_DOWN) {
            if (menuLine < VS_LINE_QUIT) {
                SND::playSFX(SFX_CURSOR, NULL);
                menuLine++;
            }
        }
        else if ((repeated & PAD_KEY_UP) && menuLine != VS_LINE_CONTINUE) {
            SND::playSFX(SFX_CURSOR, NULL);
            menuLine--;
        }

        u16 pressed = Input::getPressedKeys(pausingConsole);
        if (pressed & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            if (menuLine == VS_LINE_CONTINUE) {
                menuCloses = true;
            }
            else {
                menuPage = PAGE_LEAVE;
                menuChoice = CHOICE_NO;
            }
        }
        else if (pressed & (PAD_BUTTON_START | PAD_BUTTON_B)) {
            menuCloses = true;
        }
    }
    else if (menuPage == PAGE_LEAVE) {
        updateMenuChoice(Input::getRepeatedKeys(pausingConsole));

        u16 pressed = Input::getPressedKeys(pausingConsole);
        if (pressed & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            if (menuChoice == CHOICE_YES) {
                if (Net::isConnected()) {
                    if (Wifi::isChild() && !Wifi::isMultiBootChild())
                        Game::controls[0] = Save::optionSave.controls;
                    Net::stopConnection();
                }
                if (OS_GetBootType() == OS_BOOT_TYPE_MULTIBOOT) {
                    StopScreen::show();
                }
                else {
                    Stage::switchScene(SCENE_TITLE, 0);
                    menuListens = 0;
                    clearsFiles = true;
                    return false;
                }
            }
            else {
                menuPage = PAGE_PAUSED;
            }
        }
        else if (pressed & PAD_BUTTON_B) {
            SND::playSFX(SFX_ACCEPT, NULL);
            menuPage = PAGE_PAUSED;
        }
    }
    return true;
}

// The same for a single player. False once the stage is left.
inline bool StageScene::updatePage()
{
    u16 pressed;
    switch (menuPage) {
    case PAGE_PAUSED: {
        u16 repeated = Input::getRepeatedKeys(0);
        if (repeated & PAD_KEY_DOWN) {
            if (menuLine < LINE_QUIT) {
                SND::playSFX(SFX_CURSOR, NULL);
                menuLine++;
                if (menuLine == LINE_LEAVE && !canLeave)
                    menuLine++;
            }
        }
        else if ((repeated & PAD_KEY_UP) && menuLine != LINE_CONTINUE) {
            SND::playSFX(SFX_CURSOR, NULL);
            menuLine--;
            if (menuLine == LINE_LEAVE && !canLeave)
                menuLine--;
        }

        pressed = Input::getPressedKeys(Input::localConsoleID);
        if (pressed & PAD_BUTTON_A) {
            if (menuLine == LINE_CONTINUE) {
                menuCloses = true;
            }
            else {
                SND::playSFX(SFX_ACCEPT, NULL);
                if (menuLine == LINE_LEAVE) {
                    menuPage = PAGE_LEAVE;
                    menuChoice = CHOICE_NO;
                }
                else if (menuLine == LINE_OPTIONS) {
                    menuPage = PAGE_OPTIONS;
                    menuChoice = CHOICE_NO;
                    BottomScreen::pages[0] = BottomScreen::PAGE_OPTIONS;
                    OptionsMenu::open();
                }
                else if (menuLine == LINE_QUIT) {
                    menuPage = PAGE_QUIT;
                    menuChoice = CHOICE_NO;
                }
            }
        }
        else if (pressed & (PAD_BUTTON_START | PAD_BUTTON_B)) {
            menuCloses = true;
        }
        break;
    }
    case PAGE_LEAVE:
    case PAGE_QUIT:
        updateMenuChoice(Input::getRepeatedKeys(0));

        pressed = Input::getPressedKeys(Input::localConsoleID);
        if (pressed & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            if (menuChoice == CHOICE_YES) {
                if (menuPage == PAGE_LEAVE)
                    Stage::exitLevel(Stage::EXIT_RETURN_TO_MAP);
                else
                    Stage::switchScene(SCENE_TITLE, 0);
                menuListens = 0;
                return false;
            }
            menuPage = PAGE_PAUSED;
        }
        else if (pressed & PAD_BUTTON_B) {
            SND::playSFX(SFX_BACK, NULL);
            menuPage = PAGE_PAUSED;
        }
        break;
    case PAGE_OPTIONS:
        if (BottomScreen::pages[0] == BottomScreen::PAGE_STAGE)
            menuPage = PAGE_PAUSED;
        break;
    case PAGE_BUY_BG1:
    case PAGE_BUY_BG2:
    case PAGE_BUY_BG3:
    case PAGE_BUY_BG4:
        updateMenuChoice(Input::getRepeatedKeys(0));

        pressed = Input::getPressedKeys(Input::localConsoleID);
        if (pressed & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            offerAccepted = menuChoice == CHOICE_YES;
            menuCloses = true;
        }
        else if (pressed & PAD_BUTTON_B) {
            SND::playSFX(SFX_BACK, NULL);
            offerAccepted = false;
            menuCloses = true;
        }
        break;
    case PAGE_TOO_FEW_STAR_COINS:
    case PAGE_STUCK:
        if (Input::getPressedKeys(Input::localConsoleID) & PAD_BUTTON_A) {
            SND::playSFX(SFX_ACCEPT, NULL);
            offerAccepted = false;
            menuCloses = true;
        }
        break;
    }
    return true;
}

void StageScene::updatePaused()
{
    if (step == MENU_OPENING) {
        menuScale += MENU_SPEED;
        if (menuScale >= FX32(1)) {
            menuScale = FX32(1);
            step = MENU_OPEN;
        }
    }
    else if (step == MENU_CLOSING) {
        menuScale -= MENU_SPEED;
        if (menuScale <= 0) {
            menuScale = 0;
            Stage::paused = false;
            SND::stopFlags &= ~SND::STOP_REQUESTS;
            Stage::actorFreezeFlag &= ~Stage::FREEZE_PAUSED;
            state = PLAYING;
            shownText = TEXT_NONE;
        }
    }
    if (menuScale != FX32(1))
        return;

    if (menuListens) {
        u8 page = menuPage;
        if (!(Game::isVS() ? updateVSPage() : updatePage()))
            return;
        if (page != menuPage)
            loadPageText();
    }

    if (menuCloses) {
        starCoinSwings = false;
        if (!menuForced) {
            SND::Internal::pauseSeq(false);
            SND::playSFX(SFX_PAUSE, NULL);
        }
        menuForced = false;
        dropsKeys[pausingConsole] = true;
        menuScale = 0;
        step = MENU_CLOSING;
    }
}

// Counts the time down. In Mario vs. Luigi it stands, and the music gets fast when somebody needs only one star more or
// is on the last life.
inline void StageScene::updateClock()
{
    if (Game::isVS()) {
        bool hurry = false;
        for (s32 i = 0; i < 2; i++) {
            if (VSMenuScene::getStarsNeeded() - Game::getPlayerBattleStars(i) < 2 || Game::getPlayerLives(i) == 1) {
                hurry = true;
                break;
            }
        }
        SND::setTempoRatio(hurry ? TEMPO_HURRY_UP : TEMPO_NORMAL);
    }
    else if (Stage::timeLeft != 0 && Stage::clockStops == 0) {
        Stage::timeLeft -= CLOCK_SPEED;
        if (Stage::timeLeft <= 0) {
            Stage::timeLeft = 0;
            Stage::busyFlags |= Stage::BUSY_TIME_UP;
        }
        else if (Stage::getSecondsLeft() <= HURRY_UP_SECONDS && SND::currentTempoRatio != TEMPO_HURRY_UP) {
            SND::setTempoRatio(TEMPO_HURRY_UP);
            SND::playSFX(SFX_HURRY_UP, NULL);
        }
    }
}

// What others have asked for during the frame.
inline void StageScene::handleRequests()
{
    if (Stage::requests & Stage::REQUEST_LOCK_ALL) {
        Stage::requests &= ~Stage::REQUEST_LOCK_ALL;
        Stage::actorFreezeFlag |= Stage::FREEZE_ALL;
    }
    if (Stage::requests & Stage::REQUEST_UNLOCK_ALL) {
        Stage::requests &= ~Stage::REQUEST_UNLOCK_ALL;
        Stage::actorFreezeFlag &= ~Stage::FREEZE_ALL;
    }
    if (Stage::requests & Stage::REQUEST_LOCK_PLAYER_0) {
        Stage::requests &= ~Stage::REQUEST_LOCK_PLAYER_0;
        Stage::actorFreezeFlag |= Stage::FREEZE_LOCK_PLAYER_0;
    }
    if (Stage::requests & Stage::REQUEST_LOCK_PLAYER_1) {
        Stage::requests &= ~Stage::REQUEST_LOCK_PLAYER_1;
        Stage::actorFreezeFlag |= Stage::FREEZE_LOCK_PLAYER_1;
    }
    if (Stage::requests & Stage::REQUEST_UNLOCK_PLAYER_0) {
        Stage::requests &= ~Stage::REQUEST_UNLOCK_PLAYER_0;
        Stage::actorFreezeFlag &= ~Stage::FREEZE_LOCK_PLAYER_0;
    }
    if (Stage::requests & Stage::REQUEST_UNLOCK_PLAYER_1) {
        Stage::requests &= ~Stage::REQUEST_UNLOCK_PLAYER_1;
        Stage::actorFreezeFlag &= ~Stage::FREEZE_LOCK_PLAYER_1;
    }

    Stage::globalCollisionTrigger &= ~(GROUND_POUNDS_0 | GROUND_POUNDS_1);
    Stage::megaGroundPoundViews[0] = 0;
    Stage::megaGroundPoundViews[1] = 0;
    if (Stage::requests & Stage::REQUEST_MEGA_GROUND_POUND_0) {
        Stage::requests &= ~Stage::REQUEST_MEGA_GROUND_POUND_0;
        Stage::globalCollisionTrigger |= GROUND_POUNDS_0;
        Stage::megaGroundPoundViews[0] = Stage::megaGroundPoundRequestViews[0];
    }
    if (Stage::requests & Stage::REQUEST_MEGA_GROUND_POUND_1) {
        Stage::requests &= ~Stage::REQUEST_MEGA_GROUND_POUND_1;
        Stage::globalCollisionTrigger |= GROUND_POUNDS_1;
        Stage::megaGroundPoundViews[1] = Stage::megaGroundPoundRequestViews[1];
    }

    Stage::megaInteractionFlags = 0;
    Stage::megaInteractionViews = 0;
    if (Stage::requests & Stage::REQUEST_MEGA_WALK) {
        Stage::requests &= ~Stage::REQUEST_MEGA_WALK;
        Stage::megaInteractionFlags |= Stage::MEGA_WALK;
        Stage::megaInteractionViews = Stage::megaInteractionRequestViews;
    }
    if (Stage::requests & Stage::REQUEST_MEGA_POUND) {
        Stage::requests &= ~Stage::REQUEST_MEGA_POUND;
        Stage::megaInteractionFlags |= Stage::MEGA_POUND;
        Stage::megaInteractionViews = Stage::megaInteractionRequestViews;
    }
}

void StageScene::updatePlaying()
{
    bool pauses = false;
    if (Input::updatePlayerInput())
        Scene::switchScene(SCENE_TITLE, 0);
    Touch::updatePlayers();
    for (s32 i = 0; i < 2; i++) {
        if (dropsKeys[i]) {
            dropsKeys[i] = false;
            Input::playerKeysPressed[i] = 0;
        }
    }

    GFX::updateToonTable();
    if (!(Stage::actorFreezeFlag & Stage::FREEZE_ACTORS)) {
        Game::actorTimer++;
        Fireballs::update();
        Projectiles::update();
        Stage::updateEventTimers();
        Effects::update();
        AnimatedTiles::update();
    }
    particles.updateParticles();
    Stage::updateZoom();
    ViewShaker::update();

    if (Game::fader.fadedIn()) {
        if (Stage::endFlags & Stage::END_ANY_PLAYER) {
            Stage::globalCollisionTrigger |= COLLISION_STAGE_BEATEN;
            Stage::secondsLeftAtEnd = Stage::getSecondsLeft();
            step = 0;
            state = ENDING;
        }
        else {
            updateClock();
            Stage::updateObjects();
            if (Stage::busyFlags == 0) {
                if (Stage::stageLayout->isChallengeStuck()) {
                    menuChoice = CHOICE_NO;
                    menuPage = PAGE_STUCK;
                    loadText(TEXT_STUCK, false, texts);
                    menuForced = true;
                }
                if (menuForced) {
                    pauses = true;
                }
                else if (!pausePressed) {
                    for (u32 i = 0; i < (u32)Game::getPlayerCount(); i++) {
                        if (Input::getPressedKeys(i) & PAD_BUTTON_START) {
                            pausingConsole = i;
                            pausePressed = true;
                            break;
                        }
                    }
                }
                if (pausePressed && Stage::closingPictures == 0) {
                    pausePressed = false;
                    pauses = true;
                }
            }
            if (pauses) {
                if (!menuForced) {
                    SND::Internal::pauseSeq(true);
                    SND::playSFX(SFX_PAUSE, NULL);
                }
                Stage::paused = true;
                SND::stopFlags |= SND::STOP_REQUESTS;
                Stage::actorFreezeFlag |= Stage::FREEZE_PAUSED;
                menuScale = FX32(1);
                step = MENU_OPEN;
                menuListens = MENU_LISTENS;
                if (!menuForced) {
                    menuPage = PAGE_PAUSED;
                    loadPageText();
                }
                menuLine = LINE_CONTINUE;
                menuCloses = false;
                state = PAUSED;
            }
            handleRequests();
        }
    }

    if ((Input::getPlayerPressedKeys(0) & PAD_BUTTON_SELECT) || (Input::getPlayerPressedKeys(1) & PAD_BUTTON_SELECT))
        Stage::selectToggle ^= 1;
}

void StageScene::updateStarting()
{
    if (Game::fader.fadedIn()) {
        Game::fader.fadeMaskShape[0] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(0));
        Game::fader.fadeMaskShape[1] = FadeMask::getCharacterFadeMaskID(Game::getPlayerCharacter(1));
        state = PLAYING;
    }
    updatePlaying();
}

s32 StageScene::onUpdate()
{
    Game::sceneTimer++;
    (this->*updateFunctions[state])();
    updateCounters();
    bottomScreen.update();
    return 1;
}

void StageScene::renderPaused()
{
    if (Scene::softResetting)
        return;

    bool visible = false;
    if (Game::isVS()) {
        if (menuScale == FX32(1)) {
            const PageLayout& layout = vsPageLayouts[menuPage];
            renderPage(layout.type, layout.usesChoice ? menuChoice : menuLine);
        }
        visible = true;
    }
    else {
        const PageLayout& layout = pageLayouts[menuPage];
        if (layout.type != PageLayout::NOTHING) {
            u8 selected = layout.usesChoice ? menuChoice : menuLine;
            if (menuScale == FX32(1))
                renderPage(layout.type, selected);
            visible = true;
        }
    }
    if (visible && menuScale != 0) {
        Vec2 scale(menuScale, menuScale);
        TextBox::renderOpaqueBox(0, 0, &scale);
    }
}

void StageScene::renderNothing()
{
}

s32 StageScene::onRender()
{
    OAM::loadAffineSets();
    particles.renderParticles();
    bottomScreen.render();
    Stage::newStarCoins = 0;
    (this->*renderFunctions[state])();
    Game::getLocalPlayer();
    Fireballs::render();
    Projectiles::render();
    if (!(Game::fader.fadingState[Game::localPlayerID] & (Fader::FADED_OUT | Fader::FADING_OUT | Fader::FADING_IN)))
        renderCounters();
    return 1;
}

void StageScene::onCleanupResources()
{
}

void StageScene::onCloseArea()
{
}

s32 StageScene::onDestroy()
{
    if (Scene::softResetting)
        Stage::status = Stage::STATUS_LEAVING;
    Stage::actorFreezeFlag = 0;
    Stage::actorHideFlag = 0;
    StageLayout::updateEnabled = true;
    StageLayout::renderEnabled = true;

    Game::wrapX = -1;
    Game::scrollingWrapX = -1;
    Game::wrapType = Game::WRAP_NONE;
    StageActor::initWrapFunctions(Game::WRAP_NONE);
    ActiveCollider::initFunctions(Game::WRAP_NONE);
    PlatformMgr::initFunctions(Game::WRAP_NONE);
    CollisionMgr::setupColliderInterworking(Game::WRAP_NONE);

    GFX::frameHook = NULL;
    GX_SetDispSelect(true);
    SND::Internal::stopAllSFXEmitters(0);
    if (Stage::status & Stage::STATUS_LEAVING)
        SND::stopBGM(0);
    G3D::shutdown();
    Projectiles::destroy();
    Fader::alphaBlendingPlane1 = GX_PLANE_BG0;
    Fader::alphaBlendingPlane2 = (GX_PLANE_ALL | GX_PLANE_BACKDROP) & ~GX_PLANE_BG0;
    Fader::alphaBlendingEVA = 16;
    Fader::alphaBlendingEVB = 16;

    if (Scene::nextSceneID == SCENE_WORLD_MAP)
        Save::loadPlayerData();
    if (Game::isVS()) {
        VSStage::closeArea();
        if (clearsFiles) {
            FS::Cache::clear();
            VSStage::unloadFiles();
            VSStage::filesLoaded = false;
        }
    }
    else {
        NormalStage::closeArea();
        if (oldBottomScreenTheme != (s32)Save::mainSave.bottomScreenTheme)
            Game::mapFlags |= Game::MAP_OFFERS_SAVE;
    }
    SubScroll::stop();
    if (Game::isVS())
        Game::unmountVSLevelArchive();
    App::sleepControl &= ~App::UNLOADING_STAGE;
    return 1;
}

bool StageScene::onPrepareResources()
{
    return Effects::init();
}

void Stage::loadCurrentArea()
{
    loadArea(loadedAreaID, true);
    if (Game::isVS()) {
        ProgressBarObject::resetPaths();
        ProgressBarObject::measurePaths();
        ProgressBarObject::joinPaths();
    }
}

void Stage::setupGraphics()
{
    GX_SetPower(GX_POWER_ALL_2D3D);
    resetEvents();
    Game::resetTimers();
    new (&Game::random) Random(Game::randomSeed);

    if (!Game::isVS()) {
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
    }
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

    closingPictures = 0;
    ObjectMemory::clear();
    closedEntrances = 0;
    FS::Cache::activeFileCache = 0;
}

s32 StageScene::onCreate()
{
    Stage::inventoryLocked = false;
    if (!created) {
        Stage::requests = 0;
        if (Game::isVS())
            VSStage::openArea(this);
        else
            NormalStage::openArea(this);
        state = STARTING;
        if (!prepareResourcesSafe(SETUP_HEAP_SIZE, Memory::gameHeapPtr))
            return 0;
        if (Net::isConnected())
            Net::setMarker(MARKER_STAGE_READY);
        SND::stopFlags = 0;
        created = true;
    }
    if (Net::isConnected() && !Net::checkMarker(MARKER_STAGE_READY))
        return -1;
    Net::clearMarker(MARKER_STAGE_READY);
    if (Game::isVS()) {
        Game::resetTimers();
        wifiIconOBJPalette = WIFI_ICON_PALETTE;
    }
    Stage::freezeFlag = false;
    SubScroll::start();
    return 1;
}

StageScene::StageScene()
{
    created = false;
    Stage::phantomHandsTarget.x = 0;
    Stage::phantomHandsTarget.y = 0;
    Stage::phantomHandsTarget.z = 0;
    Stage::phantomHandsDisableMask = 0;
    Stage::phantomHandsTargetEnabled = false;
}

void StageScene::updateCounters()
{
    s32 coins = Game::getPlayerCoins(Game::localPlayerID);
    if (Game::isVS()) {
        OAM::updateCounter(BattleCounterPictures::coins, BattleCounterPictures::digits(), coins, 1, OAM::COUNTER_NONE);
        return;
    }
    if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE)) {
        s32 seconds = Stage::getSecondsLeft();
        OAM::updateCounter(CounterPictures::coins, CounterPictures::digits(), coins, 2, OAM::COUNTER_NONE);
        OAM::updateCounter(CounterPictures::time, CounterPictures::digits(), seconds, 3, OAM::COUNTER_NONE);
        return;
    }
    if (Game::currentWorldNode != NODE_PICTURE_SHOP || (Save::mainSave.completion & MainSave::ALL_STAR_COINS_SPENT))
        return;

    if (shownStarCoins > (s32)Save::getStarCoinAmount()) {
        if (starCoinTimer == 0) {
            shownStarCoins--;
            starCoinTimer = STAR_COIN_COUNT_FRAMES;
        }
        else {
            starCoinTimer--;
            SND::playSFX(SFX_COUNT_DOWN, NULL);
        }
    }
    if (shownStarCoins < 100)
        OAM::updateCounter(CounterPictures::starCoins2, (GXOamAttr**)digits, shownStarCoins, 2, OAM::NO_LEADING_ZEROS);
    else
        OAM::updateCounter(CounterPictures::starCoins3, (GXOamAttr**)digits, shownStarCoins, 3, OAM::NO_LEADING_ZEROS);
}

static inline void drawCounter(u16 place, const GXOamAttr* oamAttrs, s32 yOffset)
{
    UI::draw(place, oamAttrs, OAM::Flags(0), 0, 0, NULL, 0, NULL, OAM::Settings(0), 0, yOffset);
}

void StageScene::renderCounters()
{
    if (Scene::softResetting)
        return;
#ifdef NSMB_PC
    PC_hudDrawn |= 1 << PC_HUD_IN_PLAY;
#endif
    if (Game::isVS()) {
#ifdef NSMB_PC
        PCHud piece(PC_HUD_COINS);
        PC_shared.values[PC_OUT_HUD_SLIDE] = 0;
        PC_matchHud.coins = Game::getPlayerCoins(Game::localPlayerID);
#endif
        drawCounter(10, BattleCounterPictures::coins, 0);
        return;
    }
    if (!(Game::mapFlags & Game::MAP_TOAD_HOUSE)) {
        if (Stage::requests & Stage::STAGE_HIDES_HUD) {
            if (counterY > -COUNTER_HEIGHT)
                counterY -= COUNTER_SPEED;
        }
        else if (counterY < 0) {
            counterY += COUNTER_SPEED;
        }
#ifdef NSMB_PC
        // (where they are is the program's, and they leave the screen with the other pieces)
        PC_shared.values[PC_OUT_HUD_SLIDE] = counterY;
        PC_shared.values[PC_OUT_HUD_COINS] = Game::getPlayerCoins(Game::localPlayerID);
        PC_shared.values[PC_OUT_HUD_TIME] = Stage::getSecondsLeft();
        s32 shownY = PC_value(PC_HUD_PIECES) ? 0 : counterY;
        {
            PCHud piece(PC_HUD_COINS);
            drawCounter(0, CounterPictures::coins, shownY);
        }
        PCHud piece(PC_HUD_TIME);
        drawCounter(1, CounterPictures::time, shownY);
#else
        drawCounter(0, CounterPictures::coins, counterY);
        drawCounter(1, CounterPictures::time, counterY);
#endif
        return;
    }
    if (Game::currentWorldNode != NODE_PICTURE_SHOP)
        return;

    const GXOamAttr* counter;
    u16 place;
    if (Save::mainSave.completion & MainSave::ALL_STAR_COINS_SPENT) {
        place = 6;
        counter = CounterPictures::starCoinsSpent;
    }
    else if (shownStarCoins < 100) {
        counter = CounterPictures::starCoins2;
        place = 2;
    }
    else {
        counter = CounterPictures::starCoins3;
        place = 2;
    }
    drawCounter(place, counter, 0);
    if (place != 2)
        return;

    // It swings on until it is back where it rests.
    s16 distance = starCoinAngle - STAR_COIN_REST_ANGLE;
    if (distance < 0)
        distance = -distance;
    if (distance > STAR_COIN_SWING_SPEED || starCoinSwings)
        starCoinAngle += STAR_COIN_SWING_SPEED;
    else
        starCoinAngle = STAR_COIN_REST_ANGLE;
    fx32 scale = FX_Mul(FX_Sin(starCoinAngle), FX32(0.1484375)) + FX32(1.09375);
    starCoinScale.x = scale;
    starCoinScale.y = scale;
    UI::draw(5, CounterPictures::starCoin, OAM::Flags(0), 0, 0, &starCoinScale, 0, NULL, OAM::Settings(0), 0, 0);
}

Object* StageScene::construct()
{
    return new StageScene;
}
