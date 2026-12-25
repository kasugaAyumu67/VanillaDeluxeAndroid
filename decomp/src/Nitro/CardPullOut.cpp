#include "Nitro/CardInternal.hpp"
#include "Nitro/Mi.hpp"
#include "Nitro/Pad.hpp"
#include "Nitro/Pm.hpp"
#include "Nitro/Pxi.hpp"

#define CARD_PXI_COMMAND(data) ((data) & 0x3F)
#define CARD_PXI_TERMINATE 1
#define CARD_PXI_PULLED_OUT 0x11

// The card's id at the start: the first is this program's own, the second is for one that another program loaded.
#define IS_PROGRAM_LOADED (*(volatile u16*)0x027FFC10 != 0)
#define ROM_ID (*(volatile u32*)0x027FF800)
#define ROM_ID_LOADED (*(volatile u32*)0x027FFC00)

BOOL CARDi_IsPulledOutFlag;
CARDPulledOutCallback CARD_UserCallback;

void CARDi_SendtoPxi(u32 data, u32 waitLoops)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_CARD, data, false) != PXI_FIFO_SUCCESS)
        SVC_WaitByLoop(waitLoops);
}

void CARDi_CheckPulledOutCore(u32 id)
{
    u32 idAtStart = IS_PROGRAM_LOADED ? ROM_ID_LOADED : ROM_ID;
    if (id != idAtStart) {
        u32 irq = OS_DisableInterrupts();
        CARDi_PulledOutCallback(PXI_FIFO_TAG_CARD, CARD_PXI_PULLED_OUT, false);
        OS_RestoreInterrupts(irq);
    }
}

void CARD_TerminateForPulledOut()
{
    if (PAD_DetectFold())
        PM_ForceToPowerOff();
    CARDi_SendtoPxi(CARD_PXI_TERMINATE, 1);
    OS_Terminate();
}

BOOL CARD_IsPulledOut()
{
    return CARDi_IsPulledOutFlag;
}

void CARD_SetPulledOutCallback(CARDPulledOutCallback callback)
{
    CARD_UserCallback = callback;
}

void CARDi_PulledOutCallback(s32 tag, u32 data, BOOL error)
{
    if (CARD_PXI_COMMAND(data) != CARD_PXI_PULLED_OUT) {
        OS_Terminate();
        return;
    }
    CARDi_IsPulledOutFlag = true;
    BOOL terminates = true;
    if (CARD_UserCallback != NULL)
        terminates = CARD_UserCallback();
    if (terminates)
        CARD_TerminateForPulledOut();
}

void CARD_InitPulledOutCallback()
{
    PXI_Init();
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_CARD, CARDi_PulledOutCallback);
    CARD_UserCallback = NULL;
}
