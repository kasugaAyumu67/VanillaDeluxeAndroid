#pragma once

#include "Nitro/Fx.hpp"
#include "Nitro/Pm.hpp"

// What the program does apart from the game itself: starting, sleeping, resetting.
namespace App {

// Closing the console's lid: a sound, the screens go dark, the console sleeps, and all of it backwards.
enum SleepPhase {
    AWAKE,
    LID_CLOSING,
    LID_CLOSED,                     // until the sound is over
    SLEEPING,
    LID_OPENING,
    LID_OPENED,
    WAKE_UP,                        // until the sound is over
    STOP                            // left alone: the screens stay on
};

enum SleepControl {                 // reasons not to sleep, bits
    USING_WIFI = 2,                 // the screens go dark, the program goes on
    WRITING_SAVE = 0x10,
    PARTIAL_SLEEP_MASK = 0x1F,
    LOADING_STAGE = 0x20,           // nothing happens
    SWITCHING_SCENE = 0x40,
    UNLOADING_STAGE = 0x80,
    DISABLE_SLEEP_MASK = 0xE0
};

enum BootScene { BOOT_FIRST, BOOT_TITLE };
enum BootTarget { BOOT_GAME, BOOT_MINIGAMES, BOOT_TARGET_COUNT };

// What reset() passes on to the program that starts then.
#define APP_RESET_PARAM(target, scene, param) ((param) << 16 | (scene) << 8 | (target))
#define APP_GET_RESET_PARAM(resetParam) (((resetParam) & 0xF0000) >> 16)            // the third of these

typedef s32 (*Callback)();          // the lid's return how many frames their sound takes
typedef void (*BootFunction)();

extern u8 frameLength;              // screen refreshes to a frame
extern Callback preLidClosed;
extern Callback postLidOpened;
extern Callback onLidClosed;
extern Callback onLidOpened;
extern Callback updateTask;         // for the loops that wait for the program's end
extern BootFunction startupTable[BOOT_TARGET_COUNT];
extern BootFunction mainTable[BOOT_TARGET_COUNT];

extern u8 sleepPhase;               // SleepPhase
extern bool backlightOff;
extern u8 sleepControl;
extern bool sleeping;               // and for some frames after
extern s16 sleepPhaseTimer;
extern u16 sleepWakeUpTimer;
extern PMBackLightSwitch backlightTop;      // as it was before
extern PMBackLightSwitch backlightBottom;
extern u32 bootParam;               // the parts of reset()'s parameter
extern u32 bootTarget;
extern u32 bootScene;

extern char backupSignature[];
extern const char region;           // where the game is sold: J, U or E
extern const MtxFx22 identityMatrix;
extern bool terminated;
extern void* exceptionContext;      // the registers

void terminate(void* context);      // after a fatal error; never returns
void terminateWithContext();        // saves the registers for it (assembly)
void halt();                        // the same without an error
void sendCardCommand(u32 command, u32 wait);        // to the other processor
void onException(void* context);
void initGraphics();

void commonStartup();
void gameMain();
void initialize();
void gameInit();
void gameLoop();
void onStartup();
void onInitialize();
void initBoot();
void initFileCount(bool multiBoot);
void branchToStartup();
void branchToMain();

BOOL onCardPulledOut();
s32 updateTaskDefault();
s32 onLidOpenedDefault();
s32 onLidClosedDefault();
s32 defaultCallback();
s32 playSFX(u32 sfxID, s32 length);     // length, 0 after a connection error

void updateSleep();                 // every frame
bool isSleeping();
void reset(u32 param);
void stop();                        // for good: the card is gone
void forceDisplayOn();
void stopDisplayDMA();
void powerOnBacklight();
void powerOffBacklight();

u32 getBootScene();                 // BootScene
u32 getBootTarget();
void setBootParam(u32 param);
void setBootScene(u32 scene);
void setBootTarget(u32 target);

}
