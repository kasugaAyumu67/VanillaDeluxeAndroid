#pragma once

// What the parts of the NITRO-System's sound library share.
#include "Nitro/Os.hpp"
#include "Nitro/Pm.hpp"
#include "Nitro/SndDriver.hpp"

// ---------------------------------------------------------------- values that change over time

struct NNSSndFader {
    s32 origin;
    s32 target;
    s32 counter;
    s32 frames;
};
CHECK_SIZEOF(NNSSndFader, 0x10);

#define NNSI_SND_FADER_SHIFT 8              // for volumes

extern "C" {
void NNSi_SndFaderInit(NNSSndFader* fader);
void NNSi_SndFaderSet(NNSSndFader* fader, s32 target, s32 frames);
s32 NNSi_SndFaderGet(const NNSSndFader* fader);
void NNSi_SndFaderUpdate(NNSSndFader* fader);
BOOL NNSi_SndFaderIsFinished(const NNSSndFader* fader);
}

// ---------------------------------------------------------------- players of sequences

#define NNS_SND_PLAYER_COUNT 32
#define NNS_SND_VOLUME_MAX 127

struct NNSSndPlayer {                       // one of the archive's, which can play several sequences
    NNSFndList sequences;                   // the least important first
    NNSFndList heaps;                       // that no sequence has now
    u32 playableCount;
    u32 allocatableChannels;                // 0: all
    u8 volume;
};
CHECK_SIZEOF(NNSSndPlayer, 0x24);

struct NNSSndPlayerHeap {                   // memory for what a sequence needs; the heap itself comes after this
    NNSFndLink link;
    NNSSndHeapHandle heap;
    NNSSndSeqPlayer* sequence;              // that has it
    s32 playerNo;
};
CHECK_SIZEOF(NNSSndPlayerHeap, 0x14);

enum NNSSndSeqStatus { NNS_SND_SEQ_STOPPED, NNS_SND_SEQ_PLAYING, NNS_SND_SEQ_FADING_OUT };
enum NNSSndSeqKind { NNS_SND_SEQ_KIND_NONE, NNS_SND_SEQ_KIND_SEQ, NNS_SND_SEQ_KIND_SEQARC };

struct NNSSndSeqPlayer {                    // a sequence that plays
    NNSSndHandle* handle;                   // NULL: the program doesn't need it any more
    NNSSndPlayer* player;
    NNSSndPlayerHeap* heap;
    NNSFndLink playerLink;
    NNSFndLink link;                        // with all that play, or all that are free
    NNSSndFader fader;
    u8 status;                              // NNSSndSeqStatus
    bool isStarted;                         // the other processor has begun
    u8 isPaused;
    bool isPrepared;                        // it starts at the end of the frame
    u32 commandTag;
    u16 kind;                               // NNSSndSeqKind
    u16 unk36;
    u16 seqNo;                              // for NNS_SND_SEQ_KIND_SEQARC the archive's
    u16 index;                              // in the archive
    u8 playerNo;                            // of the other processor's 16
    u8 priority;
    s16 decibel;                            // the other processor has this volume
    u8 initialVolume;
    u8 volume;
};
CHECK_SIZEOF(NNSSndSeqPlayer, 0x44);

extern "C" {
void NNSi_SndPlayerInit();
void NNSi_SndPlayerMain();
NNSSndSeqPlayer* NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle* handle, s32 playerNo, s32 priority);
void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer* sequence);
NNSSndHeapHandle NNSi_SndPlayerAllocHeap(s32 playerNo, NNSSndSeqPlayer* sequence);
BOOL NNSi_SndPlayerStartSeq(NNSSndSeqPlayer* sequence, const void* notes, u32 offset, const SNDBankData* bank);
void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer* sequence, s32 fadeFrames);
void NNSi_SndPlayerPause(NNSSndSeqPlayer* sequence, BOOL paused);

void NNS_SndPlayerSetSeqNo(NNSSndHandle* handle, s32 seqNo);
void NNS_SndPlayerSetSeqArcNo(NNSSndHandle* handle, s32 seqArcNo, s32 index);
void NNS_SndPlayerSetInitialVolume(NNSSndHandle* handle, s32 volume);
void NNS_SndPlayerSetChannelPriority(NNSSndHandle* handle, s32 priority);
void NNS_SndPlayerSetAllocatableChannel(s32 playerNo, u32 channels);
void NNS_SndHandleReleaseSeq(NNSSndHandle* handle);
void NNS_SndPlayerSetTrackVolume(NNSSndHandle* handle, u32 tracks, s32 volume);
void NNS_SndPlayerSetTrackPitch(NNSSndHandle* handle, u32 tracks, s32 pitch);
void NNS_SndPlayerStopSeqByPlayerNo(s32 playerNo, s32 fadeFrames);
s32 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 playerNo);
}

// ---------------------------------------------------------------- memory

typedef void (*NNSSndHeapDisposeCallback)(void* memory, u32 size, u32 data1, u32 data2);

struct NNSSndHeap {
    NNSFndHeapHandle frameHeap;
    NNSFndList sections;                    // one for each saved state, and one for what comes after
};
CHECK_SIZEOF(NNSSndHeap, 0x10);

extern "C" {
void NNS_SndHeapDestroy(NNSSndHeapHandle heap);
void NNS_SndHeapClear(NNSSndHeapHandle heap);
void* NNS_SndHeapAlloc(NNSSndHeapHandle heap, u32 size, NNSSndHeapDisposeCallback callback, u32 data1, u32 data2);
}

// ---------------------------------------------------------------- sound archives

struct NNSSndArcOffsetTable {
    u32 count;
    u32 offsets[1];                         // from the start of NNSSndArcInfo; 0: no such thing
};

struct NNSSndArcInfo {
    NNSBinaryBlock block;
    u32 seqTable;                           // offsets of tables from here
    u32 seqArcTable;
    u32 bankTable;
    u32 waveArcTable;
    u32 playerTable;
    u32 groupTable;
};

struct NNSSndArcFile {
    u32 offset;
    u32 size;
    void* address;                          // NULL: not loaded
    u32 reserved;
};
CHECK_SIZEOF(NNSSndArcFile, 0x10);

struct NNSSndArcFat {
    NNSBinaryBlock block;
    u32 count;
    NNSSndArcFile files[1];
};

struct NNSSndSeqParam {
    u16 bankNo;
    u8 volume;
    u8 channelPriority;
    u8 playerPriority;
    u8 playerNo;
    u16 reserved;
};
CHECK_SIZEOF(NNSSndSeqParam, 8);

struct NNSSndArcSeqInfo {
    u32 fileNo;
    NNSSndSeqParam param;
};

struct NNSSndArcSeqArcInfo {
    u32 fileNo;
};

struct NNSSndArcBankInfo {
    u32 fileNo;
    u16 waveArcNos[4];                      // NNS_SND_ARC_NO_WAVE_ARC
};
#define NNS_SND_ARC_NO_WAVE_ARC 0xFFFF

struct NNSSndArcWaveArcInfo {
    u32 fileNo : 24;
    u32 loadsWaves : 1;                     // only those that the bank uses
    u32 : 7;
};
CHECK_SIZEOF(NNSSndArcWaveArcInfo, 4);

struct NNSSndArcPlayerInfo {
    u8 playableCount;
    u8 reserved;
    u16 allocatableChannels;
    u32 heapSize;                           // 0: none
};

enum NNSSndArcGroupItemType {
    NNS_SND_ARC_GROUP_SEQ,
    NNS_SND_ARC_GROUP_BANK,
    NNS_SND_ARC_GROUP_WAVE_ARC,
    NNS_SND_ARC_GROUP_SEQARC
};

struct NNSSndArcGroupItem {
    u8 type;                                // NNSSndArcGroupItemType
    u8 loads;                               // NNSSndArcLoads
    u32 index;
};
CHECK_SIZEOF(NNSSndArcGroupItem, 8);

struct NNSSndArcGroupInfo {
    u32 count;
    NNSSndArcGroupItem items[1];
};

struct NNSSndSeqArcSeqInfo {                // a sequence in a sequence archive
    u32 offset;                             // of its notes; -1: no such sequence
    NNSSndSeqParam param;
};
CHECK_SIZEOF(NNSSndSeqArcSeqInfo, 0xC);

struct NNSSndSeqArc {
    SNDFileHead head;
    u32 dataOffset;
    u32 count;
    NNSSndSeqArcSeqInfo sequences[1];
};

enum NNSSndArcLoads {                       // what is loaded; what isn't has to be there already
    NNS_SND_ARC_LOAD_SEQ = 1,
    NNS_SND_ARC_LOAD_BANK = 2,
    NNS_SND_ARC_LOAD_WAVE = 4,
    NNS_SND_ARC_LOAD_SEQARC = 8,
    NNS_SND_ARC_LOAD_ALL = 0xFF
};

enum NNSSndArcLoadResult {
    NNS_SND_ARC_LOAD_SUCCESS,
    NNS_SND_ARC_LOAD_BAD_GROUP_NO,
    NNS_SND_ARC_LOAD_BAD_SEQ_NO,
    NNS_SND_ARC_LOAD_BAD_SEQARC_NO,
    NNS_SND_ARC_LOAD_BAD_BANK_NO,
    NNS_SND_ARC_LOAD_BAD_WAVE_ARC_NO,
    NNS_SND_ARC_LOAD_SEQ_FAILED,
    NNS_SND_ARC_LOAD_SEQARC_FAILED,
    NNS_SND_ARC_LOAD_BANK_FAILED,
    NNS_SND_ARC_LOAD_WAVE_FAILED
};

extern "C" {
extern NNSSndArc* sCurrent;

NNSSndArc* NNS_SndArcGetCurrent();
const NNSSndArcSeqInfo* NNS_SndArcGetSeqInfo(s32 seqNo);
const NNSSndArcSeqArcInfo* NNS_SndArcGetSeqArcInfo(s32 seqArcNo);
const NNSSndArcBankInfo* NNS_SndArcGetBankInfo(s32 bankNo);
const NNSSndArcWaveArcInfo* NNS_SndArcGetWaveArcInfo(s32 waveArcNo);
const NNSSndArcPlayerInfo* NNS_SndArcGetPlayerInfo(s32 playerNo);
const NNSSndArcGroupInfo* NNS_SndArcGetGroupInfo(s32 groupNo);
u32 NNS_SndArcGetFileSize(u32 fileNo);
s32 NNS_SndArcReadFile(u32 fileNo, void* to, s32 size, s32 offset);     // how much it was; -1: an error
void* NNS_SndArcGetFileAddress(u32 fileNo);
void NNS_SndArcSetFileAddress(u32 fileNo, void* address);
const NNSSndSeqArcSeqInfo* NNSi_SndSeqArcGetSeqInfo(const NNSSndSeqArc* seqArc, s32 index);

// These give the address in the last argument. isKept: the archive remembers it, and nothing is loaded twice.
NNSSndArcLoadResult NNSi_SndArcLoadGroup(s32 groupNo, NNSSndHeapHandle heap);
NNSSndArcLoadResult NNSi_SndArcLoadSeq(s32 seqNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDSeqData** seq);
NNSSndArcLoadResult NNSi_SndArcLoadSeqArc(s32 seqArcNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, NNSSndSeqArc** seqArc);
NNSSndArcLoadResult NNSi_SndArcLoadBank(s32 bankNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDBankData** bank);
NNSSndArcLoadResult NNSi_SndArcLoadWaveArc(s32 waveArcNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDWaveArc** waveArc);
void* NNSi_SndArcLoadFile(u32 fileNo, NNSSndHeapDisposeCallback callback, u32 data1, u32 data2, NNSSndHeapHandle heap);
}

// ---------------------------------------------------------------- what is only there once

extern "C" {
void NNSi_SndInitResourceMgr();
BOOL NNS_SndLockChannel(u32 channels);      // false: something has one of them
void NNS_SndUnlockChannel(u32 channels);
BOOL NNS_SndLockCapture(u32 captures);
void NNS_SndUnlockCapture(u32 captures);
s32 NNS_SndAllocAlarm();                    // -1: there is none
void NNS_SndFreeAlarm(s32 alarm);
}

// ---------------------------------------------------------------- the hardware that records what plays

enum NNSSndCaptureType {
    NNSI_SND_CAPTURE_REVERB,
    NNSI_SND_CAPTURE_EFFECT,                // what plays goes through the callback
    NNSI_SND_CAPTURE_SAMPLING
};

typedef void (*NNSSndCaptureCallback)(void* left, void* right, u32 size, SNDCaptureFormat format, void* arg);

extern "C" {
void NNSi_SndCaptureInit();
void NNSi_SndCaptureMain();
BOOL NNSi_SndCaptureStart(NNSSndCaptureType type, void* left, void* right, u32 size, SNDCaptureFormat format, s32 input,
                          s32 output, BOOL loop, s32 rate, s32 volume, s32 panLeft, s32 panRight, s32 blockCount,
                          NNSSndCaptureCallback callback, void* arg);
void NNSi_SndCaptureStop();
void NNSi_SndCaptureBeginSleep();
void NNSi_SndCaptureEndSleep();
BOOL NNS_SndCaptureStartEffect(void* buffer, u32 size, SNDCaptureFormat format, s32 rate, s32 blockCount,
                               NNSSndCaptureCallback callback, void* arg);
void NNS_SndCaptureStopEffect();
void NNS_SndCaptureStopOutputEffect();
}

// ---------------------------------------------------------------- sound that is read while it plays

struct NNSSndStrm {
    NNSFndLink link;
    PMSleepCallbackInfo preSleep;
    PMSleepCallbackInfo postSleep;
    u32 unk20;
    s32 isActive : 1;
    s32 isStarted : 1;
    s32 : 30;
    u32 unk28[5];
    s32 decibel;
    s32 alarm;
    u32 channels;
    s32 channelCount;
    u8 channelNos[SND_CHANNEL_COUNT];
};

extern "C" {
void NNS_SndStrmStart(NNSSndStrm* stream);
void NNS_SndStrmStop(NNSSndStrm* stream);
void NNS_SndStrmSetVolume(NNSSndStrm* stream, s32 decibel);
void NNS_SndStrmFreeChannel(NNSSndStrm* stream);
void NNSi_SndArcStrmMain();
}
