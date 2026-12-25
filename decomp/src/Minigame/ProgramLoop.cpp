#include "Minigame/Program.hpp"
#include "Entity/Process.hpp"
#include "Game/BuildTime.hpp"
#include "Game/Game.hpp"
#include "Game/SceneOverlay.hpp"
#include "Game/VBlank.hpp"
#include "Math/Math.hpp"
#include "Minigame/Display.hpp"
#include "Minigame/Scene.hpp"
#include "Minigame/Sound.hpp"
#include "Net/Net.hpp"
#include "Nitro/Pxi.hpp"
#include "System/App.hpp"
#include "System/Clock.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/SoftReset.hpp"
#include "System/Touch.hpp"


namespace Minigame {

#define GAME_HEAP_SIZE 0x3B000

char backupSignature[] = { 'M', 'a', 'r', 'i', 'o', '2', 'd', 0 };

static inline void logKeys()
{
    u16 keys = Input::getHeldKeys(Input::localConsoleID);
    heldKeys = keys;
    keyLog[keyLogEnd] = keys;
    keyLogEnd = (keyLogEnd + 1) & (KEY_LOG_SIZE - 1);
}

void mainLoop()
{
    G2_SetBlendBrightness(GX_PLANE_ALL | GX_PLANE_BACKDROP, -16);
    G2S_SetBlendBrightness(GX_PLANE_ALL | GX_PLANE_BACKDROP, -16);
    while (true) {
        loopStep = LOOP_SLEEP;
        App::updateSleep();
        loopStep = LOOP_BEGIN_FRAME;
        beginFrame();
        loopStep = LOOP_TOUCH_PAD;
        Touch::update();
        loopStep = LOOP_INPUT;
        Input::update();
        logKeys();
        SoftReset::update();
        loopStep = LOOP_CHANGE_SCENE;
        Scene::tryChangeScene();
        loopStep = LOOP_PROCESSES;
        ProcessManager::updateProcessLists();
        Net::updatePacket();
        loopStep = LOOP_END_FRAME;
        endFrame();
        Math::frameCounter++;
        loopStep = LOOP_FINISH_3D;
        OS_DisableIrqMask(OS_IE_V_BLANK);
        endFrame3D();
        loopStep = LOOP_WAIT_VBLANK;
        Game::waitVBlankIntr();
        loopStep = LOOP_NET;
        Net::update();
        Game::setVBlankCount(0);
        loopStep = LOOP_SOUND;
        if (Sound::ready)
            Sound::update();
    }
}

void init()
{
    OS_InitIrqTable();
    Game::initMinigameVBlank();
    OS_EnableIrqMask(OS_IE_V_BLANK);
    REG_IME = 1;
    OS_EnableInterrupts();
    GX_VBlankIntr(true);
    bool multiBoot = Wifi::isMultiBootChild();
    Clock::init();
    Clock::getMicroSeconds();
    FX_Init();
    App::initGraphics();
    PXI_Init();
    Touch::initialize();
    Net::initialize(NET_CONSOLE_COUNT);
    Save::setupBackup(CARD_BACKUP_TYPE_EEPROM_64KBITS, backupSignature);
    FS::init();
    FS::Archive::loadMainGameArchives();
    if (multiBoot)
        OS_DisableIrqMask(OS_IE_CARD_IREQ);
    if (!multiBoot)
        BuildTime::load();
    Memory::setupGameHeap(GAME_HEAP_SIZE, NULL);
    initDisplay();
    Math::resetCounters();
    Game::currentProcessTable = Game::mainProcessTable;
    seedRandom();
    Scene::prepareFirstScene();
    G3_LightVector(0, 0, FX16(-0.7071), FX16(-0.7071));
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, false);
    G3_MaterialColorSpecEmi(0, 0, false);
    SceneOverlay::setup();
    Game::wrapX = -1;
    initSprites();
    App::onInitialize();
}

}
