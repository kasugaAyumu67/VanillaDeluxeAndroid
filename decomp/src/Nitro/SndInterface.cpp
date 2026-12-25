#include "Nitro/SndDriver.hpp"
#include "Nitro/Os.hpp"

// What can be asked for. Everything goes to the other processor as a command, in this order.

extern "C" {
extern OSMutex SNDi_Mutex;
extern BOOL SNDi_IsInitialized;
void SNDi_LockMutex();
void SNDi_UnlockMutex();

OSMutex SNDi_Mutex;
BOOL SNDi_IsInitialized;
}

void PushCommand_impl(u32 id, u32 arg0, u32 arg1, u32 arg2, u32 arg3)
{
    SNDCommand* command = SND_AllocCommand(SND_COMMAND_BLOCK);
    if (command == NULL)
        return;
    command->id = id;
    command->args[0] = arg0;
    command->args[1] = arg1;
    command->args[2] = arg2;
    command->args[3] = arg3;
    SND_PushCommand(command);
}

void SNDi_SetSurroundDecay(s32 decay)
{
    PushCommand_impl(SND_COMMAND_SURROUND_DECAY, decay, 0, 0, 0);
}

void SNDi_SetTrackParam(s32 player, u32 tracks, u32 param, u32 value, s32 size)
{
    PushCommand_impl(SND_COMMAND_TRACK_PARAM, player | size << 24, tracks, param, value);
}

void SNDi_SetPlayerParam(s32 player, u32 param, u32 value, s32 size)
{
    PushCommand_impl(SND_COMMAND_PLAYER_PARAM, player, param, value, size);
}

void SND_SetOutputSelector(SNDOutput left, SNDOutput right, SNDOutputBypass channel1, SNDOutputBypass channel3)
{
    PushCommand_impl(SND_COMMAND_OUTPUT_SELECTOR, left, right, channel1, channel3);
}

void SND_InvalidateWaveData(const void* start, const void* end)
{
    PushCommand_impl(SND_COMMAND_INVALIDATE_WAVE, (u32)start, (u32)end, 0, 0);
}

void SND_InvalidateBankData(const void* start, const void* end)
{
    PushCommand_impl(SND_COMMAND_INVALIDATE_BANK, (u32)start, (u32)end, 0, 0);
}

void SND_InvalidateSeqData(const void* start, const void* end)
{
    PushCommand_impl(SND_COMMAND_INVALIDATE_SEQ, (u32)start, (u32)end, 0, 0);
}

void SND_SetupChannelPcm(s32 channel, SNDWaveFormat format, const void* data, SNDChannelLoop loop, u32 loopStart,
                         u32 loopWords, s32 volume, s32 shift, s32 timer, s32 pan)
{
    PushCommand_impl(SND_COMMAND_SETUP_CHANNEL_PCM, channel | timer << 16, (u32)data,
                     loopWords | volume << 24 | shift << 22, loopStart | loop << 26 | format << 24 | pan << 16);
}

void SND_SetChannelVolume(u32 channels, s32 volume, s32 shift)
{
    PushCommand_impl(SND_COMMAND_CHANNEL_VOLUME, channels, volume, shift, 0);
}

void SND_UnlockChannel(u32 channels, u32 flags)
{
    PushCommand_impl(SND_COMMAND_UNLOCK_CHANNEL, channels, flags, 0, 0);
}

void SND_LockChannel(u32 channels, u32 flags)
{
    PushCommand_impl(SND_COMMAND_LOCK_CHANNEL, channels, flags, 0, 0);
}

void SND_SetTrackMute(s32 player, u32 tracks, BOOL mute)
{
    PushCommand_impl(SND_COMMAND_MUTE_TRACK, player, tracks, mute, 0);
}

void SND_SetupAlarm(s32 alarm, u32 delay, u32 period, void (*function)(void* arg), void* arg)
{
    u8 id = SNDi_SetAlarmHandler(alarm, function, arg);
    PushCommand_impl(SND_COMMAND_SETUP_ALARM, alarm, delay, period, id);
}

void SND_SetupCapture(s32 capture, SNDCaptureFormat format, void* buffer, u32 words, BOOL loop, s32 input, s32 output)
{
    PushCommand_impl(SND_COMMAND_SETUP_CAPTURE, (u32)buffer, words,
                     capture << 31 | format << 30 | loop << 29 | input << 28 | output << 27, 0);
}

void SND_StopTimer(u32 channels, u32 captures, u32 alarms, u32 flags)
{
    u32 rest = alarms;
    for (s32 i = 0; i < SND_ALARM_COUNT && rest != 0; i++, rest >>= 1) {
        if (rest & 1)
            SNDi_IncAlarmId(i);         // one that is under way doesn't count any more
    }
    PushCommand_impl(SND_COMMAND_STOP_TIMER, channels, captures, alarms, flags);
}

void SND_StartTimer(u32 channels, u32 captures, u32 alarms, u32 flags)
{
    PushCommand_impl(SND_COMMAND_START_TIMER, channels, captures, alarms, flags);
}

void SND_SetTrackAllocatableChannel(s32 player, u32 tracks, u32 channels)
{
    PushCommand_impl(SND_COMMAND_ALLOCATABLE_CHANNEL, player, tracks, channels, 0);
}

void SND_SetTrackPan(s32 player, u32 tracks, s32 pan)
{
    SNDi_SetTrackParam(player, tracks, SND_TRACK_PARAM_PAN, pan, 1);
}

void SND_SetTrackPitch(s32 player, u32 tracks, s32 pitch)
{
    SNDi_SetTrackParam(player, tracks, SND_TRACK_PARAM_PITCH, pitch, 2);
}

void SND_SetTrackVolume(s32 player, u32 tracks, s32 decibel)
{
    SNDi_SetTrackParam(player, tracks, SND_TRACK_PARAM_VOLUME, decibel, 2);
}

void SND_SetPlayerGlobalVariable(s32 number, s16 value)
{
    PushCommand_impl(SND_COMMAND_PLAYER_GLOBAL_VAR, number, value, 0, 0);
}

void SND_SetPlayerLocalVariable(s32 player, s32 number, s16 value)
{
    PushCommand_impl(SND_COMMAND_PLAYER_LOCAL_VAR, player, number, value, 0);
}

void SND_SetPlayerChannelPriority(s32 player, s32 priority)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_PARAM_PRIORITY, priority, 1);
}

void SND_SetPlayerVolume(s32 player, s32 decibel)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_PARAM_VOLUME, decibel, 2);
}

void SND_SetPlayerTempoRatio(s32 player, s32 ratio)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_PARAM_TEMPO_RATIO, ratio, 2);
}

void SND_PauseSeq(s32 player, BOOL paused)
{
    PushCommand_impl(SND_COMMAND_PAUSE_SEQ, player, paused, 0, 0);
}

void SND_StartPreparedSeq(s32 player)
{
    PushCommand_impl(SND_COMMAND_START_PREPARED_SEQ, player, 0, 0, 0);
}

void SND_PrepareSeq(s32 player, const void* notes, u32 offset, const SNDBankData* bank)
{
    PushCommand_impl(SND_COMMAND_PREPARE_SEQ, player, (u32)notes, offset, (u32)bank);
}

void SND_StopSeq(s32 player)
{
    PushCommand_impl(SND_COMMAND_STOP_SEQ, player, 0, 0, 0);
}

void SNDi_UnlockMutex()
{
    OS_UnlockMutex(&SNDi_Mutex);
}

void SNDi_LockMutex()
{
    OS_LockMutex(&SNDi_Mutex);
}

void SND_Init()
{
    if (SNDi_IsInitialized)
        return;
    SNDi_IsInitialized = true;
    OS_InitMutex(&SNDi_Mutex);
    SND_CommandInit();
    SND_AlarmInit();
}
