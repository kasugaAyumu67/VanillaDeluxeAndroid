#include "Nitro/SndInternal.hpp"

extern "C" {
BOOL NNSi_SndArcPlayerStartSeqArc(NNSSndHandle* handle, s32 playerNo, s32 bankNo, s32 priority, const NNSSndSeqArcSeqInfo* info,
                                  const NNSSndSeqArc* seqArc, s32 seqArcNo, s32 index);
BOOL NNSi_SndArcPlayerStartSeq(NNSSndHandle* handle, s32 playerNo, s32 bankNo, s32 priority, const NNSSndArcSeqInfo* info,
                               s32 seqNo);
}

BOOL NNSi_SndArcPlayerStartSeqArc(NNSSndHandle* handle, s32 playerNo, s32 bankNo, s32 priority, const NNSSndSeqArcSeqInfo* info,
                                  const NNSSndSeqArc* seqArc, s32 seqArcNo, s32 index)
{
    NNSSndSeqPlayer* sequence = NNSi_SndPlayerAllocSeqPlayer(handle, playerNo, priority);
    if (sequence == NULL)
        return false;
    NNSSndHeapHandle heap = NNSi_SndPlayerAllocHeap(playerNo, sequence);
    SNDBankData* bank;
    if (NNSi_SndArcLoadBank(bankNo, NNS_SND_ARC_LOAD_BANK | NNS_SND_ARC_LOAD_WAVE, heap, false, &bank) != NNS_SND_ARC_LOAD_SUCCESS) {
        NNSi_SndPlayerFreeSeqPlayer(sequence);
        return false;
    }
    NNSi_SndPlayerStartSeq(sequence, (const u8*)seqArc + seqArc->dataOffset, info->offset, bank);
    NNS_SndPlayerSetInitialVolume(handle, info->param.volume);
    NNS_SndPlayerSetChannelPriority(handle, info->param.channelPriority);
    NNS_SndPlayerSetSeqArcNo(handle, seqArcNo, index);
    return true;
}

BOOL NNSi_SndArcPlayerStartSeq(NNSSndHandle* handle, s32 playerNo, s32 bankNo, s32 priority, const NNSSndArcSeqInfo* info,
                               s32 seqNo)
{
    NNSSndSeqPlayer* sequence = NNSi_SndPlayerAllocSeqPlayer(handle, playerNo, priority);
    if (sequence == NULL)
        return false;
    NNSSndHeapHandle heap = NNSi_SndPlayerAllocHeap(playerNo, sequence);
    SNDBankData* bank;
    if (NNSi_SndArcLoadBank(bankNo, NNS_SND_ARC_LOAD_BANK | NNS_SND_ARC_LOAD_WAVE, heap, false, &bank) != NNS_SND_ARC_LOAD_SUCCESS) {
        NNSi_SndPlayerFreeSeqPlayer(sequence);
        return false;
    }
    SNDSeqData* seq;
    if (NNSi_SndArcLoadSeq(seqNo, NNS_SND_ARC_LOAD_SEQ, heap, false, &seq) != NNS_SND_ARC_LOAD_SUCCESS) {
        NNSi_SndPlayerFreeSeqPlayer(sequence);
        return false;
    }
    NNSi_SndPlayerStartSeq(sequence, (const u8*)seq + seq->dataOffset, 0, bank);
    NNS_SndPlayerSetInitialVolume(handle, info->param.volume);
    NNS_SndPlayerSetChannelPriority(handle, info->param.channelPriority);
    NNS_SndPlayerSetSeqNo(handle, seqNo);
    return true;
}

// The sequence archive has to be loaded.
BOOL NNS_SndArcPlayerStartSeqArc(NNSSndHandle* handle, s32 seqArcNo, s32 index)
{
    const NNSSndArcSeqArcInfo* arcInfo = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (arcInfo == NULL)
        return false;
    const NNSSndSeqArc* seqArc = (const NNSSndSeqArc*)NNS_SndArcGetFileAddress(arcInfo->fileNo);
    if (seqArc == NULL)
        return false;
    const NNSSndSeqArcSeqInfo* info = NNSi_SndSeqArcGetSeqInfo(seqArc, index);
    if (info == NULL)
        return false;
    return NNSi_SndArcPlayerStartSeqArc(handle, info->param.playerNo, info->param.bankNo, info->param.playerPriority, info, seqArc,
                                        seqArcNo, index);
}

BOOL NNS_SndArcPlayerStartSeq(NNSSndHandle* handle, s32 seqNo)
{
    const NNSSndArcSeqInfo* info = NNS_SndArcGetSeqInfo(seqNo);
    if (info == NULL)
        return false;
    return NNSi_SndArcPlayerStartSeq(handle, info->param.playerNo, info->param.bankNo, info->param.playerPriority, info, seqNo);
}

// Sets the players up as the archive says. Without a heap none gets memory of its own.
BOOL NNS_SndArcPlayerSetup(NNSSndHeapHandle heap)
{
    NNS_SndArcGetCurrent();
    for (s32 playerNo = 0; playerNo < NNS_SND_PLAYER_COUNT; playerNo++) {
        const NNSSndArcPlayerInfo* info = NNS_SndArcGetPlayerInfo(playerNo);
        if (info == NULL)
            continue;
        NNS_SndPlayerSetPlayableSeqCount(playerNo, info->playableCount);
        NNS_SndPlayerSetAllocatableChannel(playerNo, info->allocatableChannels);
        if (info->heapSize == 0 || heap == NULL)
            continue;
        for (s32 i = 0; i < info->playableCount; i++) {
            if (!NNS_SndPlayerCreateHeap(playerNo, heap, info->heapSize))
                return false;
        }
    }
    return true;
}
