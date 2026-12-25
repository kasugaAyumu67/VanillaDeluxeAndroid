#include "Nitro/SndInternal.hpp"

const NNSSndSeqArcSeqInfo* NNSi_SndSeqArcGetSeqInfo(const NNSSndSeqArc* seqArc, s32 index)
{
    if (index < 0 || (u32)index >= seqArc->count)
        return NULL;
    const NNSSndSeqArcSeqInfo* info = &seqArc->sequences[index];
    if (info->offset == (u32)-1)
        return NULL;
    return info;
}
