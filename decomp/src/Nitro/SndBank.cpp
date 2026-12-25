#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/SndDriver.hpp"

extern "C" {
void SNDi_LockMutex();
void SNDi_UnlockMutex();
}

// ---------------------------------------------------------------- loudness

const s16 SNDi_DecibelTable[128] = {
    -32768, -421, -361, -325, -300, -281, -265, -252, -240, -230, -221, -212, -205, -198, -192, -186,
    -180, -175, -170, -165, -161, -156, -152, -148, -145, -141, -138, -134, -131, -128, -125, -122,
    -120, -117, -114, -112, -110, -107, -105, -103, -100, -98, -96, -94, -92, -90, -88, -86,
    -85, -83, -81, -79, -78, -76, -74, -73, -71, -70, -68, -67, -65, -64, -62, -61,
    -60, -58, -57, -56, -54, -53, -52, -51, -49, -48, -47, -46, -45, -43, -42, -41,
    -40, -39, -38, -37, -36, -35, -34, -33, -32, -31, -30, -29, -28, -27, -26, -25,
    -24, -23, -23, -22, -21, -20, -19, -18, -17, -17, -16, -15, -14, -13, -12, -12,
    -11, -10, -9, -9, -8, -7, -6, -6, -5, -4, -3, -3, -2, -1, -1, 0,
};

const u8 SNDi_ChannelVolumeTable[-SND_DECIBEL_MIN + 1] = {
    0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 10, 10,
    10, 11, 11, 11, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 12, 12, 12, 13, 13, 13, 13, 13, 13, 14,
    14, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 18, 18,
    18, 18, 18, 19, 19, 19, 19, 20, 20, 20, 20, 20, 21, 21, 21, 21, 22, 22, 22, 22, 23, 23, 23, 24,
    24, 24, 24, 25, 25, 25, 25, 26, 26, 26, 27, 27, 27, 28, 28, 28, 29, 29, 29, 30, 30, 30, 31, 31,
    31, 32, 32, 32, 33, 33, 34, 34, 34, 35, 35, 36, 36, 36, 37, 37, 38, 38, 39, 39, 39, 40, 40, 41,
    41, 42, 42, 43, 43, 44, 44, 45, 45, 46, 46, 47, 47, 48, 49, 49, 50, 50, 51, 51, 52, 53, 53, 54,
    54, 55, 56, 56, 57, 58, 58, 59, 60, 60, 61, 62, 63, 63, 64, 65, 66, 66, 67, 68, 69, 69, 70, 71,
    72, 73, 74, 74, 75, 76, 77, 78, 79, 80, 81, 82, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 93, 94,
    95, 96, 97, 98, 99, 100, 101, 103, 104, 105, 106, 107, 109, 110, 111, 113, 114, 115, 117, 118, 119, 121, 122, 123,
    125, 126, 127, 32, 33, 33, 33, 34, 34, 35, 35, 35, 36, 36, 37, 37, 38, 38, 38, 39, 39, 40, 40, 41,
    41, 42, 42, 43, 43, 44, 44, 45, 45, 46, 46, 47, 47, 48, 48, 49, 49, 50, 51, 51, 52, 52, 53, 54,
    54, 55, 55, 56, 57, 57, 58, 59, 59, 60, 61, 62, 62, 63, 64, 64, 65, 66, 67, 67, 68, 69, 70, 71,
    71, 72, 73, 74, 75, 76, 77, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93,
    94, 95, 96, 98, 99, 100, 101, 102, 103, 105, 106, 107, 108, 109, 111, 112, 113, 115, 116, 117, 119, 120, 121, 123,
    124, 126, 126, 64, 65, 66, 67, 67, 68, 69, 70, 71, 71, 72, 73, 74, 75, 76, 76, 77, 78, 79, 80, 81,
    82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98, 100, 101, 102, 103, 104, 105, 107,
    108, 109, 110, 112, 113, 114, 116, 117, 118, 120, 121, 123, 124, 125, 126, 64, 65, 66, 66, 67, 68, 69, 70, 70,
    71, 72, 73, 74, 75, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93,
    94, 95, 96, 97, 98, 99, 101, 102, 103, 104, 105, 106, 108, 109, 110, 111, 113, 114, 115, 117, 118, 119, 121, 122,
    124, 125, 126, 127,
};

u16 SND_CalcChannelVolume(s32 decibel)
{
    if (decibel < SND_DECIBEL_MIN)
        decibel = SND_DECIBEL_MIN;
    else if (decibel > 0)
        decibel = 0;
    s32 shift = 0;
    if (decibel < -240)
        shift = 3;
    else if (decibel < -120)
        shift = 2;
    else if (decibel < -60)
        shift = 1;
    return SNDi_ChannelVolumeTable[decibel - SND_DECIBEL_MIN] | shift << 8;
}

// ---------------------------------------------------------------- samples

void* SND_GetWaveDataAddress(const SNDWaveArc* waveArc, u32 index)
{
    SNDi_LockMutex();
    u32 offset = waveArc->waveOffsets[index];
    if (offset != 0 && offset < OS_MAIN_MEMORY)
        offset += (u32)waveArc;
    SNDi_UnlockMutex();
    return (void*)offset;
}

void SND_SetWaveDataAddress(SNDWaveArc* waveArc, u32 index, const void* data)
{
    SNDi_LockMutex();
    waveArc->waveOffsets[index] = (u32)data;
    DC_StoreRange(&waveArc->waveOffsets[index], sizeof(u32));
    SNDi_UnlockMutex();
}

u32 SND_GetWaveDataCount(const SNDWaveArc* waveArc)
{
    return waveArc->waveCount;
}

// ---------------------------------------------------------------- instruments

// The one at the position, which goes on to the next.
BOOL SND_GetNextInstData(const SNDBankData* bank, SNDInstData* inst, SNDInstPos* pos)
{
    while (pos->inst < bank->instCount) {
        u32 entry = bank->instOffsets[pos->inst];
        const u8* data = (const u8*)bank + (entry >> 8);
        inst->type = entry;
        switch (inst->type) {
        case SND_INST_PCM:
        case SND_INST_PSG:
        case SND_INST_NOISE:
        case SND_INST_DIRECT_PCM:
        case SND_INST_NULL:
            inst->param = *(const SNDInstParam*)data;
            pos->inst++;
            return true;
        case SND_INST_DRUM_SET: {
            const SNDDrumSet* set = (const SNDDrumSet*)data;
            if (pos->part < (u32)(set->lastKey - set->firstKey + 1)) {
                *inst = set->insts[pos->part];
                pos->part++;
                return true;
            }
            break;
        }
        case SND_INST_KEY_SPLIT: {
            const SNDKeySplit* split = (const SNDKeySplit*)data;
            if (pos->part < sizeof(split->lastKeys) && split->lastKeys[pos->part] != 0) {
                *inst = split->insts[pos->part];
                pos->part++;
                return true;
            }
            break;
        }
        }
        pos->inst++;
        pos->part = 0;
    }
    return false;
}

SNDInstPos SND_GetFirstInstDataPos(const SNDBankData*)
{
    SNDInstPos pos;
    pos.inst = 0;
    pos.part = 0;
    return pos;
}

// ---------------------------------------------------------------- which banks use a wave archive

void SND_DestroyWaveArc(SNDWaveArc* waveArc)
{
    SNDi_LockMutex();
    SNDWaveArcUse* use = waveArc->firstUse;
    while (use != NULL) {
        SNDWaveArcUse* next = use->next;
        use->waveArc = NULL;
        use->next = NULL;
        DC_StoreRange(use, sizeof(*use));
        use = next;
    }
    SNDi_UnlockMutex();
}

static inline void removeUse(SNDWaveArcUse* use)
{
    SNDWaveArc* waveArc = use->waveArc;
    if (waveArc->firstUse == use) {
        waveArc->firstUse = use->next;
        DC_StoreRange(waveArc, SND_WAVE_ARC_HEAD_SIZE);
        return;
    }
    SNDWaveArcUse* previous = waveArc->firstUse;
    while (previous != NULL && previous->next != use)
        previous = previous->next;
    previous->next = use->next;
    DC_StoreRange(previous, sizeof(*previous));
}

void SND_DestroyBank(SNDBankData* bank)
{
    SNDi_LockMutex();
    for (s32 i = 0; i < 4; i++) {
        if (bank->waveArcs[i].waveArc != NULL)
            removeUse(&bank->waveArcs[i]);
    }
    SNDi_UnlockMutex();
}

void SND_AssignWaveArc(SNDBankData* bank, s32 index, SNDWaveArc* waveArc)
{
    SNDi_LockMutex();
    SNDWaveArcUse* use = &bank->waveArcs[index];
    if (use->waveArc != NULL) {
        if (use->waveArc == waveArc) {
            SNDi_UnlockMutex();
            return;
        }
        removeUse(use);
    }
    use->next = waveArc->firstUse;
    waveArc->firstUse = use;
    use->waveArc = waveArc;
    SNDi_UnlockMutex();
    DC_StoreRange(bank, SND_BANK_HEAD_SIZE);
    DC_StoreRange(waveArc, SND_WAVE_ARC_HEAD_SIZE);
}
