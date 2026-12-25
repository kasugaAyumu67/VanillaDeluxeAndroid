#pragma once

#include "Math/Random.hpp"
#include "Nitro/Snd.hpp"
#include "Nitro/Spl.hpp"

// The minigames: a program of its own on the game's card, started by App::reset. The overlays 126 to 130 are its code,
// ov130 what all of it needs.
namespace Minigame {

enum LoopStep {                         // what the main loop is doing; only written
    LOOP_BEGIN_FRAME = 2,
    LOOP_CHANGE_SCENE = 3,
    LOOP_PROCESSES = 4,
    LOOP_END_FRAME = 5,
    LOOP_FINISH_3D = 6,
    LOOP_WAIT_VBLANK = 7,
    LOOP_SOUND = 9,
    LOOP_SLEEP = 0xB,
    LOOP_NET = 0x15,
    LOOP_TOUCH_PAD = 0x16,
    LOOP_INPUT = 0x17
};

#define KEY_LOG_SIZE 32

extern u32 loopStep;                    // LoopStep
extern u8 keyLogEnd;
extern u32 heldKeys;
extern u16 keyLog[KEY_LOG_SIZE];        // the keys of the last frames; nothing reads them
extern bool loaded;
extern Random random;

void run();
void init();
void mainLoop();
void load(void* unused);                // the rest of the program: the common overlay and the sound
void unload();                          // ov130: the archives and the sound, before the other program starts
bool leaveMultiplayer();                // ov130: back to the first menu; false when the program came from another console
u32 isStartPressed(s32 console);        // ov130
s32 scheduleArchiveMount();             // ov130: mountArchives as a task; its number
void mountArchives(void* unused);       // ov130: those of archiveScene, a game's
void loadMusicGroup(s32 musicID);       // ov130: for a console without a game card
extern bool menuMusicPlaying;           // ov130: the menus after the first one go on with it
bool isLoaded();
void loadMultiBoot(void* unused);       // the same and the files, as a task for the network's thread
void loadMultiBootOverlays(void* unused);

s32 updateTask();                       // the program's functions for App
s32 preLidClosed();
s32 postLidOpened();
s32 onLidClosed();
s32 onLidOpened();
s32 onLidClosedMultiBoot();
s32 onLidOpenedMultiBoot();
s32 playLidSFX(u32 sfxID, s32 length);  // length, 0 after a connection error

void setSoundMode(u32 mode);            // OptionSave::Sound
void setOutputEffect(NNSSndCaptureOutputEffectType effect);
void seedRandom();
inline u32 getRandomBelow(u32 count) { return (random.update() >> 16 & 0x7FFF) * count >> 15; }     // on one console

bool isPuzzleObject(u32 objectID);      // what ov127 and ov129 have
bool isActionObject(u32 objectID);      // what ov128 has

// The particles' files for Particle::Handler, and where their textures and palettes go.
void setParticleFile(SPLArcHdr* file);
SPLArcHdr* getParticleFile();
void setGameParticleFile(SPLArcHdr* file);
SPLArcHdr* getGameParticleFile();
u32 allocateTexture(u32 size, bool is4x4);
u32 allocatePalette(u32 size, bool is4Pltt);

// ov127: how the video memory for textures is given away.
void initTextureMemory();               // for the banks that are textures now
u32 allocatePaletteMemory(u32 size, BOOL fromStart);
void allocateTextureMemory(u32* address, u32 size);

}
