#include "Nitro/SndInternal.hpp"

// Loads parts of the current sound archive into a sound heap, with all that they need.

#define FILE_PADDING 32                 // the other processor may read a little more than there is

extern "C" {
BOOL NNSi_SndArcLoadWavesOfBank(SNDWaveArc* waveArc, const SNDBankData* bank, s32 waveArcIndex, u32 fileNo, NNSSndHeapHandle heap);
BOOL NNSi_SndArcLoadWave(SNDWaveArc* waveArc, u32 waveNo, u32 fileNo, NNSSndHeapHandle heap);
void NNSi_SndArcDisposeWave(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeWaveTable(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeWaveArc(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeBank(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcDisposeSeq(void* memory, u32 size, u32 data1, u32 data2);
void NNSi_SndArcForgetFile(void* memory, NNSSndArc* arc, u32 fileNo);
SNDWaveArc* NNSi_SndArcLoadWaveTableFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept);
SNDWaveArc* NNSi_SndArcLoadWaveArcFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept);
SNDBankData* NNSi_SndArcLoadBankFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept);
NNSSndSeqArc* NNSi_SndArcLoadSeqArcFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept);
SNDSeqData* NNSi_SndArcLoadSeqFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept);

SNDWaveArc NNSi_SndWaveArcHead;         // without the offsets
}

// The samples that the bank has from its wave archive number waveArcIndex.
BOOL NNSi_SndArcLoadWavesOfBank(SNDWaveArc* waveArc, const SNDBankData* bank, s32 waveArcIndex, u32 fileNo, NNSSndHeapHandle heap)
{
    SNDInstPos pos = SND_GetFirstInstDataPos(bank);
    if (bank == NULL)
        return false;
    SNDInstData inst;
    while (SND_GetNextInstData(bank, &inst, &pos)) {
        if (inst.type == SND_INST_PCM && inst.param.waveArc == waveArcIndex
            && !NNSi_SndArcLoadWave(waveArc, inst.param.wave, fileNo, heap))
            return false;
    }
    return true;
}

// The file's offsets are after the addresses, see NNSi_SndArcLoadWaveTableFile.
BOOL NNSi_SndArcLoadWave(SNDWaveArc* waveArc, u32 waveNo, u32 fileNo, NNSSndHeapHandle heap)
{
    if (SND_GetWaveDataAddress(waveArc, waveNo) != NULL)
        return true;
    u32 count = SND_GetWaveDataCount(waveArc);
    const u32* offsets = &waveArc->waveOffsets[waveArc->waveCount];
    u32 start = offsets[waveNo];
    u32 end = waveNo < count - 1 ? offsets[waveNo + 1] : waveArc->head.file.fileSize;
    u32 size = end - start;
    if (heap == NULL)
        return false;
    void* wave = NNS_SndHeapAlloc(heap, size + FILE_PADDING, NNSi_SndArcDisposeWave, (u32)waveArc, waveNo);
    if (wave == NULL)
        return false;
    if ((u32)NNS_SndArcReadFile(fileNo, wave, size, start) != size)
        return false;
    DC_StoreRange(wave, size);
    SND_SetWaveDataAddress(waveArc, waveNo, wave);
    return true;
}

void NNSi_SndArcDisposeWave(void* memory, u32 size, u32 data1, u32 data2)
{
    SNDWaveArc* waveArc = (SNDWaveArc*)data1;
    if (memory == SND_GetWaveDataAddress(waveArc, data2))
        SND_SetWaveDataAddress(waveArc, data2, NULL);
    SND_InvalidateWaveData(memory, (u8*)memory + size);
}

void NNSi_SndArcDisposeWaveTable(void* memory, u32, u32 data1, u32 data2)
{
    NNSi_SndArcForgetFile(memory, (NNSSndArc*)data1, data2);
    SND_DestroyWaveArc((SNDWaveArc*)memory);
}

void NNSi_SndArcDisposeWaveArc(void* memory, u32 size, u32 data1, u32 data2)
{
    NNSi_SndArcForgetFile(memory, (NNSSndArc*)data1, data2);
    SND_InvalidateWaveData(memory, (u8*)memory + size);
    SND_DestroyWaveArc((SNDWaveArc*)memory);
}

void NNSi_SndArcDisposeBank(void* memory, u32 size, u32 data1, u32 data2)
{
    NNSi_SndArcForgetFile(memory, (NNSSndArc*)data1, data2);
    SND_InvalidateBankData(memory, (u8*)memory + size);
    SND_DestroyBank((SNDBankData*)memory);
}

void NNSi_SndArcDisposeSeq(void* memory, u32 size, u32 data1, u32 data2)
{
    NNSi_SndArcForgetFile(memory, (NNSSndArc*)data1, data2);
    SND_InvalidateSeqData(memory, (u8*)memory + size);
}

void NNSi_SndArcForgetFile(void* memory, NNSSndArc* arc, u32 fileNo)
{
    if (arc == NULL)
        return;
    u32 state = OS_DisableInterrupts();
    NNSSndArc* before = NNS_SndArcSetCurrent(arc);
    if (memory == NNS_SndArcGetFileAddress(fileNo))
        NNS_SndArcSetFileAddress(fileNo, NULL);
    NNS_SndArcSetCurrent(before);
    OS_RestoreInterrupts(state);
}

// The callbacks get it.
static inline u32 getArchiveToTell(BOOL isKept)
{
    return isKept ? (u32)NNS_SndArcGetCurrent() : 0;
}

// Only the head and the offsets of the samples, which go to a second table; the first one gets the addresses.
SNDWaveArc* NNSi_SndArcLoadWaveTableFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept)
{
    SNDWaveArc* waveArc = (SNDWaveArc*)NNS_SndArcGetFileAddress(fileNo);
    if (waveArc != NULL)
        return waveArc;
    if (NNS_SndArcReadFile(fileNo, &NNSi_SndWaveArcHead, SND_WAVE_ARC_HEAD_SIZE, 0) != SND_WAVE_ARC_HEAD_SIZE)
        return NULL;
    u32 tableSize = NNSi_SndWaveArcHead.waveCount * sizeof(u32);
    u32 size = SND_WAVE_ARC_HEAD_SIZE + 2 * tableSize;
    if (heap == NULL)
        return NULL;
    waveArc = (SNDWaveArc*)NNS_SndHeapAlloc(heap, size + FILE_PADDING, NNSi_SndArcDisposeWaveTable, getArchiveToTell(isKept), fileNo);
    if (waveArc == NULL)
        return NULL;
    if ((u32)NNS_SndArcReadFile(fileNo, waveArc, SND_WAVE_ARC_HEAD_SIZE + tableSize, 0) != SND_WAVE_ARC_HEAD_SIZE + tableSize)
        return NULL;
    MI_CpuCopy8(waveArc->waveOffsets, &waveArc->waveOffsets[waveArc->waveCount], tableSize);
    MI_CpuFill8(waveArc->waveOffsets, 0, tableSize);
    DC_StoreRange(waveArc, size);
    if (isKept)
        NNS_SndArcSetFileAddress(fileNo, waveArc);
    return waveArc;
}

static inline void* loadFile(u32 fileNo, NNSSndHeapDisposeCallback callback, NNSSndHeapHandle heap, BOOL isKept)
{
    void* file = NNS_SndArcGetFileAddress(fileNo);
    if (file == NULL) {
        file = NNSi_SndArcLoadFile(fileNo, callback, getArchiveToTell(isKept), fileNo, heap);
        if (isKept && file != NULL)
            NNS_SndArcSetFileAddress(fileNo, file);
    }
    return file;
}

SNDWaveArc* NNSi_SndArcLoadWaveArcFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept)
{
    return (SNDWaveArc*)loadFile(fileNo, NNSi_SndArcDisposeWaveArc, heap, isKept);
}

SNDBankData* NNSi_SndArcLoadBankFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept)
{
    return (SNDBankData*)loadFile(fileNo, NNSi_SndArcDisposeBank, heap, isKept);
}

NNSSndSeqArc* NNSi_SndArcLoadSeqArcFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept)
{
    return (NNSSndSeqArc*)loadFile(fileNo, NNSi_SndArcDisposeSeq, heap, isKept);
}

SNDSeqData* NNSi_SndArcLoadSeqFile(u32 fileNo, NNSSndHeapHandle heap, BOOL isKept)
{
    return (SNDSeqData*)loadFile(fileNo, NNSi_SndArcDisposeSeq, heap, isKept);
}

void* NNSi_SndArcLoadFile(u32 fileNo, NNSSndHeapDisposeCallback callback, u32 data1, u32 data2, NNSSndHeapHandle heap)
{
    u32 size = NNS_SndArcGetFileSize(fileNo);
    if (size == 0 || heap == NULL)
        return NULL;
    void* file = NNS_SndHeapAlloc(heap, size + FILE_PADDING, callback, data1, data2);
    if (file == NULL)
        return NULL;
    if ((u32)NNS_SndArcReadFile(fileNo, file, size, 0) != size)
        return NULL;
    DC_StoreRange(file, size);
    return file;
}

NNSSndArcLoadResult NNSi_SndArcLoadWaveArc(s32 waveArcNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDWaveArc** waveArc)
{
    const NNSSndArcWaveArcInfo* info = NNS_SndArcGetWaveArcInfo(waveArcNo);
    if (info == NULL)
        return NNS_SND_ARC_LOAD_BAD_WAVE_ARC_NO;
    SNDWaveArc* file;
    if (loads & NNS_SND_ARC_LOAD_WAVE) {
        file = info->loadsWaves ? NNSi_SndArcLoadWaveTableFile(info->fileNo, heap, isKept)
                                : NNSi_SndArcLoadWaveArcFile(info->fileNo, heap, isKept);
        if (file == NULL)
            return NNS_SND_ARC_LOAD_WAVE_FAILED;
    } else {
        file = (SNDWaveArc*)NNS_SndArcGetFileAddress(info->fileNo);
    }
    if (waveArc != NULL)
        *waveArc = file;
    return NNS_SND_ARC_LOAD_SUCCESS;
}

NNSSndArcLoadResult NNSi_SndArcLoadBank(s32 bankNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDBankData** bank)
{
    const NNSSndArcBankInfo* info = NNS_SndArcGetBankInfo(bankNo);
    if (info == NULL)
        return NNS_SND_ARC_LOAD_BAD_BANK_NO;
    SNDBankData* file;
    if (loads & NNS_SND_ARC_LOAD_BANK) {
        file = NNSi_SndArcLoadBankFile(info->fileNo, heap, isKept);
        if (file == NULL)
            return NNS_SND_ARC_LOAD_BANK_FAILED;
    } else {
        file = (SNDBankData*)NNS_SndArcGetFileAddress(info->fileNo);
    }

    for (s32 i = 0; i < 4; i++) {
        if (info->waveArcNos[i] == NNS_SND_ARC_NO_WAVE_ARC)
            continue;
        const NNSSndArcWaveArcInfo* waveArcInfo = NNS_SndArcGetWaveArcInfo(info->waveArcNos[i]);
        if (waveArcInfo == NULL)
            return NNS_SND_ARC_LOAD_BAD_WAVE_ARC_NO;
        SNDWaveArc* waveArc;
        NNSSndArcLoadResult result = NNSi_SndArcLoadWaveArc(info->waveArcNos[i], loads, heap, isKept, &waveArc);
        if (result != NNS_SND_ARC_LOAD_SUCCESS)
            return result;
        if (waveArcInfo->loadsWaves && (loads & NNS_SND_ARC_LOAD_WAVE)
            && !NNSi_SndArcLoadWavesOfBank(waveArc, file, i, waveArcInfo->fileNo, heap))
            return NNS_SND_ARC_LOAD_WAVE_FAILED;
        if (file != NULL && waveArc != NULL)
            SND_AssignWaveArc(file, i, waveArc);
    }
    if (bank != NULL)
        *bank = file;
    return NNS_SND_ARC_LOAD_SUCCESS;
}

NNSSndArcLoadResult NNSi_SndArcLoadSeqArc(s32 seqArcNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, NNSSndSeqArc** seqArc)
{
    const NNSSndArcSeqArcInfo* info = NNS_SndArcGetSeqArcInfo(seqArcNo);
    if (info == NULL)
        return NNS_SND_ARC_LOAD_BAD_SEQARC_NO;
    NNSSndSeqArc* file;
    if (loads & NNS_SND_ARC_LOAD_SEQARC) {
        file = NNSi_SndArcLoadSeqArcFile(info->fileNo, heap, isKept);
        if (file == NULL)
            return NNS_SND_ARC_LOAD_SEQARC_FAILED;
    } else {
        file = (NNSSndSeqArc*)NNS_SndArcGetFileAddress(info->fileNo);
    }
    if (seqArc != NULL)
        *seqArc = file;
    return NNS_SND_ARC_LOAD_SUCCESS;
}

NNSSndArcLoadResult NNSi_SndArcLoadSeq(s32 seqNo, u32 loads, NNSSndHeapHandle heap, BOOL isKept, SNDSeqData** seq)
{
    const NNSSndArcSeqInfo* info = NNS_SndArcGetSeqInfo(seqNo);
    if (info == NULL)
        return NNS_SND_ARC_LOAD_BAD_SEQ_NO;
    NNSSndArcLoadResult result = NNSi_SndArcLoadBank(info->param.bankNo, loads, heap, isKept, NULL);
    if (result != NNS_SND_ARC_LOAD_SUCCESS)
        return result;
    SNDSeqData* file;
    if (loads & NNS_SND_ARC_LOAD_SEQ) {
        file = NNSi_SndArcLoadSeqFile(info->fileNo, heap, isKept);
        if (file == NULL)
            return NNS_SND_ARC_LOAD_SEQ_FAILED;
    } else {
        file = (SNDSeqData*)NNS_SndArcGetFileAddress(info->fileNo);
    }
    if (seq != NULL)
        *seq = file;
    return NNS_SND_ARC_LOAD_SUCCESS;
}

NNSSndArcLoadResult NNSi_SndArcLoadGroup(s32 groupNo, NNSSndHeapHandle heap)
{
    const NNSSndArcGroupInfo* info = NNS_SndArcGetGroupInfo(groupNo);
    if (info == NULL)
        return NNS_SND_ARC_LOAD_BAD_GROUP_NO;
    for (u32 i = 0; i < info->count; i++) {
        const NNSSndArcGroupItem& item = info->items[i];
        NNSSndArcLoadResult result = NNS_SND_ARC_LOAD_SUCCESS;
        switch (item.type) {
        case NNS_SND_ARC_GROUP_SEQ:
            result = NNSi_SndArcLoadSeq(item.index, item.loads, heap, true, NULL);
            break;
        case NNS_SND_ARC_GROUP_SEQARC:
            result = NNSi_SndArcLoadSeqArc(item.index, item.loads, heap, true, NULL);
            break;
        case NNS_SND_ARC_GROUP_BANK:
            result = NNSi_SndArcLoadBank(item.index, item.loads, heap, true, NULL);
            break;
        case NNS_SND_ARC_GROUP_WAVE_ARC:
            result = NNSi_SndArcLoadWaveArc(item.index, item.loads, heap, true, NULL);
            break;
        }
        if (result != NNS_SND_ARC_LOAD_SUCCESS)
            return result;
    }
    return NNS_SND_ARC_LOAD_SUCCESS;
}

BOOL NNS_SndArcLoadSeq(s32 seqNo, NNSSndHeapHandle heap)
{
    return NNSi_SndArcLoadSeq(seqNo, NNS_SND_ARC_LOAD_ALL, heap, true, NULL) == NNS_SND_ARC_LOAD_SUCCESS;
}

BOOL NNS_SndArcLoadGroup(s32 groupNo, NNSSndHeapHandle heap)
{
    return NNSi_SndArcLoadGroup(groupNo, heap) == NNS_SND_ARC_LOAD_SUCCESS;
}
