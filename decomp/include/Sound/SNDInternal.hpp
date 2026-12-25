#pragma once

#include "Nitro/Snd.hpp"

// Numbers of the music and the groups of sound effects, with their names in the game's sound archive. Only those the
// code of Sound uses.
enum Music {
    BGM_NONE = -1,
    BGM_MUTEKI = 0x02,              // invincible
    BGM_HUGE = 0x03,                // mega mushroom
    BGM_COURSE_CLEAR = 0x04,
    BGM_DOWN = 0x05,                // a life lost
    BGM_SABAKU = 0x06,              // desert
    BGM_BOSS = 0x07,
    BGM_VS_LOSE_FANFARE = 0x08,
    BGM_CHIKA = 0x09,               // underground
    BGM_WATER3 = 0x0B,
    BGM_KAZAN_SOTO = 0x0C,          // volcano
    BGM_SAMPLE = 0x0D,
    BGM_SANBASHI = 0x0E,            // pier
    BGM_KUPPAJR = 0x0F,             // Bowser Jr.
    BGM_SWITCH = 0x12,              // the seconds after a ! or P switch
    BGM_FINAL_CLEAR = 0x13,
    BGM_GAMEOVER = 0x14,
    BGM_FINAL_KUPPA = 0x15,         // the giant Bowser
    BGM_BOSS_CLEAR = 0x16,
    BGM_ATHLETIC = 0x18,
    BGM_CHIJOU_CONT = 0x1A,         // overworld
    BGM_SELECT = 0x1B,              // the title screen's menus
    BGM_GOAL_FANFARE2 = 0x1C,
    BGM_FANFARE_KINO = 0x1D,        // in a Toad house
    BGM_VS_SELECT = 0x1F,           // the menus of Mario vs. Luigi
    BGM_VS_FAN_LOOP = 0x20,
    BGM_VS_WIN = 0x21,
    BGM_VS_LOSE = 0x22,
    BGM_WORLD1 = 0x64,
    BGM_WORLD2 = 0x65,
    BGM_WORLD3 = 0x66,
    BGM_WORLD4 = 0x67,
    BGM_WORLD5 = 0x68,
    BGM_WORLD7 = 0x6A,
    BGM_WORLD8 = 0x6B,
    BGM_ENDING = 0x6C,
    BGM_OPENING_DEMO1 = 0x6D,       // a new game's opening
    BGM_OPENING_DEMO2 = 0x6E,
    BGM_KUPPACLEAR_DEMO = 0x6F,     // after the last Bowser
    BGM_COUNT = 0x70
};

enum SoundGroup {
    GROUP_MENU_SE = 0x00,
    GROUP_ALL_SE = 0x01,
    GROUP_REGI_SE = 0x04,           // always loaded
    GROUP_ENDING = 0x05,
    GROUP_VS_SE = 0x06,
    GROUP_M13 = 0x07,               // what stages without a group of their own take
    GROUP_Q22_01 = 0x12,
    GROUP_N38_03 = 0x21,
    GROUP_VS_PREDOWNLOAD = 0x24,
    GROUP_TITLE_SE = 0x2E,
    GROUP_MARIO_VOICE = 0x2F,
    GROUP_LUIGI_VOICE = 0x30,
    GROUP_VS_COMMON_MARIO_VOICE = 0x33,
    GROUP_VS_COMMON_LUIGI_VOICE = 0x34,
    GROUP_N38_02 = 0x35,
    SOUND_GROUP_COUNT = 0x39
};

#define TEMPO_NORMAL 0x100
#define TEMPO_HURRY_UP 0x166        // less than 100 seconds left

namespace SND {

// The layer that talks to the sound library.
namespace Internal {

enum SFXMode {
    Retrigger,                      // from its start, also when it plays already
    Continuous,                     // starts when it doesn't play; stops when a frame doesn't ask for it
    Unique                          // another one, unless all emitters are taken
};

enum { EMITTER_COUNT = 16 };

struct SFXParams {
    s32 x;                          // pixels on the screen
    s32 y;
    s32 parameter;                  // a volume or a number, for the few sounds that take one
};
CHECK_SIZEOF(SFXParams, 0xC);

struct SFXEmitter {
    NNSSndHandle handle;
    s32 seqArcIndex;                // what it plays; -1: nothing
    s32 seqArcNo;
    BOOL continuous;
    BOOL requested;                 // this frame
};
CHECK_SIZEOF(SFXEmitter, 0x14);

struct SeqPlayer {
    NNSSndHandle handle;
    BOOL paused;
    BOOL started;                   // never read
    u32 unusedC;
};
CHECK_SIZEOF(SeqPlayer, 0x10);

extern const char soundArchivePath[];
extern const char* soundArchivePaths[1];
extern s32 subTempoRatio;
extern s32 mainTempoRatio;

extern s32 currentSfxGroupID;
extern BOOL ignoreSeq;              // startSeq() only pretends; never set
extern BOOL heapCreated;
extern BOOL initializedMB;          // sound effects can be played before the archive is there
extern s32 lastContinuousPan;       // how far from the screen's middle the last one that moves was, in pixels
extern NNSSndArc* lastSoundArchive;
extern s32 unused0;
extern NNSSndHeapHandle soundHeap;
extern BOOL initialized;
extern BOOL world8AllTracks;        // the world map's music with all its tracks
extern BOOL useLuigiSounds;
extern NNSSndCaptureOutputEffectType outputEffect;
extern s32 scheduledSeqTimer;       // frames until the music starts, while the one before fades out; -1: none waits
extern s32 currentHeapState;        // levels of the sound heap
extern s32 initialHeapState;
extern s32 currentSeqID;
extern s32 musicOverride;           // instead of any area's own music; -1: none, -2: silence
extern s32 sfxVolume;
extern BOOL sleepEnded;             // the sound for the end of sleep mode plays
extern BOOL sleepStarted;
extern BOOL sleepFade;              // the music is silent for sleep mode
extern BOOL hurryUpFade;            // the music is silent for the hurry-up sound
extern BOOL hurryUpTempo;
extern s32 seqVolume;
extern s32 currentSeqPlayerID;
extern s32 currentSfxEmitterID;
extern s16 seqPlayerVariables[4];
extern SeqPlayer seqPlayerPool[2];  // only the first one is used
extern NNSSndArc soundArchive;
extern NNSSndArc mbSoundArchive;
extern SFXEmitter sfxEmitterPool[EMITTER_COUNT];

void createHeap(void* start, u32 size);
void initialize();
void initializeMB(void* archive);
void initArchive();
void switchArchive(u32 id);                     // 0: the game's, 1: the downloaded game's
BOOL startOutputEffect(void* buffer, u32 size);
void setOutputEffect(NNSSndCaptureOutputEffectType effect);

// Load into the sound heap, on top of what is there.
BOOL loadSeq(s32 seqID);
BOOL loadGroup(s32 id);                         // with the player's voice
BOOL loadSFXGroup(s32 id);                      // unless it is there
BOOL createBossHeap();                          // reserves the memory for a sequence the archive's player loads itself
void resetHeap();
void unload(u32 count);                         // the last levels
void unloadAll();                               // what came after the last sequence

void updateSound();                             // every frame
void updateMusicEvents(s32 events[4]);

bool startSeq(s32 id);
bool resumeSeq(s32 framesMain, s32 framesSecondary);    // the second player's fades out
void stopSeq(s32 frames);
void pauseSeq(bool paused);                     // and all sound effects
bool isSeqPlaying();
bool setTempoRatio(s32 ratio);
bool setTempoRatio(NNSSndHandle* handle, s32 ratio);
void fadeSeqVolume(s32 targetVolume, s32 frames);
void setWorld8AllTracks(bool all);

bool playSFX(s32 seqArcIndex, s32 seqArcNo, SFXParams* params, SFXMode mode);
bool startSFXEmitter(s32 seqArcIndex, s32 seqArcNo, SFXParams* params, SFXMode mode);
void stopSFXEmitter(s32 seqArcIndex, s32 seqArcNo);
void stopAllSFXEmitters(s32 frames);
SFXEmitter* findFreeSFXEmitter(bool recycleLast);
SFXEmitter* findActiveSFXEmitter(s32 seqArcNo, s32 seqArcIndex);
void setPlayerVoiceCount(u32 playerCount);
void setLuigiSounds(BOOL enabled);

s32 wrap(s32 value, s32 min, s32 max);          // to min <= value < max, once
s32 clamp(s32 value, s32 min, s32 max);
s32 abs(s32 value);
bool inRange(s32 value, s32 min, s32 max);

}
}
