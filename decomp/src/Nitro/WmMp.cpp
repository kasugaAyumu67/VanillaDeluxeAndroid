// MP: many times a second the parent sends one packet to all children, and each of them answers.
#include "Nitro/WmInternal.hpp"

#define PARENT_FOOTER_SIZE 4            // what goes with the data of a packet
#define CHILD_FOOTER_SIZE 2
#define RECEIVE_SIZE_UNIT 64            // two buffers, whole cache lines
#define SEND_SIZE_UNIT 32

struct StartMPCommand {
    u16 apiid;
    u16 reserved;
    void* receiveBuffer;
    u32 receiveSize;                    // one of the two buffers
    void* sendBuffer;
    u32 sendSize;
    WMMPParam param;
};
CHECK_SIZEOF(StartMPCommand, 0x30);

struct MPParameterCommand {
    u16 apiid;
    u16 reserved;
    WMMPParam param;
};
CHECK_SIZEOF(MPParameterCommand, 0x20);

s32 WM_EndMP(WMCallbackFunc callback)
{
    WMWork* work = WMi_GetSystemWork();
    s32 result = WMi_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_REFRESH(work->status->isMPOn);
    if (!work->status->isMPOn)
        return WM_ERRCODE_ILLEGAL_STATE;
    WMi_SetCallbackTable(WM_APIID_END_MP, callback);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_END_MP, 0));
}

s32 WM_SetMPDataToPortEx(WMCallbackFunc callback, void* arg, const void* data, u16 size, u16 to, u16 port, u16 priority)
{
    u16 receivers = 1;
    WMStatus* status = WMi_GetSystemWork()->status;
    s32 result = WMi_CheckStateEx(2, WM_STATE_MP_PARENT, WM_STATE_MP_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;

    WM_REFRESH(status->mpSendSize);
    u16 packetSize = status->mpSendSize;
    WM_REFRESH(status->aid);
    BOOL isParent = status->aid == 0;
    if (isParent == true) {
        WM_REFRESH(status->children);
        receivers = status->children;
        WM_REFRESH(status->mpReadyConsoles);
    }
    if (data == NULL)
        return WM_ERRCODE_INVALID_PARAM;
    if (receivers == 0)
        return WM_ERRCODE_NO_CHILD;
    DC_InvalidateRange(&status->mpSendBuffer, 2);
    if (data == status->mpSendBuffer)
        return WM_ERRCODE_INVALID_PARAM;
    if (size + (isParent ? PARENT_FOOTER_SIZE : CHILD_FOOTER_SIZE) > packetSize)
        return WM_ERRCODE_INVALID_PARAM;
    if (size == 0)
        return WM_ERRCODE_INVALID_PARAM;
    DC_StoreRange(data, size);
    return WMi_GetSentResult(WMi_SendCommand(WM_APIID_SET_MP_DATA, 7, data, (u32)size, (u32)to, (u32)port, (u32)priority,
                                             callback, arg));
}

s32 WM_SetMPFrequency(WMCallbackFunc callback, u16 frequency)
{
    WMMPParam param;
    MI_CpuClear32(&param, sizeof(param));
    param.mask = WM_MP_PARAM_MIN_FREQUENCY | WM_MP_PARAM_FREQUENCY;
    param.minFrequency = frequency;
    param.frequency = frequency;
    return WM_SetMPParameter(callback, &param);
}

s32 WM_SetMPParameter(WMCallbackFunc callback, const WMMPParam* param)
{
    WMi_GetSystemWork();
    s32 result = WMi_CheckInitialized();
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WMi_SetCallbackTable(WM_APIID_SET_MP_PARAMETER, callback);
    MPParameterCommand command;
    MI_CpuClear32(&command, sizeof(command));
    command.apiid = WM_APIID_SET_MP_PARAMETER;
    MIi_CpuCopy32(param, &command.param, sizeof(command.param));
    return WMi_GetSentResult(WMi_SendCommandDirect(&command, sizeof(command)));
}

s32 WM_StartMP(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize, u16 frequency)
{
    WMMPParam param;
    MI_CpuClear32(&param, sizeof(param));
    param.mask = WM_MP_PARAM_MIN_FREQUENCY | WM_MP_PARAM_FREQUENCY;
    param.minFrequency = frequency;
    param.frequency = frequency;
    return WMi_StartMP(callback, receiveBuffer, receiveSize, sendBuffer, sendSize, &param);
}

s32 WM_StartMPEx(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize, u16 frequency,
                 u16 defaultRetryCount, BOOL pollFewest, BOOL singlePacket, BOOL fixedFrequency, BOOL ignoreFatalError)
{
    WMMPParam param;
    MI_CpuClear32(&param, sizeof(param));
    param.mask = WM_MP_PARAM_MIN_FREQUENCY | WM_MP_PARAM_FREQUENCY | WM_MP_PARAM_DEFAULT_RETRY_COUNT | WM_MP_PARAM_POLLS_FEWEST
                 | WM_MP_PARAM_SINGLE_PACKET | WM_MP_PARAM_IGNORES_FATAL_ERROR;
    param.minFrequency = frequency;
    param.frequency = frequency;
    param.defaultRetryCount = defaultRetryCount;
    param.pollsFewest = pollFewest;
    param.isSinglePacket = singlePacket;
    param.ignoresFatalError = ignoreFatalError;
    if (fixedFrequency) {
        param.mask |= WM_MP_PARAM_MAX_FREQUENCY;
        param.maxFrequency = frequency;
    }
    return WMi_StartMP(callback, receiveBuffer, receiveSize, sendBuffer, sendSize, &param);
}

s32 WMi_StartMP(WMCallbackFunc callback, void* receiveBuffer, u16 receiveSize, void* sendBuffer, u16 sendSize,
                const WMMPParam* param)
{
    WMStatus* status = WMi_GetSystemWork()->status;
    s32 result = WMi_CheckStateEx(2, WM_STATE_PARENT, WM_STATE_CHILD);
    if (result != WM_ERRCODE_SUCCESS)
        return result;
    WM_REFRESH(status->aid);
    WM_REFRESH(status->powerMode);
    if (status->aid != 0 && status->powerMode != 1)
        return WM_ERRCODE_ILLEGAL_STATE;
    WM_REFRESH(status->isMPOn);
    if (status->isMPOn == true)
        return WM_ERRCODE_ILLEGAL_STATE;
    if (receiveSize % RECEIVE_SIZE_UNIT != 0)
        return WM_ERRCODE_INVALID_PARAM;
    if (sendSize % SEND_SIZE_UNIT != 0)
        return WM_ERRCODE_INVALID_PARAM;
    WM_REFRESH(status->mpIgnoresSizes);
    if (!status->mpIgnoresSizes) {
        if (receiveSize < WM_GetMPReceiveBufferSize())
            return WM_ERRCODE_INVALID_PARAM;
        if (sendSize < WM_GetMPSendBufferSize())
            return WM_ERRCODE_INVALID_PARAM;
    }
    WMi_SetCallbackTable(WM_APIID_START_MP, callback);
    StartMPCommand command;
    MI_CpuClear32(&command, sizeof(command));
    command.apiid = WM_APIID_START_MP;
    command.receiveBuffer = receiveBuffer;
    command.receiveSize = receiveSize / 2;
    command.sendBuffer = sendBuffer;
    command.sendSize = sendSize;
    MIi_CpuCopy32(param, &command.param, sizeof(command.param));
    return WMi_GetSentResult(WMi_SendCommandDirect(&command, sizeof(command)));
}
