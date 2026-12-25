#include "Nitro/G3dInternal.hpp"
#include "Nitro/GxInternal.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

NNSG3dRS* NNS_G3dRS;
NNSG3dMatAnmResult NNSi_G3dMatCache[64];
NNSiG3dScaleCache NNSi_G3dScaleCache[64];
NNSiG3dEvpCache NNSi_G3dEvpCache[64];
NNSG3dGeBuffer_* NNS_G3dGeBuffer;
volatile BOOL NNS_G3dFlagGXDmaAsync;
BOOL NNSi_G3dFastDma;

// Commands for the geometry engine. While the DMA sends a display list, others can't go to the FIFO: they wait in the
// buffer, when there is one.

#define SEND_DL_WITH_DMA_FROM 0x100

extern "C" void NNSi_G3dGeOnDmaEnd(void* arg)
{
    *(volatile BOOL*)arg = false;
}

void NNS_G3dGeBufferOP_N(u32 command, const u32* parameters, u32 count)
{
    if (NNS_G3dGeBuffer != NULL) {
        if (NNS_G3dFlagGXDmaAsync && NNS_G3dGeBuffer->size + 1 + count <= sizeof(NNS_G3dGeBuffer->data) / 4) {
            NNS_G3dGeBuffer->data[NNS_G3dGeBuffer->size++] = command;
            if (count != 0) {
                MIi_CpuCopyFast(parameters, &NNS_G3dGeBuffer->data[NNS_G3dGeBuffer->size], count * 4);
                NNS_G3dGeBuffer->size += count;
            }
            return;
        }
        if (NNS_G3dGeBuffer->size != 0)
            NNS_G3dGeFlushBuffer();
        else if (NNS_G3dFlagGXDmaAsync)
            NNS_G3dGeWaitSendDL();
    } else if (NNS_G3dFlagGXDmaAsync) {
        NNS_G3dGeWaitSendDL();
    }
    REG_GXFIFO = command;
    MIi_CpuSend32(parameters, &REG_GXFIFO, count * 4);
}

void NNS_G3dGeFlushBuffer()
{
    if (NNS_G3dFlagGXDmaAsync)
        NNS_G3dGeWaitSendDL();
    if (NNS_G3dGeBuffer != NULL && NNS_G3dGeBuffer->size != 0) {
        MIi_CpuSend32(NNS_G3dGeBuffer->data, &REG_GXFIFO, NNS_G3dGeBuffer->size * 4);
        NNS_G3dGeBuffer->size = 0;
    }
#ifdef NSMB_PC
    PC_tagDirect3D();
#endif
}

void NNS_G3dGeSendDL(const void* commands, u32 size)
{
    const u32* words = (const u32*)commands;
    if (size < SEND_DL_WITH_DMA_FROM || GXi_DmaChannel == GX_DMA_NOT_USED) {
        NNS_G3dGeBufferOP_N(words[0], words + 1, size / 4 - 1);
        return;
    }
    NNS_G3dGeFlushBuffer();
    NNS_G3dFlagGXDmaAsync = true;
    if (NNSi_G3dFastDma)
        MI_SendGXCommandAsyncFast(GXi_DmaChannel, commands, size, NNSi_G3dGeOnDmaEnd, (void*)&NNS_G3dFlagGXDmaAsync);
    else
        MI_SendGXCommandAsync(GXi_DmaChannel, commands, size, NNSi_G3dGeOnDmaEnd, (void*)&NNS_G3dFlagGXDmaAsync);
}

void NNS_G3dGeWaitSendDL()
{
    while (NNS_G3dFlagGXDmaAsync) {
    }
}
