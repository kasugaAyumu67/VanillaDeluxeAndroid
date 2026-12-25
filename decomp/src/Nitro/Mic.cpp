#include "Nitro/Mic.hpp"
#include "Nitro/Spi.hpp"

enum MICCommand {
    MIC_COMMAND_SAMPLING = 0x40,
    MIC_COMMAND_AUTO_ON,
    MIC_COMMAND_AUTO_OFF,
    MIC_COMMAND_BUFFER_FULL = 0x51      // only comes
};

// What the other processor gets for the type.
#define MIC_AD_12BIT 1
#define MIC_AD_SIGNED 2
#define MIC_AD_FILTER_OFF 4
#define MIC_AD_LOOP 0x10

struct MICWork {
    volatile BOOL isBusy;
    MICCallback callback;
    void* callbackArg;
    volatile MICResult result;          // for the functions that wait
    MICCallback fullCallback;
    void* fullCallbackArg;
    u16* sampleTo;                      // of a single request
};
CHECK_SIZEOF(MICWork, 0x1C);

// The other processor writes them.
#define MIC_LAST_SAMPLING_ADDRESS (*(void* volatile*)0x027FFF90)
#define MIC_SAMPLE (*(volatile u16*)0x027FFF94)

extern "C" {
u16 MICi_IsInitialized;
MICWork MICi_Work;

void MicWaitBusy();
void MicGetResultCallback(MICResult result, void* arg);
BOOL MicStopAutoSampling();
BOOL MicStartAutoSampling(void* buffer, u32 size, u32 rate, u8 type);
void MicCommonCallback(s32 tag, u32 data, BOOL error);
}

static inline BOOL sendWord(u32 word)
{
    return PXI_SendWordByFifo(PXI_FIFO_TAG_MIC, word, false) >= 0;
}

// False: another request is under way.
static inline BOOL lock()
{
    u32 irq = OS_DisableInterrupts();
    if (MICi_Work.isBusy) {
        OS_RestoreInterrupts(irq);
        return false;
    }
    MICi_Work.isBusy = true;
    OS_RestoreInterrupts(irq);
    return true;
}

static inline void unlockAndCall(MICResult result)
{
    if (MICi_Work.isBusy)
        MICi_Work.isBusy = false;
    MICCallback callback = MICi_Work.callback;
    if (callback != NULL) {
        MICi_Work.callback = NULL;
        callback(result, MICi_Work.callbackArg);
    }
}

void MicWaitBusy()
{
    while (MICi_Work.isBusy == true) {
    }
}

void MicGetResultCallback(MICResult result, void* arg)
{
    MICi_Work.result = result;
}

BOOL MicStopAutoSampling()
{
    return sendWord(SPI_PXI_START | SPI_PXI_END | SPI_PXI_COMMAND(MIC_COMMAND_AUTO_OFF));
}

BOOL MicStartAutoSampling(void* buffer, u32 size, u32 rate, u8 type)
{
    if (!sendWord(SPI_PXI_START | SPI_PXI_COMMAND(MIC_COMMAND_AUTO_ON) | type))
        return false;
    if (!sendWord(SPI_PXI_WORD(1, SPI_PXI_HIGH(buffer))))
        return false;
    if (!sendWord(SPI_PXI_WORD(2, SPI_PXI_LOW(buffer))))
        return false;
    if (!sendWord(SPI_PXI_WORD(3, SPI_PXI_HIGH(size))))
        return false;
    if (!sendWord(SPI_PXI_WORD(4, SPI_PXI_LOW(size))))
        return false;
    if (!sendWord(SPI_PXI_WORD(5, SPI_PXI_HIGH(rate))))
        return false;
    return sendWord(SPI_PXI_END | SPI_PXI_WORD(6, SPI_PXI_LOW(rate)));
}

void MicCommonCallback(s32 tag, u32 data, BOOL error)
{
    if (error)
        unlockAndCall(MIC_RESULT_FATAL_ERROR);

    u16 command = SPI_PXI_ANSWER_COMMAND(data);
    MICResult result;
    switch (SPI_PXI_ANSWER_RESULT(data)) {
    case SPI_PXI_RESULT_SUCCESS:
        result = MIC_RESULT_SUCCESS;
        break;
    case SPI_PXI_RESULT_INVALID_COMMAND:
        result = MIC_RESULT_INVALID_COMMAND;
        break;
    case SPI_PXI_RESULT_INVALID_PARAMETER:
        result = MIC_RESULT_ILLEGAL_PARAMETER;
        break;
    case SPI_PXI_RESULT_ILLEGAL_STATUS:
        result = MIC_RESULT_ILLEGAL_STATUS;
        break;
    case SPI_PXI_RESULT_EXCLUSIVE:
        result = MIC_RESULT_BUSY;
        break;
    default:
        result = MIC_RESULT_FATAL_ERROR;
        break;
    }

    if (command == MIC_COMMAND_BUFFER_FULL) {
        if (MICi_Work.fullCallback != NULL)
            MICi_Work.fullCallback(result, MICi_Work.fullCallbackArg);
        return;
    }
    if (command == MIC_COMMAND_SAMPLING && MICi_Work.sampleTo != NULL)
        *MICi_Work.sampleTo = MIC_SAMPLE;
    unlockAndCall(result);
}

void* MIC_GetLastSamplingAddress()
{
    return MIC_LAST_SAMPLING_ADDRESS;
}

MICResult MIC_StopAutoSampling()
{
    MICi_Work.result = MIC_StopAutoSamplingAsync(MicGetResultCallback, NULL);
    if (MICi_Work.result == MIC_RESULT_SUCCESS)
        MicWaitBusy();
    return MICi_Work.result;
}

MICResult MIC_StopAutoSamplingAsync(MICCallback callback, void* arg)
{
    if (!lock())
        return MIC_RESULT_BUSY;
    MICi_Work.callback = callback;
    MICi_Work.callbackArg = arg;
    return MicStopAutoSampling() ? MIC_RESULT_SUCCESS : MIC_RESULT_SEND_ERROR;
}

MICResult MIC_StartAutoSampling(const MICAutoParam* param)
{
    MICi_Work.result = MIC_StartAutoSamplingAsync(param, MicGetResultCallback, NULL);
    if (MICi_Work.result == MIC_RESULT_SUCCESS)
        MicWaitBusy();
    return MICi_Work.result;
}

MICResult MIC_StartAutoSamplingAsync(const MICAutoParam* param, MICCallback callback, void* arg)
{
    if ((u32)param->buffer & 31)
        return MIC_RESULT_ILLEGAL_PARAMETER;
    if (param->size & 31)
        return MIC_RESULT_ILLEGAL_PARAMETER;
    if (param->size == 0)
        return MIC_RESULT_ILLEGAL_PARAMETER;
    if (param->rate < MIC_RATE_MIN)
        return MIC_RESULT_ILLEGAL_PARAMETER;

    u8 type;
    switch (param->type) {
    case MIC_SAMPLING_TYPE_8BIT:
        type = 0;
        break;
    case MIC_SAMPLING_TYPE_12BIT:
        type = MIC_AD_12BIT;
        break;
    case MIC_SAMPLING_TYPE_SIGNED_8BIT:
        type = MIC_AD_SIGNED;
        break;
    case MIC_SAMPLING_TYPE_SIGNED_12BIT:
        type = MIC_AD_12BIT | MIC_AD_SIGNED;
        break;
    case MIC_SAMPLING_TYPE_12BIT_FILTER_OFF:
        type = MIC_AD_12BIT | MIC_AD_FILTER_OFF;
        break;
    case MIC_SAMPLING_TYPE_SIGNED_12BIT_FILTER_OFF:
        type = MIC_AD_12BIT | MIC_AD_SIGNED | MIC_AD_FILTER_OFF;
        break;
    default:
        return MIC_RESULT_ILLEGAL_PARAMETER;
    }
    if (param->isLooping)
        type |= MIC_AD_LOOP;

    if (!lock())
        return MIC_RESULT_BUSY;
    MICi_Work.callback = callback;
    MICi_Work.callbackArg = arg;
    MICi_Work.fullCallback = param->fullCallback;
    MICi_Work.fullCallbackArg = param->fullCallbackArg;
    return MicStartAutoSampling(param->buffer, param->size, param->rate, type) ? MIC_RESULT_SUCCESS : MIC_RESULT_SEND_ERROR;
}

void MIC_Init()
{
    if (MICi_IsInitialized)
        return;
    MICi_IsInitialized = true;
    MICi_Work.isBusy = false;
    MICi_Work.callback = NULL;
    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_MIC, MI_PROCESSOR_ARM7)) {
    }
    MIC_LAST_SAMPLING_ADDRESS = NULL;
    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_MIC, MicCommonCallback);
}
