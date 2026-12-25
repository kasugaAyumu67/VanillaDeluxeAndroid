#include "Nitro/Pxi.hpp"

// In the CPU's own data memory.
PXIFifoCallback PXIi_FifoCallbacks[PXI_FIFO_TAG_COUNT] = { NULL };

// The interrupt when words came.
void PXIi_HandlerRecvFifoNotEmpty()
{
    while (true) {
        u32 word;
        s32 result = PXIi_ReceiveWord(&word);
        if (result == PXI_FIFO_FAIL_RECV_EMPTY)
            return;
        if (result == PXI_FIFO_FAIL_RECV_ERR)
            continue;
        s32 tag = PXI_WORD_TAG(word);
        if (tag == 0)
            continue;
        PXIFifoCallback callback = PXIi_FifoCallbacks[tag];
        if (callback != NULL)
            callback(tag, PXI_WORD_DATA(word), (word & PXI_WORD_ERROR) != 0);
        else if (!(word & PXI_WORD_ERROR))
            PXIi_SendWord(word | PXI_WORD_ERROR);
    }
}
