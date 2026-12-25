#include "Nitro/Pad.hpp"
#include "Graphics/GFX.hpp"
#include "System/Input.hpp"

#define TOUCH_SAMPLES 9             // the other processor fills them again and again, four in a frame
#define TOUCH_SAMPLES_PER_FRAME 4

namespace Input {

TPData touchSamples[TOUCH_SAMPLES];
TPData lastTouch;

static const TPData untouched = { 0xFF, 0xFF, 0, TP_VALIDITY_VALID };

// Only a point between two others counts: the first and the last of a touch are often wrong.
void readTouchPad(TPData* point)
{
    if (PAD_DetectFold()) {
        *point = untouched;
        return;
    }

    TPData samples[TOUCH_SAMPLES_PER_FRAME];
    s32 first = TP_GetLatestIndexInAuto() - TOUCH_SAMPLES_PER_FRAME;
    bool touched = false;
    for (s32 i = 0; i < TOUCH_SAMPLES_PER_FRAME; i++) {
        s32 index = first + i;
        if (index < 0)
            index += TOUCH_SAMPLES;
        if (touchSamples[index].touch)
            touched = true;
        if (touchSamples[index].validity != TP_VALIDITY_VALID)
            samples[i].touch = 0;
        else
            samples[i] = touchSamples[index];
    }
    if (samples[3].touch && samples[2].touch && samples[1].touch)
        TP_GetCalibratedPoint(&lastTouch, &samples[2]);
    else if (samples[0].touch && samples[1].touch && samples[2].touch)
        TP_GetCalibratedPoint(&lastTouch, &samples[1]);
    else if (!touched)
        lastTouch = untouched;
    *point = lastTouch;
}

void initTouchPad()
{
    TPCalibrateParam calibration;
    TP_Init();
    if (TP_GetUserInfo(&calibration))
        TP_SetCalibrateParam(&calibration);
    TP_RequestAutoSamplingStartAsync(0, TOUCH_SAMPLES_PER_FRAME, touchSamples, TOUCH_SAMPLES);
    TP_WaitBusy(TP_REQUEST_AUTO_ON);
    if (TP_CheckError(TP_REQUEST_AUTO_ON))
        OS_Terminate();
}

// Opposite directions, which only a broken console can report together, are ignored.
u16 readKeys()
{
    if (PAD_DetectFold())
        return 0;
    u16 keys = PAD_Read();
    if ((keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) == (PAD_KEY_LEFT | PAD_KEY_RIGHT))
        keys &= ~(PAD_KEY_LEFT | PAD_KEY_RIGHT);
    if ((keys & (PAD_KEY_UP | PAD_KEY_DOWN)) == (PAD_KEY_UP | PAD_KEY_DOWN))
        keys &= ~(PAD_KEY_UP | PAD_KEY_DOWN);
    return keys;
}

}

void GFX::onInit()
{
}
