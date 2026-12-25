#include "System/App.hpp"
#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Game/BuildTime.hpp"
#include "Game/Game.hpp"
#include "Game/SceneOverlay.hpp"
#include "Game/VBlank.hpp"
#include "Graphics/Font.hpp"
#include "Graphics/GFX.hpp"
#include "Math/Math.hpp"
#include "Minigame/Program.hpp"
#include "Net/Net.hpp"
#include "Nitro/G3d.hpp"
#include "Nitro/Pad.hpp"
#include "Sound/SND.hpp"
#include "System/Clock.hpp"
#include "System/FS.hpp"
#include "System/Heap.hpp"
#include "System/Input.hpp"
#include "System/Save.hpp"
#include "System/Touch.hpp"

const char App::region = 'U';
bool App::terminated;
u8 App::sleepPhase;
bool App::backlightOff;
u8 App::sleepControl;
bool App::sleeping;
s16 App::sleepPhaseTimer;
u16 App::sleepWakeUpTimer;
PMBackLightSwitch App::backlightTop;
PMBackLightSwitch App::backlightBottom;
u32 App::bootParam;
u32 App::bootTarget;
u32 App::bootScene;
void* App::exceptionContext;

#define GAME_HEAP_SIZE 0x38000
#define STOP_DELAY 180   // frames with the picture on after the card was pulled out
#define WAKE_UP_DELAY 30
#define LID_CLOSED_SFX 0xEF
#define LID_OPENED_SFX 0xF0
#define MAX_BACKLIGHT_TRIES 10

namespace App {

char backupSignature[] = "Mario2d";
u8 frameLength = 1;
Callback preLidClosed = defaultCallback;
Callback postLidOpened = defaultCallback;
Callback onLidClosed = defaultCallback;
Callback onLidOpened = defaultCallback;
Callback updateTask = defaultCallback;
BootFunction startupTable[BOOT_TARGET_COUNT] = { commonStartup, commonStartup };
BootFunction mainTable[BOOT_TARGET_COUNT] = { gameMain, Minigame::run };

void initFileCount(bool)
{
    FS::Overlay::load(1);
    FS::setupFileIDs();
    FS::Overlay::untrack(1);
}

void gameLoop()
{
    Game::waitVBlank();
    GX_DispOn();
    while (true) {
        updateSleep();
        Touch::update();
        Input::update();
        GFX::resetOAM();
        if (GFX::beginFrame()) {
            Scene::tryChangeScene();
            ProcessManager::updateProcessLists();
            Font::updateFont();
        }
        Math::frameCounter++;
        NNS_G3dGeFlushBuffer();
        G3_SwapBuffers(GFX::sortMode, GFX::bufferMode);
        Net::updatePacket();
        Game::waitVBlankIntr();
        Net::update();
        Font::renderBuffer();
        GFX::commitFrame();
        SND::loop();
    }
}

void gameInit()
{
    OS_InitIrqTable();
    Game::initVBlank();
    OS_EnableIrqMask(OS_IE_V_BLANK);
    REG_IME = 1;
    OS_EnableInterrupts();
    GX_VBlankIntr(true);
    bool multiBoot = Wifi::isMultiBootChild();
    FX_Init();
    initGraphics();
    PM_Init();
    Save::setupBackup(CARD_BACKUP_TYPE_EEPROM_64KBITS, backupSignature);
    Save::clearLoadedSave();
    FS::init();
    FS::Archive::loadMainGameArchives();
    if (multiBoot)
        OS_DisableIrqMask(OS_IE_CARD_IREQ);
    if (!multiBoot)
        BuildTime::load();
    Touch::initialize();
    Net::initialize(2);
    Clock::init();
    Memory::setupGameHeap(GAME_HEAP_SIZE, NULL);
    Input::initPlayerMapping();
    Game::initialize();
    SceneOverlay::onGameInit();
    GFX::init();
    if (multiBoot)
        SND::initializeMB();
    else
        SND::initialize();
    Math::resetCounters();
    Game::currentProcessTable = Game::mainProcessTable;
    Touch::resetPlayers();
    Scene::prepareFirstScene();

    NNS_G3dGeFlushBuffer();
    GX_SetBankForTex(GX_VRAM_A | GX_VRAM_B);
    G3_LightVector(0, 0, FX16(-0.7071), FX16(-0.7071));
    G3_LightColor(0, GX_COLOR_WHITE);
    G3_MaterialColorDiffAmb(GX_COLOR_WHITE, 0, false);
    G3_MaterialColorSpecEmi(0, 0, false);
    SceneOverlay::setup();
    GX_SetDispSelect(true);
    Font::initMainFonts();
    Scene::onGameInit();
    onInitialize();
}

BOOL onCardPulledOut()
{
    for (u32 channel = 0; channel < 4; channel++)
        MI_StopDma(channel);
    return true;                    // and the SDK stops the program
}

void onStartup()
{
}

s32 updateTaskDefault()
{
    SND::loop();
    return 0;
}

s32 onLidOpenedDefault()
{
    return playSFX(LID_OPENED_SFX, 120);
}

s32 onLidClosedDefault()
{
    return playSFX(LID_CLOSED_SFX, 60);
}

s32 playSFX(u32 sfxID, s32 length)
{
    if (Net::connectionState == Net::NET_ERROR)
        return 0;
    SND::playSFX(sfxID);
    return length;
}

bool isSleeping()
{
    return sleeping;
}

void reset(u32 param)
{
    while (sleepPhase != AWAKE) {
        updateSleep();
        Game::waitVBlankIntr();
        updateTask();
    }
    OS_ResetSystem(param);
}

void stop()
{
    s32 delay = STOP_DELAY;
    if (sleepPhase == STOP)
        sleepPhase = AWAKE;
    while (true) {
        if (delay > 0)
            delay -= frameLength;
        else
            updateSleep();
        Game::waitVBlankIntr();
        updateTask();
    }
}

// The device needs a pause between two changes: until then this fails.
static inline bool turnScreensOn()
{
    return PM_GetLCDPower() == PM_LCD_POWER_ON || PM_SetLCDPower(PM_LCD_POWER_ON) == true;
}

void forceDisplayOn()
{
    while (!turnScreensOn())
        Game::waitVBlank();
    powerOnBacklight();
    sleepPhase = STOP;
}

void updateSleep()
{
    u8 phase = sleepPhase;
    s32 timer = sleepPhaseTimer;

    if (Net::isActive() || Wifi::isWMInitialized())
        sleepControl |= USING_WIFI;
    else
        sleepControl &= ~USING_WIFI;
    bool sleepDisabled = (sleepControl & DISABLE_SLEEP_MASK) != 0;
    bool partialSleep = (sleepControl & PARTIAL_SLEEP_MASK) != 0;
    u8 frames = frameLength;
    BOOL lidClosed = PAD_DetectFold();

    if (phase == AWAKE && lidClosed && !sleepDisabled) {
        preLidClosed();
        powerOffBacklight();
        phase = LID_CLOSING;
    }
    if (phase == LID_CLOSING) {
        timer = onLidClosed();
        phase = LID_CLOSED;
    }
    if (phase == LID_CLOSED) {
        if (!lidClosed) {
            powerOnBacklight();
            phase = LID_OPENED;
            timer = 1;
        } else if (timer <= 0) {
            if (partialSleep)
                PM_SetLCDPower(PM_LCD_POWER_OFF);
            phase = SLEEPING;
        } else {
            timer -= frames;
        }
    }
    if (phase == SLEEPING) {
        sleeping = true;
        sleepWakeUpTimer = 0;
        if (!partialSleep) {
            stopDisplayDMA();
            PM_GoSleepMode(PM_TRIGGER_COVER_OPEN | PM_TRIGGER_CARD, 0, 0);
            phase = LID_OPENING;
        } else if (!lidClosed) {
            phase = LID_OPENING;
        }
    }
    if (phase == LID_OPENING && turnScreensOn()) {
        powerOnBacklight();
        phase = LID_OPENED;
        timer = 1;
    }
    if (phase == LID_OPENED) {
        if (timer > 0) {
            timer -= frames;
        } else if (!sleepDisabled) {
            timer = onLidOpened();
            phase = WAKE_UP;
        }
    }
    if (phase == WAKE_UP) {
        if (timer > 0) {
            timer -= frames;
        } else {
            postLidOpened();
            phase = AWAKE;
        }
    }

    if (sleeping && !lidClosed) {
        sleepWakeUpTimer += frames;
        if (sleepWakeUpTimer >= WAKE_UP_DELAY) {
            sleeping = false;
            sleepWakeUpTimer = 0;
        }
    }
    sleepPhase = phase;
    sleepPhaseTimer = timer;
}

// Transfers that begin with a blank would go on while the console sleeps.
void stopDisplayDMA()
{
    for (u32 channel = 0; channel < 3; channel++) {
        u32 control = REG_DMA_CONTROL(channel);
        if (!(control & MI_DMA_ENABLE))
            continue;
        u32 timing = control & MI_DMA_TIMING_MASK;
        if (timing == MI_DMA_TIMING_V_BLANK || timing == MI_DMA_TIMING_H_BLANK)
            MI_StopDma(channel);
    }
}

static inline bool restoreBacklight()
{
    return PM_SetBackLight(PM_LCD_TOP, backlightTop) == 0 && PM_SetBackLight(PM_LCD_BOTTOM, backlightBottom) == 0;
}

void powerOnBacklight()
{
    if (!backlightOff)
        return;
    if (restoreBacklight()) {
        backlightOff = false;
        return;
    }
    for (s32 i = 0; i < MAX_BACKLIGHT_TRIES; i++) {
        Game::waitVBlank();
        if (restoreBacklight()) {
            backlightOff = false;
            return;
        }
    }
    OS_Terminate();
}

void powerOffBacklight()
{
    if (backlightOff)
        return;
    PM_GetBackLight(&backlightTop, &backlightBottom);
    PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF);
    backlightOff = true;
}

s32 defaultCallback()
{
    return 0;
}

void setBootParam(u32 param)
{
    bootParam = param;
}

u32 getBootScene()
{
    return bootScene;
}

void setBootScene(u32 scene)
{
    bootScene = scene;
}

u32 getBootTarget()
{
    return bootTarget;
}

void setBootTarget(u32 target)
{
    bootTarget = target;
}

void branchToMain()
{
    mainTable[bootTarget]();
}

void branchToStartup()
{
    startupTable[bootTarget]();
}

}
