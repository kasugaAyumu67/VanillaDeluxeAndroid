#include "Nitro/CardInternal.hpp"
#include "Nitro/Mi.hpp"

#define DMA_CHANNEL_MAX 3
#define ITCM_START 0x01FF8000
#define ITCM_END 0x02000000
#define DMA_NONE ((u32)-1)

u32 CARDi_RomBase;
CARDRomReader CARDi_RomReader;

CARDReadFunction CARDi_GetRomAccessor()
{
    return CARDi_ReadCard;
}

BOOL CARD_WaitRomAsync()
{
    return CARDi_WaitAsync();
}

void CARD_Init()
{
    CARDWork* work = &CARDi_Work;
    if (work->flags != 0)
        return;
    work->flags = CARD_FLAG_INITIALIZED;
    work->from = work->to = work->size = 0;
    work->dmaChannel = DMA_NONE;
    work->callback = NULL;
    work->callbackArg = NULL;
    CARDi_RomBase = 0;
    CARDi_InitCommon();
    CARDi_RomReader.read = CARDi_GetRomAccessor();
    CARD_InitPulledOutCallback();
}

void CARDi_ReadRom(u32 dmaChannel, u32 from, void* to, u32 size, MIDmaCallback callback, void* arg, BOOL async)
{
    CARDWork* work = &CARDi_Work;
    CARD_CheckEnabled();
    CARDi_BeginTask(work, callback, arg);
    work->dmaChannel = dmaChannel;
    work->from = from + CARDi_RomBase;
    work->to = (u32)to;
    work->size = size;
    if (dmaChannel <= DMA_CHANNEL_MAX)
        MI_StopDma(dmaChannel);

    if (CARDi_TryReadCardDma(&CARDi_RomReader)) {
        if (!async)
            CARD_WaitRomAsync();
    } else if (async) {
        CARDi_SetTask(CARDi_ReadRomSyncCore);
    } else {
        work->waitingThread = OS_GetCurrentThread();
        CARDi_ReadRomSyncCore(work);
    }
}

void CARDi_ReadRomSyncCore(CARDWork* unused)
{
    CARDWork* work = &CARDi_Work;
    if (CARDi_ReadFromCache(&CARDi_RomReader))
        CARDi_RomReader.read(&CARDi_RomReader);
    CARDi_CheckPulledOutCore(CARDi_ReadRomIDCore());
    work->command->result = CARD_RESULT_SUCCESS;
    CARDi_EndTask(work);
}

u32 CARDi_ReadRomIDCore()
{
    CARDi_SetRomOp(CARD_COMMAND_READ_ID, 0);
    REG_CARD_CONTROL = ((CARD_ROM_CONTROL & ~CARD_SIZE_MASK) | CARD_START_READ_ID) & ~CARD_LATENCY_MASK;
    while (!(REG_CARD_CONTROL & CARD_DATA_READY)) {
    }
    return REG_CARD_DATA;
}

// With the CPU. Whole pages go to their place at once, others through the cache.
void CARDi_ReadCard(CARDRomReader* reader)
{
    CARDWork* work = &CARDi_Work;
    for (;;) {
        u32 page = work->from & ~(CARD_PAGE_SIZE - 1);
        u32* to;
        if (page == work->from && (work->to & 3) == 0 && work->size >= CARD_PAGE_SIZE) {
            to = (u32*)work->to;
        } else {
            to = (u32*)reader->cache;
            reader->cachedPage = page;
        }

        CARDi_SetRomOp(CARD_COMMAND_READ | page >> 8, page << 24);
        REG_CARD_CONTROL = reader->control;
        u32 count = 0;
        u32 status;
        do {
            status = REG_CARD_CONTROL;
            if (status & CARD_DATA_READY) {
                u32 data = REG_CARD_DATA;
                if (count < CARD_PAGE_SIZE)
                    to[count++] = data;
            }
        } while (status & CARD_BUSY);

        if ((u32)to == work->to) {
            work->from += CARD_PAGE_SIZE;
            work->to += CARD_PAGE_SIZE;
            work->size -= CARD_PAGE_SIZE;
            if (work->size == 0)
                return;
        } else if (!CARDi_ReadFromCache(reader)) {
            return;
        }
    }
}

// The DMA hardware doesn't reach the CPU's own memories.
static inline BOOL isInTcm(u32 start, u32 size)
{
    u32 dtcm = OS_GetDTCMAddress();
    u32 end = start + size;
    return (end > ITCM_START && start < ITCM_END) || (dtcm < end && dtcm + OS_DTCM_SIZE > start);
}

BOOL CARDi_TryReadCardDma(CARDRomReader* reader)
{
    CARDWork* work = &CARDi_Work;
    u32 to = work->to;
    u32 size = work->size;
    BOOL canDo = (to & 3) == 0 && work->dmaChannel <= DMA_CHANNEL_MAX && !isInTcm(to, size)
                 && ((work->from | size) & (CARD_PAGE_SIZE - 1)) == 0 && size != 0;
    reader->control = (CARD_ROM_CONTROL & ~CARD_SIZE_MASK) | CARD_START_READ_PAGE;
    if (canDo) {
        u32 irq = OS_DisableInterrupts();
        IC_InvalidateRange((void*)to, size);
        u32 offset = to & 31;
        if (offset != 0) {              // the lines at both ends have something else too
            to -= offset;
            DC_StoreRange((void*)to, 32);
            DC_StoreRange((void*)(to + size), 32);
            size += 32;
        }
        DC_InvalidateRange((void*)to, size);
        DC_WaitWriteBufferEmpty();
        OS_SetIrqFunction(OS_IE_CARD_DATA, CARDi_OnReadCard);
        OS_ResetRequestIrqMask(OS_IE_CARD_DATA);
        OS_EnableIrqMask(OS_IE_CARD_DATA);
        OS_RestoreInterrupts(irq);
        CARDi_SetCardDma();
    }
    return canDo;
}

// The interrupt when the DMA has got a page.
void CARDi_OnReadCard()
{
    CARDWork* work = &CARDi_Work;
    MI_StopDma(work->dmaChannel);
    work->from += CARD_PAGE_SIZE;
    work->to += CARD_PAGE_SIZE;
    work->size -= CARD_PAGE_SIZE;
    if (work->size != 0) {
        CARDi_SetCardDma();
        return;
    }
    OS_DisableIrqMask(OS_IE_CARD_DATA);
    OS_ResetRequestIrqMask(OS_IE_CARD_DATA);
    CARDi_CheckPulledOutCore(CARDi_ReadRomIDCore());
    work->command->result = CARD_RESULT_SUCCESS;
    CARDi_EndTask(work);
}

void CARDi_SetCardDma()
{
    CARDWork* work = &CARDi_Work;
    MIi_CardDmaCopy32(work->dmaChannel, (const void*)REG_CARD_DATA_ADDRESS, (void*)work->to, CARD_PAGE_SIZE);
    CARDi_SetRomOp(CARD_COMMAND_READ | work->from >> 8, work->from << 24);
    REG_CARD_CONTROL = CARDi_RomReader.control;
}

void CARDi_SetRomOp(u32 commandHigh, u32 commandLow)
{
    while (REG_CARD_CONTROL & CARD_BUSY) {
    }
    REG_CARD_CONTROL_H = CARD_ENABLE | CARD_END_IRQ;
    REG_CARD_COMMAND(0) = commandHigh >> 24;
    REG_CARD_COMMAND(1) = commandHigh >> 16;
    REG_CARD_COMMAND(2) = commandHigh >> 8;
    REG_CARD_COMMAND(3) = commandHigh;
    REG_CARD_COMMAND(4) = commandLow >> 24;
    REG_CARD_COMMAND(5) = commandLow >> 16;
    REG_CARD_COMMAND(6) = commandLow >> 8;
    REG_CARD_COMMAND(7) = commandLow;
}

BOOL CARDi_ReadFromCache(CARDRomReader* reader)
{
    CARDWork* work = &CARDi_Work;
    u32 page = work->from & ~(CARD_PAGE_SIZE - 1);
    if (page == reader->cachedPage) {
        u32 offset = work->from - page;
        u32 size = CARD_PAGE_SIZE - offset;
        if (size > work->size)
            size = work->size;
        MI_CpuCopy8(reader->cache + offset, (void*)work->to, size);
        work->from += size;
        work->to += size;
        work->size -= size;
    }
    return work->size != 0;
}
