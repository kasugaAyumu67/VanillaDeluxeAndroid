#pragma once

// The parts of the NITRO-System's sound library the game's code uses. Sequences (music) and sequence archives (sets of
// sound effects) have numbers in the game's sound archive; each plays on one of the archive's players.
#include "Nitro/Fs.hpp"

struct NNSSndSeqPlayer;
struct NNSSndHeap;
typedef NNSSndHeap* NNSSndHeapHandle;

struct NNSSndHandle {
    NNSSndSeqPlayer* player;        // NULL: nothing plays
};

struct NNSSndArcInfo;
struct NNSSndArcFat;

struct NNSSndArcHead {              // of the archive's file; offsets are from its start
    NNSBinaryFile file;
    u32 symbolOffset;               // the names of everything
    u32 symbolSize;
    u32 infoOffset;
    u32 infoSize;
    u32 fatOffset;
    u32 fatSize;
    u32 imageOffset;
    u32 imageSize;
};
CHECK_SIZEOF(NNSSndArcHead, 0x30);

struct NNSSndArc {
    NNSSndArcHead head;
    BOOL isFileOpen;
    FSFile file;
    FSFileID fileID;
    NNSSndArcFat* fat;
    void* symbols;                  // NULL: not loaded
    NNSSndArcInfo* info;
};
CHECK_SIZEOF(NNSSndArc, 0x90);

enum NNSSndCaptureOutputEffectType {
    NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL,
    NNS_SND_CAPTURE_OUTPUT_EFFECT_SURROUND,
    NNS_SND_CAPTURE_OUTPUT_EFFECT_HEADPHONE,
    NNS_SND_CAPTURE_OUTPUT_EFFECT_MONO
};

extern "C" {
void NNS_SndInit();
void NNS_SndMain();

NNSSndHeapHandle NNS_SndHeapCreate(void* start, u32 size);
s32 NNS_SndHeapSaveState(NNSSndHeapHandle heap);                // the new level
void NNS_SndHeapLoadState(NNSSndHeapHandle heap, s32 level);    // frees all that was loaded after it

void NNS_SndArcInit(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols);
BOOL NNS_SndArcInitWithResult(NNSSndArc* arc, const char* path, NNSSndHeapHandle heap, BOOL loadSymbols);
void NNS_SndArcInitOnMemory(NNSSndArc* arc, void* data);
NNSSndArc* NNS_SndArcSetCurrent(NNSSndArc* arc);                // returns the one before
BOOL NNS_SndArcLoadSeq(s32 seqNo, NNSSndHeapHandle heap);
BOOL NNS_SndArcLoadGroup(s32 groupNo, NNSSndHeapHandle heap);
BOOL NNS_SndArcPlayerSetup(NNSSndHeapHandle heap);
BOOL NNS_SndArcPlayerStartSeq(NNSSndHandle* handle, s32 seqNo);
BOOL NNS_SndArcPlayerStartSeqArc(NNSSndHandle* handle, s32 seqArcNo, s32 index);

void NNS_SndHandleInit(NNSSndHandle* handle);
BOOL NNS_SndPlayerCreateHeap(s32 playerNo, NNSSndHeapHandle heap, u32 size);
void NNS_SndPlayerSetPlayableSeqCount(s32 playerNo, s32 count);
void NNS_SndPlayerStopSeq(NNSSndHandle* handle, s32 fadeFrames);
void NNS_SndPlayerStopSeqBySeqArcIdx(s32 seqArcNo, s32 index, s32 fadeFrames);
void NNS_SndPlayerStopSeqByPlayerNo(s32 playerNo, s32 fadeFrames);
s32 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 playerNo);
void NNS_SndPlayerPause(NNSSndHandle* handle, BOOL paused);
void NNS_SndPlayerPauseAll(BOOL paused);
void NNS_SndPlayerSetVolume(NNSSndHandle* handle, s32 volume);
void NNS_SndPlayerMoveVolume(NNSSndHandle* handle, s32 volume, s32 frames);
void NNS_SndPlayerSetTempoRatio(NNSSndHandle* handle, s32 ratio);       // 0x100: as written
void NNS_SndPlayerSetTrackMute(NNSSndHandle* handle, u32 tracks, BOOL mute);
void NNS_SndPlayerSetTrackVolume(NNSSndHandle* handle, u32 tracks, s32 volume);
void NNS_SndPlayerSetTrackPitch(NNSSndHandle* handle, u32 tracks, s32 pitch);
void NNS_SndPlayerSetTrackPan(NNSSndHandle* handle, u32 tracks, s32 pan);
BOOL NNS_SndPlayerReadVariable(NNSSndHandle* handle, s32 number, s16* value);
BOOL NNS_SndPlayerWriteVariable(NNSSndHandle* handle, s32 number, s16 value);
BOOL NNS_SndPlayerWriteGlobalVariable(s32 number, s16 value);

void NNS_SndCaptureCreateThread(u32 priority);
BOOL NNS_SndCaptureStartOutputEffect(void* buffer, u32 size, NNSSndCaptureOutputEffectType type);
void NNS_SndCaptureStopOutputEffect();
void NNS_SndCaptureChangeOutputEffect(NNSSndCaptureOutputEffectType type);
}

struct SNDAlarmHandler {        // the sound processor's alarms, for SND_SetupAlarm
    void (*function)(void* arg);
    void* arg;
    u8 id;                      // another one each time the alarm is set
};
#define SND_ALARM_COUNT 8

#define SND_COMMAND_BLOCK 1     // waits when the other processor can't take more
#define SND_COMMAND_IMMEDIATE 2 // tells it at once

extern "C" {
void SND_StopTimer(u32 channels, u32 captures, u32 alarms, u32 flags);          // bits
u32 SND_GetCurrentCommandTag();
BOOL SND_FlushCommand(u32 flags);                               // hands over what was asked for so far
void SND_WaitForCommandProc(u32 tag);                           // until all up to there is done
}
