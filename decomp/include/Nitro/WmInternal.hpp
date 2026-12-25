#pragma once

// What the wireless library keeps on this side. The device belongs to the other processor: requests go there in one of ten
// buffers, and what happens comes back in others.
#include "Nitro/Mi.hpp"
#include "Nitro/Os.hpp"
#include "Nitro/Wm.hpp"

#define WM_AID_COUNT 16
#define WM_AID_IS_CHILD(aid) ((aid) >= 1 && (aid) < WM_AID_COUNT)
#define WM_PORT_COUNT 16
#define WM_CHANNEL_MAX 14
#define WM_DMA_CHANNEL_MAX 3
#define WM_PACKET_SIZE_MAX 512
#define WM_COMMAND_SIZE 0x100
#define WM_COMMAND_COUNT 10
#define WM_COMMAND_FREE 0x8000          // with the API's number: this processor can use the buffer
#define WM_CACHE_ALIGNED(size) (((size) + 31) & ~31)

struct WMCommand {
    u16 apiid;
    u16 reserved;
    u32 params[(WM_COMMAND_SIZE - 4) / 4];
};
CHECK_SIZEOF(WMCommand, WM_COMMAND_SIZE);

struct WMWork {
    void* arm7Work;
    WMStatus* status;
    u32 unk8;
    void* indicationBuffer;
    WMCommand* receiveBuffer;
    u16 dmaChannel;
    u16 hasNoStatus;
    WMCallbackFunc callbacks[WM_APIID_COUNT];
    WMCallbackFunc indicationCallback;
    WMCallbackFunc portCallbacks[WM_PORT_COUNT];
    void* portCallbackArgs[WM_PORT_COUNT];
    u32 connected;                      // a bit for each console
    u16 aid;
    u8 padding152[0xAE];
};
CHECK_SIZEOF(WMWork, 0x200);

struct WMMemory {                       // of WM_Init
    WMWork work;
    u8 arm7Work[0x300];
    u8 status[0x800];                   // WMStatus
    u8 indicationBuffer[0x100];
    WMCommand receiveBuffer;
};
CHECK_SIZEOF(WMMemory, 0xF00);

extern "C" {
extern u16 wmInitialized;
extern WMWork* wm9buf;
extern OSMessageQueue bufMsgQ;          // the buffers for requests that aren't in use

// These give a WMErrCode.
s32 WMi_InitCore(void* work, u16 dmaChannel, u32 size);
s32 WMi_CheckInitialized();
s32 WMi_CheckIdle();
s32 WMi_CheckStateEx(s32 count, ...);                   // the states that are all right, as words
s32 WMi_SendCommand(u16 apiid, u16 count, ...);         // parameters, as words
s32 WMi_SendCommandDirect(const void* command, u32 size);
s32 WMi_StartMP(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize,
                const WMMPParam* param);

WMWork* WMi_GetSystemWork();
void WMi_SetCallbackTable(u16 apiid, WMCallbackFunc callback);
u16 WMi_GetMPReadyAIDs();
void WmClearFifoRecvFlag();
void WmReceiveFifo(s32 tag, u32 data, BOOL error);
WMCommand* WmGetCommandBuffer4Arm7();                   // NULL: all are in use
}

// What the functions with a callback return when the request is on its way.
inline s32 WMi_GetSentResult(s32 result)
{
    return result == WM_ERRCODE_SUCCESS ? WM_ERRCODE_OPERATING : result;
}

// The other processor writes to the memory, the cache doesn't know.
#define WM_REFRESH(field) DC_InvalidateRange(&(field), sizeof(field))
