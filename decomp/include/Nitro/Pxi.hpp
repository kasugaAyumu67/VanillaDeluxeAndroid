#pragma once

// Messages to the console's other processor.
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"

enum PXIFifoTag {
    PXI_FIFO_TAG_RTC = 5,
    PXI_FIFO_TAG_TOUCHPANEL = 6,
    PXI_FIFO_TAG_SOUND = 7,
    PXI_FIFO_TAG_PM = 8,
    PXI_FIFO_TAG_MIC = 9,
    PXI_FIFO_TAG_WM = 10,
    PXI_FIFO_TAG_FS = 11,           // the card library
    PXI_FIFO_TAG_OS = 12,
    PXI_FIFO_TAG_CTRDG = 13,        // the Game Boy Advance slot
    PXI_FIFO_TAG_CARD = 14,         // whether it is still there
    PXI_FIFO_TAG_WVR = 15           // gives it video memory for the wireless
};

#define PXI_FIFO_SUCCESS 0
#define PXI_FIFO_FAIL_SEND_ERR (-1)
#define PXI_FIFO_FAIL_SEND_FULL (-2)
#define PXI_FIFO_FAIL_RECV_ERR (-3)
#define PXI_FIFO_FAIL_RECV_EMPTY (-4)
#define PXI_FIFO_TAG_COUNT 32

// Error: the other side has nobody for this tag, and sends the word back.
typedef void (*PXIFifoCallback)(s32 tag, u32 data, BOOL error);

extern "C" {
void PXI_Init();
s32 PXI_SendWordByFifo(s32 tag, u32 data, BOOL error);
void PXI_SetFifoRecvCallback(s32 tag, PXIFifoCallback callback);
BOOL PXI_IsCallbackReady(s32 tag, MIProcessor processor);           // whether that one has set its callback
void PXIi_HandlerRecvFifoNotEmpty();
extern PXIFifoCallback PXIi_FifoCallbacks[PXI_FIFO_TAG_COUNT];
}

#define REG_PXI_FIFO_CONTROL (*(volatile u16*)0x04000184)
#define REG_PXI_FIFO_SEND (*(volatile u32*)0x04000188)
#define REG_PXI_FIFO_RECEIVE (*(volatile u32*)0x04100000)
#define PXI_FIFO_SEND_FULL 2
#define PXI_FIFO_RECEIVE_EMPTY 0x100
#define PXI_FIFO_ERROR 0x4000                   // until it is written
#define PXI_FIFO_ENABLE 0x8000

// What goes through: the tag, whether it comes back, 26 bits for the callback.
#define PXI_WORD(tag, error, data) (((tag) & 0x1F) | ((error) & 1) << 5 | (data) << 6)
#define PXI_WORD_TAG(word) ((word) & 0x1F)
#define PXI_WORD_ERROR 0x20
#define PXI_WORD_DATA(word) ((word) >> 6)

inline s32 PXIi_SendWord(u32 word)
{
    if (REG_PXI_FIFO_CONTROL & PXI_FIFO_ERROR) {
        REG_PXI_FIFO_CONTROL |= PXI_FIFO_ENABLE | PXI_FIFO_ERROR;
        return PXI_FIFO_FAIL_SEND_ERR;
    }
    u32 state = OS_DisableInterrupts();
    if (REG_PXI_FIFO_CONTROL & PXI_FIFO_SEND_FULL) {
        OS_RestoreInterrupts(state);
        return PXI_FIFO_FAIL_SEND_FULL;
    }
    REG_PXI_FIFO_SEND = word;
    OS_RestoreInterrupts(state);
    return PXI_FIFO_SUCCESS;
}

inline s32 PXIi_ReceiveWord(u32* word)
{
    if (REG_PXI_FIFO_CONTROL & PXI_FIFO_ERROR) {
        REG_PXI_FIFO_CONTROL |= PXI_FIFO_ENABLE | PXI_FIFO_ERROR;
        return PXI_FIFO_FAIL_RECV_ERR;
    }
    u32 state = OS_DisableInterrupts();
    if (REG_PXI_FIFO_CONTROL & PXI_FIFO_RECEIVE_EMPTY) {
        OS_RestoreInterrupts(state);
        return PXI_FIFO_FAIL_RECV_EMPTY;
    }
    *word = REG_PXI_FIFO_RECEIVE;
    OS_RestoreInterrupts(state);
    return PXI_FIFO_SUCCESS;
}
