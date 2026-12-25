#include "Nitro/SndInternal.hpp"

extern "C" {
void NNSi_SndPlayerSetPriority(NNSSndSeqPlayer* sequence, s32 priority);
void NNSi_SndPlayerDisposeHeap(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndPlayerShutdown(NNSSndSeqPlayer* sequence);
NNSSndSeqPlayer* NNSi_SndPlayerTakeSequence(s32 priority);
void NNSi_SndPlayerForceStop(NNSSndSeqPlayer* sequence);
void NNSi_SndPlayerInsertPlaying(NNSSndSeqPlayer* sequence);
void NNSi_SndPlayerInsertInPlayer(NNSSndPlayer* player, NNSSndSeqPlayer* sequence);
void NNSi_SndPlayerInitSequence(NNSSndSeqPlayer* sequence);

NNSFndList NNSi_SndFreeSequences;
NNSFndList NNSi_SndPlayingSequences;            // the least important first
NNSSndSeqPlayer NNSi_SndSequences[SND_PLAYER_COUNT];
NNSSndPlayer NNSi_SndPlayers[NNS_SND_PLAYER_COUNT];
}

static inline NNSSndSeqPlayer* getNext(const NNSFndList* list, const NNSSndSeqPlayer* sequence)
{
    return (NNSSndSeqPlayer*)NNS_FndGetNextListObject(list, sequence);
}

static inline void insertByPriority(NNSFndList* list, NNSSndSeqPlayer* sequence)
{
    NNSSndSeqPlayer* next = getNext(list, NULL);
    while (next != NULL && sequence->priority >= next->priority)
        next = getNext(list, next);
    NNS_FndInsertListObject(list, next, sequence);
}

void NNSi_SndPlayerSetPriority(NNSSndSeqPlayer* sequence, s32 priority)
{
    NNSSndPlayer* player = sequence->player;
    if (player != NULL) {
        NNS_FndRemoveListObject(&player->sequences, sequence);
        sequence->player = NULL;
    }
    NNS_FndRemoveListObject(&NNSi_SndPlayingSequences, sequence);
    sequence->priority = priority;
    if (player != NULL)
        NNSi_SndPlayerInsertInPlayer(player, sequence);
    NNSi_SndPlayerInsertPlaying(sequence);
}

void NNSi_SndPlayerDisposeHeap(void* memory, u32, u32, u32)
{
    NNSSndPlayerHeap* heap = (NNSSndPlayerHeap*)memory;
    if (heap->heap == NULL)
        return;
    NNS_SndHeapDestroy(heap->heap);
    if (heap->sequence != NULL)
        heap->sequence->heap = NULL;
    else
        NNS_FndRemoveListObject(&NNSi_SndPlayers[heap->playerNo].heaps, heap);
}

void NNSi_SndPlayerShutdown(NNSSndSeqPlayer* sequence)
{
    if (sequence->handle != NULL) {
        sequence->handle->player = NULL;
        sequence->handle = NULL;
    }
    NNSSndPlayer* player = sequence->player;
    NNS_FndRemoveListObject(&player->sequences, sequence);
    sequence->player = NULL;
    if (sequence->heap != NULL) {
        NNS_FndAppendListObject(&player->heaps, sequence->heap);
        sequence->heap->sequence = NULL;
        sequence->heap = NULL;
    }
    NNS_FndRemoveListObject(&NNSi_SndPlayingSequences, sequence);
    NNS_FndAppendListObject(&NNSi_SndFreeSequences, sequence);
    sequence->status = NNS_SND_SEQ_STOPPED;
}

// When none is free, the least important one goes, unless it is more important than this.
NNSSndSeqPlayer* NNSi_SndPlayerTakeSequence(s32 priority)
{
    NNSSndSeqPlayer* sequence = getNext(&NNSi_SndFreeSequences, NULL);
    if (sequence == NULL) {
        sequence = getNext(&NNSi_SndPlayingSequences, NULL);
        if (priority < sequence->priority)
            return NULL;
        NNSi_SndPlayerForceStop(sequence);
    }
    NNS_FndRemoveListObject(&NNSi_SndFreeSequences, sequence);
    sequence->priority = priority;
    NNSi_SndPlayerInsertPlaying(sequence);
    return sequence;
}

void NNSi_SndPlayerForceStop(NNSSndSeqPlayer* sequence)
{
    // Its notes may go on for a moment after the stop.
    if (sequence->status == NNS_SND_SEQ_FADING_OUT)
        SND_SetPlayerVolume(sequence->playerNo, SND_DECIBEL_MIN);
    SND_StopSeq(sequence->playerNo);
    NNSi_SndPlayerShutdown(sequence);
}

void NNSi_SndPlayerInsertPlaying(NNSSndSeqPlayer* sequence)
{
    insertByPriority(&NNSi_SndPlayingSequences, sequence);
}

void NNSi_SndPlayerInsertInPlayer(NNSSndPlayer* player, NNSSndSeqPlayer* sequence)
{
    insertByPriority(&player->sequences, sequence);
    sequence->player = player;
}

void NNSi_SndPlayerInitSequence(NNSSndSeqPlayer* sequence)
{
    sequence->isPaused = false;
    sequence->isStarted = false;
    sequence->isPrepared = false;
    sequence->kind = NNS_SND_SEQ_KIND_NONE;
    sequence->decibel = 0;
    sequence->initialVolume = NNS_SND_VOLUME_MAX;
    sequence->volume = NNS_SND_VOLUME_MAX;
    NNSi_SndFaderInit(&sequence->fader);
    NNSi_SndFaderSet(&sequence->fader, NNS_SND_VOLUME_MAX << NNSI_SND_FADER_SHIFT, 1);
}

// Empty. NULL: the player has no memory of its own, or all of it is taken.
NNSSndHeapHandle NNSi_SndPlayerAllocHeap(s32 playerNo, NNSSndSeqPlayer* sequence)
{
    NNSFndList* heaps = &NNSi_SndPlayers[playerNo].heaps;
    NNSSndPlayerHeap* heap = (NNSSndPlayerHeap*)NNS_FndGetNextListObject(heaps, NULL);
    if (heap == NULL)
        return NULL;
    NNS_FndRemoveListObject(heaps, heap);
    heap->sequence = sequence;
    sequence->heap = heap;
    NNS_SndHeapClear(heap->heap);
    return heap->heap;
}

void NNSi_SndPlayerPause(NNSSndSeqPlayer* sequence, BOOL paused)
{
    if (sequence == NULL || paused == sequence->isPaused)
        return;
    SND_PauseSeq(sequence->playerNo, paused);
    sequence->isPaused = paused;
}

void NNSi_SndPlayerStopSeq(NNSSndSeqPlayer* sequence, s32 fadeFrames)
{
    if (sequence == NULL || sequence->status == NNS_SND_SEQ_STOPPED)
        return;
    if (fadeFrames == 0) {
        NNSi_SndPlayerForceStop(sequence);
        return;
    }
    NNSi_SndFaderSet(&sequence->fader, 0, fadeFrames);
    NNSi_SndPlayerSetPriority(sequence, 0);
    sequence->status = NNS_SND_SEQ_FADING_OUT;
}

BOOL NNSi_SndPlayerStartSeq(NNSSndSeqPlayer* sequence, const void* notes, u32 offset, const SNDBankData* bank)
{
    NNSSndPlayer* player = sequence->player;
    SND_PrepareSeq(sequence->playerNo, notes, offset, bank);
    if (player->allocatableChannels != 0)
        SND_SetTrackAllocatableChannel(sequence->playerNo, 0xFFFF, player->allocatableChannels);
    NNSi_SndPlayerInitSequence(sequence);
    sequence->commandTag = SND_GetCurrentCommandTag();
    sequence->isPrepared = true;
    sequence->status = NNS_SND_SEQ_PLAYING;
    return true;
}

void NNSi_SndPlayerFreeSeqPlayer(NNSSndSeqPlayer* sequence)
{
    NNSi_SndPlayerShutdown(sequence);
}

NNSSndSeqPlayer* NNSi_SndPlayerAllocSeqPlayer(NNSSndHandle* handle, s32 playerNo, s32 priority)
{
    NNSSndPlayer* player = &NNSi_SndPlayers[playerNo];
    if (handle->player != NULL)
        NNS_SndHandleReleaseSeq(handle);
    if (player->sequences.count >= player->playableCount) {
        NNSSndSeqPlayer* first = getNext(&player->sequences, NULL);
        if (first == NULL || priority < first->priority)
            return NULL;
        NNSi_SndPlayerForceStop(first);
    }
    NNSSndSeqPlayer* sequence = NNSi_SndPlayerTakeSequence(priority);
    if (sequence == NULL)
        return NULL;
    NNSi_SndPlayerInsertInPlayer(player, sequence);
    sequence->handle = handle;
    handle->player = sequence;
    return sequence;
}

void NNSi_SndPlayerMain()
{
    u32 playing = SND_GetPlayerStatus();
    NNSSndSeqPlayer* next;
    for (NNSSndSeqPlayer* sequence = getNext(&NNSi_SndPlayingSequences, NULL); sequence != NULL; sequence = next) {
        next = getNext(&NNSi_SndPlayingSequences, sequence);
        if (!sequence->isStarted && SND_IsFinishedCommandTag(sequence->commandTag))
            sequence->isStarted = true;
        if (sequence->isStarted && !(playing & 1 << sequence->playerNo)) {
            NNSi_SndPlayerShutdown(sequence);           // it came to its end
            continue;
        }

        NNSi_SndFaderUpdate(&sequence->fader);
        s32 decibel = SND_ToDecibel(sequence->volume) + SND_ToDecibel(sequence->initialVolume)
                    + SND_ToDecibel(sequence->player->volume)
                    + SND_ToDecibel(NNSi_SndFaderGet(&sequence->fader) >> NNSI_SND_FADER_SHIFT);
        if (decibel < SND_DECIBEL_MIN)
            decibel = SND_DECIBEL_MIN;
        else if (decibel > 0)
            decibel = 0;
        if (decibel != sequence->decibel) {
            SND_SetPlayerVolume(sequence->playerNo, decibel);
            sequence->decibel = decibel;
        }
        if (sequence->status == NNS_SND_SEQ_FADING_OUT && NNSi_SndFaderIsFinished(&sequence->fader))
            NNSi_SndPlayerForceStop(sequence);
        if (sequence->isPrepared) {
            SND_StartPreparedSeq(sequence->playerNo);
            sequence->isPrepared = false;
        }
    }
}

void NNSi_SndPlayerInit()
{
    NNS_FndInitList(&NNSi_SndPlayingSequences, __builtin_offsetof(NNSSndSeqPlayer, link));
    NNS_FndInitList(&NNSi_SndFreeSequences, __builtin_offsetof(NNSSndSeqPlayer, link));
    for (s32 i = 0; i < SND_PLAYER_COUNT; i++) {
        NNSi_SndSequences[i].status = NNS_SND_SEQ_STOPPED;
        NNSi_SndSequences[i].playerNo = i;
        NNS_FndAppendListObject(&NNSi_SndFreeSequences, &NNSi_SndSequences[i]);
    }
    for (s32 i = 0; i < NNS_SND_PLAYER_COUNT; i++) {
        NNSSndPlayer& player = NNSi_SndPlayers[i];
        NNS_FndInitList(&player.sequences, __builtin_offsetof(NNSSndSeqPlayer, playerLink));
        NNS_FndInitList(&player.heaps, __builtin_offsetof(NNSSndPlayerHeap, link));
        player.volume = NNS_SND_VOLUME_MAX;
        player.playableCount = 1;
        player.allocatableChannels = 0;
    }
}

BOOL NNS_SndPlayerWriteGlobalVariable(s32 number, s16 value)
{
    SND_SetPlayerGlobalVariable(number, value);
    return true;
}

BOOL NNS_SndPlayerWriteVariable(NNSSndHandle* handle, s32 number, s16 value)
{
    if (handle->player == NULL)
        return false;
    SND_SetPlayerLocalVariable(handle->player->playerNo, number, value);
    return true;
}

BOOL NNS_SndPlayerReadVariable(NNSSndHandle* handle, s32 number, s16* value)
{
    if (handle->player == NULL)
        return false;
    if (!handle->player->isStarted) {
        *value = -1;
        return true;
    }
    *value = SND_GetPlayerLocalVariable(handle->player->playerNo, number);
    return true;
}

void NNS_SndPlayerSetSeqArcNo(NNSSndHandle* handle, s32 seqArcNo, s32 index)
{
    if (handle->player == NULL)
        return;
    handle->player->kind = NNS_SND_SEQ_KIND_SEQARC;
    handle->player->seqNo = seqArcNo;
    handle->player->index = index;
}

void NNS_SndPlayerSetSeqNo(NNSSndHandle* handle, s32 seqNo)
{
    if (handle->player == NULL)
        return;
    handle->player->kind = NNS_SND_SEQ_KIND_SEQ;
    handle->player->seqNo = seqNo;
}

void NNS_SndPlayerSetTempoRatio(NNSSndHandle* handle, s32 ratio)
{
    if (handle->player != NULL)
        SND_SetPlayerTempoRatio(handle->player->playerNo, ratio);
}

void NNS_SndPlayerSetTrackPan(NNSSndHandle* handle, u32 tracks, s32 pan)
{
    if (handle->player != NULL)
        SND_SetTrackPan(handle->player->playerNo, tracks, pan);
}

void NNS_SndPlayerSetTrackPitch(NNSSndHandle* handle, u32 tracks, s32 pitch)
{
    if (handle->player != NULL)
        SND_SetTrackPitch(handle->player->playerNo, tracks, pitch);
}

void NNS_SndPlayerSetTrackVolume(NNSSndHandle* handle, u32 tracks, s32 volume)
{
    if (handle->player != NULL)
        SND_SetTrackVolume(handle->player->playerNo, tracks, SND_ToDecibel(volume));
}

void NNS_SndPlayerSetTrackMute(NNSSndHandle* handle, u32 tracks, BOOL mute)
{
    if (handle->player != NULL)
        SND_SetTrackMute(handle->player->playerNo, tracks, mute);
}

void NNS_SndPlayerSetChannelPriority(NNSSndHandle* handle, s32 priority)
{
    if (handle->player != NULL)
        SND_SetPlayerChannelPriority(handle->player->playerNo, priority);
}

void NNS_SndPlayerMoveVolume(NNSSndHandle* handle, s32 volume, s32 frames)
{
    if (handle->player != NULL && handle->player->status != NNS_SND_SEQ_FADING_OUT)
        NNSi_SndFaderSet(&handle->player->fader, volume << NNSI_SND_FADER_SHIFT, frames);
}

void NNS_SndPlayerSetInitialVolume(NNSSndHandle* handle, s32 volume)
{
    if (handle->player != NULL)
        handle->player->initialVolume = volume;
}

void NNS_SndPlayerSetVolume(NNSSndHandle* handle, s32 volume)
{
    if (handle->player != NULL)
        handle->player->volume = volume;
}

s32 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 playerNo)
{
    return NNSi_SndPlayers[playerNo].sequences.count;
}

// What it played goes on.
void NNS_SndHandleReleaseSeq(NNSSndHandle* handle)
{
    if (handle->player == NULL)
        return;
    handle->player->handle = NULL;
    handle->player = NULL;
}

void NNS_SndHandleInit(NNSSndHandle* handle)
{
    handle->player = NULL;
}

void NNS_SndPlayerPauseAll(BOOL paused)
{
    NNSSndSeqPlayer* next;
    for (NNSSndSeqPlayer* sequence = getNext(&NNSi_SndPlayingSequences, NULL); sequence != NULL; sequence = next) {
        next = getNext(&NNSi_SndPlayingSequences, sequence);
        NNSi_SndPlayerPause(sequence, paused);
    }
}

void NNS_SndPlayerPause(NNSSndHandle* handle, BOOL paused)
{
    NNSi_SndPlayerPause(handle->player, paused);
}

void NNS_SndPlayerStopSeqBySeqArcIdx(s32 seqArcNo, s32 index, s32 fadeFrames)
{
    for (s32 i = 0; i < SND_PLAYER_COUNT; i++) {
        NNSSndSeqPlayer& sequence = NNSi_SndSequences[i];
        if (sequence.status != NNS_SND_SEQ_STOPPED && sequence.kind == NNS_SND_SEQ_KIND_SEQARC && sequence.seqNo == seqArcNo
            && sequence.index == index)
            NNSi_SndPlayerStopSeq(&sequence, fadeFrames);
    }
}

void NNS_SndPlayerStopSeqByPlayerNo(s32 playerNo, s32 fadeFrames)
{
    for (s32 i = 0; i < SND_PLAYER_COUNT; i++) {
        NNSSndSeqPlayer& sequence = NNSi_SndSequences[i];
        if (sequence.status != NNS_SND_SEQ_STOPPED && sequence.player == &NNSi_SndPlayers[playerNo])
            NNSi_SndPlayerStopSeq(&sequence, fadeFrames);
    }
}

void NNS_SndPlayerStopSeq(NNSSndHandle* handle, s32 fadeFrames)
{
    NNSi_SndPlayerStopSeq(handle->player, fadeFrames);
}

// One of the memories that a player's sequences load their instruments into when they start.
BOOL NNS_SndPlayerCreateHeap(s32 playerNo, NNSSndHeapHandle heap, u32 size)
{
    NNSSndPlayerHeap* playerHeap
        = (NNSSndPlayerHeap*)NNS_SndHeapAlloc(heap, sizeof(NNSSndPlayerHeap) + size, NNSi_SndPlayerDisposeHeap, 0, 0);
    if (playerHeap == NULL)
        return false;
    playerHeap->sequence = NULL;
    playerHeap->playerNo = playerNo;
    playerHeap->heap = NULL;
    NNSSndHeapHandle created = NNS_SndHeapCreate(playerHeap + 1, size);
    if (created == NULL)
        return false;
    playerHeap->heap = created;
    NNS_FndAppendListObject(&NNSi_SndPlayers[playerNo].heaps, playerHeap);
    return true;
}

void NNS_SndPlayerSetAllocatableChannel(s32 playerNo, u32 channels)
{
    NNSi_SndPlayers[playerNo].allocatableChannels = channels;
}

void NNS_SndPlayerSetPlayableSeqCount(s32 playerNo, s32 count)
{
    NNSi_SndPlayers[playerNo].playableCount = (u16)count;
}
