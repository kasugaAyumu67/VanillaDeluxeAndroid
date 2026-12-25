#pragma once

// The sound library under the NITRO-System's: it tells the console's other processor, which plays everything, what to do.
// A player here is one of the 16 sequencers there. Sets of players, tracks and channels are given as bits.
#include "Nitro/Fnd.hpp"
#include "Nitro/Snd.hpp"

#define SND_PLAYER_COUNT 16
#define SND_CHANNEL_COUNT 16
#define SND_CAPTURE_COUNT 2
#define SND_VARIABLE_COUNT 16
#define SND_COMMAND_COUNT 256
#define SND_TIMER_CLOCK 16756991            // a channel's timer counts so many steps a second

// ---------------------------------------------------------------- loudness: tenths of a decibel, 0 is full

#define SND_DECIBEL_MIN (-723)              // silence

extern "C" {
extern const s16 SNDi_DecibelTable[128];    // for a volume from 0 to 127
extern const u8 SNDi_ChannelVolumeTable[-SND_DECIBEL_MIN + 1];      // from SND_DECIBEL_MIN up: what a channel multiplies by
}

inline s32 SND_ToDecibel(s32 volume) { return SNDi_DecibelTable[volume]; }

// ---------------------------------------------------------------- files

struct SNDFileHead {
    NNSBinaryFile file;
    NNSBinaryBlock block;                   // the only one
};
CHECK_SIZEOF(SNDFileHead, 0x18);

struct SNDSeqData {
    SNDFileHead head;
    u32 dataOffset;                         // where the notes start
};

struct SNDWaveArc;

struct SNDWaveArcUse {                      // a bank's place for a wave archive
    SNDWaveArc* waveArc;
    SNDWaveArcUse* next;                    // the next place that has the same one
};

struct SNDBankData {                        // instruments
    SNDFileHead head;
    SNDWaveArcUse waveArcs[4];
    u32 instCount;
    u32 instOffsets[1];                     // SNDInstType in the low byte
};

struct SNDWaveArc {                         // samples
    SNDFileHead head;
    SNDWaveArcUse* firstUse;
    u32 reserved[7];
    u32 waveCount;
    u32 waveOffsets[1];                     // from the start, or an address for a sample that was loaded on its own
};

#define SND_WAVE_ARC_HEAD_SIZE 0x3C         // all before the offsets
#define SND_BANK_HEAD_SIZE 0x3C

enum SNDInstType {
    SND_INST_PCM = 1,
    SND_INST_PSG,
    SND_INST_NOISE,
    SND_INST_DIRECT_PCM,
    SND_INST_NULL,
    SND_INST_DRUM_SET = 16,                 // an instrument for each key
    SND_INST_KEY_SPLIT = 17                 // for ranges of keys
};

struct SNDInstParam {
    u16 wave;
    u16 waveArc;                            // 0 to 3, one of the bank's
    u8 originalKey;
    u8 attack;
    u8 decay;
    u8 sustain;
    u8 release;
    u8 pan;
};
CHECK_SIZEOF(SNDInstParam, 0xA);

struct SNDInstData {
    u8 type;                                // SNDInstType
    SNDInstParam param;
};
CHECK_SIZEOF(SNDInstData, 0xC);

struct SNDDrumSet {
    u8 firstKey;
    u8 lastKey;
    SNDInstData insts[1];
};

struct SNDKeySplit {
    u8 lastKeys[8];                         // of each range; 0: there are no more
    SNDInstData insts[1];
};

struct SNDInstPos {                         // where a walk through a bank's instruments is
    u32 inst;
    u32 part;                               // in a drum set or key split
};

// ---------------------------------------------------------------- commands

enum SNDCommandID {
    SND_COMMAND_STOP_SEQ = 0x01,
    SND_COMMAND_PREPARE_SEQ = 0x02,
    SND_COMMAND_START_PREPARED_SEQ = 0x03,
    SND_COMMAND_PAUSE_SEQ = 0x04,
    SND_COMMAND_PLAYER_PARAM = 0x06,
    SND_COMMAND_TRACK_PARAM = 0x07,
    SND_COMMAND_MUTE_TRACK = 0x08,
    SND_COMMAND_ALLOCATABLE_CHANNEL = 0x09,
    SND_COMMAND_PLAYER_LOCAL_VAR = 0x0A,
    SND_COMMAND_PLAYER_GLOBAL_VAR = 0x0B,
    SND_COMMAND_START_TIMER = 0x0C,
    SND_COMMAND_STOP_TIMER = 0x0D,
    SND_COMMAND_SETUP_CHANNEL_PCM = 0x0E,
    SND_COMMAND_SETUP_CAPTURE = 0x11,
    SND_COMMAND_SETUP_ALARM = 0x12,
    SND_COMMAND_CHANNEL_VOLUME = 0x14,
    SND_COMMAND_SURROUND_DECAY = 0x16,
    SND_COMMAND_OUTPUT_SELECTOR = 0x19,
    SND_COMMAND_LOCK_CHANNEL = 0x1A,
    SND_COMMAND_UNLOCK_CHANNEL = 0x1B,
    SND_COMMAND_SHARED_WORK = 0x1D,
    SND_COMMAND_INVALIDATE_SEQ = 0x1E,      // these three: the memory is needed for something else
    SND_COMMAND_INVALIDATE_BANK = 0x1F,
    SND_COMMAND_INVALIDATE_WAVE = 0x20
};

struct SNDCommand {
    SNDCommand* next;
    u32 id;                                 // SNDCommandID
    u32 args[4];
};
CHECK_SIZEOF(SNDCommand, 0x18);

struct SNDPlayerWork {
    s16 variables[SND_VARIABLE_COUNT];
    u32 tickCounter;
};
CHECK_SIZEOF(SNDPlayerWork, 0x24);

struct SNDSharedWork {                      // the other processor writes it
    u32 finishedCommandTag;
    u32 playerStatus;                       // a bit for each that plays
    u16 channelStatus;
    u16 captureStatus;
    u32 unkC[5];
    SNDPlayerWork players[SND_PLAYER_COUNT];
    s16 globalVariables[SND_VARIABLE_COUNT];
};
CHECK_SIZEOF(SNDSharedWork, 0x280);

enum SNDWaveFormat { SND_WAVE_PCM8, SND_WAVE_PCM16 };
enum SNDCaptureFormat { SND_CAPTURE_PCM16, SND_CAPTURE_PCM8 };
enum SNDChannelLoop { SND_LOOP_REPEAT = 1, SND_LOOP_ONCE };

enum SNDOutput {                            // what the console's speakers get
    SND_OUTPUT_MIXER,
    SND_OUTPUT_CHANNEL_1,                   // for the left side
    SND_OUTPUT_CHANNEL_3                    // for the right side
};

enum SNDOutputBypass { SND_CHANNEL_TO_MIXER, SND_CHANNEL_NOT_TO_MIXER };

enum SNDPlayerParam {                       // places in the other processor's data of a player and a track
    SND_PLAYER_PARAM_PRIORITY = 4,
    SND_PLAYER_PARAM_VOLUME = 6,
    SND_PLAYER_PARAM_TEMPO_RATIO = 0x1A
};

enum SNDTrackParam {
    SND_TRACK_PARAM_PAN = 9,
    SND_TRACK_PARAM_VOLUME = 0xA,
    SND_TRACK_PARAM_PITCH = 0xC
};

extern "C" {
void SND_Init();
void SND_CommandInit();
void SND_AlarmInit();

SNDCommand* SND_AllocCommand(u32 flags);    // SND_COMMAND_BLOCK: waits for one
void SND_PushCommand(SNDCommand* command);
SNDCommand* SND_RecvCommandReply(u32 flags);    // takes back what is done
BOOL SND_IsFinishedCommandTag(u32 tag);
s32 SND_CountFreeCommand();
s32 SND_CountReservedCommand();             // not told yet
s32 SND_CountWaitingCommand();              // told, but not done
void PushCommand_impl(u32 id, u32 arg0, u32 arg1, u32 arg2, u32 arg3);

void SND_PrepareSeq(s32 player, const void* notes, u32 offset, const SNDBankData* bank);
void SND_StartPreparedSeq(s32 player);
void SND_StopSeq(s32 player);
void SND_PauseSeq(s32 player, BOOL paused);
void SND_SetPlayerTempoRatio(s32 player, s32 ratio);
void SND_SetPlayerVolume(s32 player, s32 decibel);
void SND_SetPlayerChannelPriority(s32 player, s32 priority);
void SND_SetPlayerLocalVariable(s32 player, s32 number, s16 value);
void SND_SetPlayerGlobalVariable(s32 number, s16 value);
void SND_SetTrackVolume(s32 player, u32 tracks, s32 decibel);
void SND_SetTrackPitch(s32 player, u32 tracks, s32 pitch);
void SND_SetTrackPan(s32 player, u32 tracks, s32 pan);
void SND_SetTrackMute(s32 player, u32 tracks, BOOL mute);
void SND_SetTrackAllocatableChannel(s32 player, u32 tracks, u32 channels);
void SNDi_SetPlayerParam(s32 player, u32 param, u32 value, s32 size);
void SNDi_SetTrackParam(s32 player, u32 tracks, u32 param, u32 value, s32 size);

void SND_StartTimer(u32 channels, u32 captures, u32 alarms, u32 flags);
void SND_LockChannel(u32 channels, u32 flags);      // sequences don't take them any more
void SND_UnlockChannel(u32 channels, u32 flags);
void SND_SetChannelVolume(u32 channels, s32 volume, s32 shift);     // as SND_CalcChannelVolume gives them
void SND_SetupChannelPcm(s32 channel, SNDWaveFormat format, const void* data, SNDChannelLoop loop, u32 loopStart, u32 loopWords,
                         s32 volume, s32 shift, s32 timer, s32 pan);
void SND_SetupCapture(s32 capture, SNDCaptureFormat format, void* buffer, u32 words, BOOL loop, s32 input, s32 output);
void SND_SetupAlarm(s32 alarm, u32 delay, u32 period, void (*function)(void* arg), void* arg);
void SND_SetOutputSelector(SNDOutput left, SNDOutput right, SNDOutputBypass channel1, SNDOutputBypass channel3);
void SNDi_SetSurroundDecay(s32 decay);
void SND_InvalidateSeqData(const void* start, const void* end);
void SND_InvalidateBankData(const void* start, const void* end);
void SND_InvalidateWaveData(const void* start, const void* end);

u32 SND_GetPlayerStatus();
s16 SND_GetPlayerLocalVariable(s32 player, s32 number);
u32 SNDi_GetFinishedCommandTag();
void SNDi_InitSharedWork(SNDSharedWork* work);
u16 SND_CalcChannelVolume(s32 decibel);     // the factor, and in the upper byte a shift: 0 to 3

u8 SNDi_SetAlarmHandler(s32 alarm, void (*function)(void* arg), void* arg);     // the id for this time
void SNDi_IncAlarmId(s32 alarm);
extern SNDAlarmHandler SNDi_AlarmHandlers[SND_ALARM_COUNT];

void SND_AssignWaveArc(SNDBankData* bank, s32 index, SNDWaveArc* waveArc);
void SND_DestroyBank(SNDBankData* bank);
void SND_DestroyWaveArc(SNDWaveArc* waveArc);
SNDInstPos SND_GetFirstInstDataPos(const SNDBankData* bank);
BOOL SND_GetNextInstData(const SNDBankData* bank, SNDInstData* inst, SNDInstPos* pos);
u32 SND_GetWaveDataCount(const SNDWaveArc* waveArc);
void* SND_GetWaveDataAddress(const SNDWaveArc* waveArc, u32 index);     // NULL: not loaded
void SND_SetWaveDataAddress(SNDWaveArc* waveArc, u32 index, const void* data);
}
