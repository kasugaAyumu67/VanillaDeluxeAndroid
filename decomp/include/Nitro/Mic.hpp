#pragma once

// The DS SDK's microphone library.
#include "Types.hpp"

enum MICResult {
    MIC_RESULT_SUCCESS,
    MIC_RESULT_BUSY,
    MIC_RESULT_ILLEGAL_PARAMETER,
    MIC_RESULT_SEND_ERROR,
    MIC_RESULT_INVALID_COMMAND,
    MIC_RESULT_ILLEGAL_STATUS,
    MIC_RESULT_FATAL_ERROR
};

enum MICSamplingType {
    MIC_SAMPLING_TYPE_8BIT,
    MIC_SAMPLING_TYPE_12BIT,
    MIC_SAMPLING_TYPE_SIGNED_8BIT,
    MIC_SAMPLING_TYPE_SIGNED_12BIT,
    MIC_SAMPLING_TYPE_12BIT_FILTER_OFF,
    MIC_SAMPLING_TYPE_SIGNED_12BIT_FILTER_OFF
};

typedef void (*MICCallback)(MICResult result, void* arg);

struct MICAutoParam {
    MICSamplingType type;
    void* buffer;               // this and its size: multiples of 32
    u32 size;
    u32 rate;                   // the CPU's cycles from one sample to the next
    BOOL isLooping;             // starts over when the buffer is full
    MICCallback fullCallback;   // called then
    void* fullCallbackArg;
};

#define MIC_RATE_MIN 1024

extern "C" {
void MIC_Init();
MICResult MIC_StartAutoSamplingAsync(const MICAutoParam* param, MICCallback callback, void* arg);
MICResult MIC_StartAutoSampling(const MICAutoParam* param);
MICResult MIC_StopAutoSamplingAsync(MICCallback callback, void* arg);
MICResult MIC_StopAutoSampling();
void* MIC_GetLastSamplingAddress();
}
