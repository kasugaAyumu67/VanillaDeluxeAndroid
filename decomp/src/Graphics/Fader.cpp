#include "Graphics/Fader.hpp"
#include "Game/Game.hpp"
#include "Nitro/Os.hpp"

u8 Fader::activeFadeMasks;

u32 Fader::alphaBlendingPlane1;
u32 Fader::fadeFrames;
u32 Fader::alphaBlendingEVB;
u32 Fader::alphaBlendingEVA;
u32 Fader::alphaBlendingPlane2;
u8 Fader::staticMask[GX_LCD_HEIGHT];

#define PLANES_ALL (GX_PLANE_ALL | GX_PLANE_BACKDROP)

#define HALF_WIDTH (GX_LCD_WIDTH / 2)
#define HALF_HEIGHT (GX_LCD_HEIGHT / 2)

// The two windows are the left and the right half of what is open.
static inline void setOpenPart(s32 borderX, s32 borderY)
{
    G2_SetWnd0Position(borderX, borderY, HALF_WIDTH, GX_LCD_HEIGHT - borderY);
    G2_SetWnd1Position(HALF_WIDTH, borderY, GX_LCD_WIDTH - borderX, GX_LCD_HEIGHT - borderY);
}

static inline s32 clampBorder(s32 border)
{
    if (border < 0)
        return 0;
    if (border > HALF_WIDTH)
        return HALF_WIDTH;
    return border;
}

// A circle of 192 lines' radius: sqrt(192 * 192 - line * line).
const fx32 Fader::staticCircleBounds[GX_LCD_HEIGHT] = {
    0xC0000, 0xBFFF5, 0xBFFD5, 0xBFFA0, 0xBFF55, 0xBFEF5, 0xBFE80, 0xBFDF5,
    0xBFD55, 0xBFCA0, 0xBFBD5, 0xBFAF4, 0xBF9FE, 0xBF8F3, 0xBF7D3, 0xBF69C,
    0xBF551, 0xBF3EF, 0xBF278, 0xBF0EC, 0xBEF4A, 0xBED92, 0xBEBC4, 0xBE9E1,
    0xBE7E8, 0xBE5D9, 0xBE3B4, 0xBE179, 0xBDF28, 0xBDCC2, 0xBDA45, 0xBD7B2,
    0xBD508, 0xBD249, 0xBCF73, 0xBCC87, 0xBC984, 0xBC66B, 0xBC33B, 0xBBFF5,
    0xBBC98, 0xBB924, 0xBB599, 0xBB1F8, 0xBAE3F, 0xBAA6F, 0xBA688, 0xBA289,
    0xB9E74, 0xB9A46, 0xB9601, 0xB91A5, 0xB8D30, 0xB88A4, 0xB83FF, 0xB7F43,
    0xB7A6E, 0xB7581, 0xB707B, 0xB6B5D, 0xB6626, 0xB60D6, 0xB5B6D, 0xB55EB,
    0xB504F, 0xB4A9A, 0xB44CC, 0xB3EE4, 0xB38E1, 0xB32C5, 0xB2C8E, 0xB263E,
    0xB1FD2, 0xB194C, 0xB12AA, 0xB0BEE, 0xB0516, 0xAFE23, 0xAF714, 0xAEFE9,
    0xAE8A1, 0xAE13E, 0xAD9BD, 0xAD220, 0xACA66, 0xAC28F, 0xABA99, 0xAB286,
    0xAAA55, 0xAA206, 0xA9998, 0xA910B, 0xA885E, 0xA7F92, 0xA76A7, 0xA6D9B,
    0xA646E, 0xA5B21, 0xA51B2, 0xA4822, 0xA3E70, 0xA349C, 0xA2AA5, 0xA208B,
    0xA164E, 0xA0BEC, 0xA0166, 0x9F6BC, 0x9EBEC, 0x9E0F6, 0x9D5DA, 0x9CA98,
    0x9BF2E, 0x9B39C, 0x9A7E2, 0x99BFF, 0x98FF3, 0x983BC, 0x9775A, 0x96ACD,
    0x95E14, 0x9512E, 0x9441B, 0x936D9, 0x92968, 0x91BC7, 0x90DF5, 0x8FFF2,
    0x8F1BC, 0x8E352, 0x8D4B4, 0x8C5E1, 0x8B6D7, 0x8A795, 0x8981A, 0x88865,
    0x87875, 0x86848, 0x857DD, 0x84733, 0x83648, 0x8251A, 0x813A8, 0x801F0,
    0x7EFF0, 0x7DDA6, 0x7CB11, 0x7B82E, 0x7A4FA, 0x79174, 0x77D99, 0x76966,
    0x754D9, 0x73FEE, 0x72AA3, 0x714F3, 0x6FEDB, 0x6E858, 0x6D165, 0x6B9FD,
    0x6A21D, 0x689BE, 0x670DB, 0x6576E, 0x63D70, 0x622DB, 0x607A6, 0x5EBC9,
    0x5CF3A, 0x5B1EF, 0x593DC, 0x574F5, 0x5552B, 0x5346D, 0x512AA, 0x4EFCC,
    0x4CBBC, 0x4A65C, 0x47F8E, 0x4572A, 0x42D03, 0x400E0, 0x3D27D, 0x3A184,
    0x36D86, 0x335F0, 0x2F9FA, 0x2B881, 0x26FCB, 0x21CEF, 0x1BA40, 0x13920
};

void Fader::updateStaticMask(s32 playerID)
{
    switch (fadeMaskShape[playerID]) {
    case RECTANGLE: {
        s32 borderY = brightnessFactor[playerID] * HALF_HEIGHT >> 12;
        s32 borderX = brightnessFactor[playerID] * HALF_WIDTH >> 12;
        setOpenPart(borderX, borderY);
        break;
    }
    case RHOMBUS:
        for (s32 i = 0; i < HALF_HEIGHT; i++) {
            s32 border = clampBorder(FX_Mul(brightnessFactor[playerID], GX_LCD_WIDTH) - i * HALF_WIDTH / HALF_HEIGHT);
            staticMask[GX_LCD_HEIGHT - 1 - i] = border;
            staticMask[i] = staticMask[GX_LCD_HEIGHT - 1 - i];
        }
        setOpenPart(staticMask[0], 0);
        break;
    case ELLIPSE: {
        fx32 size = FX32(1) - brightnessFactor[playerID];
        fx32 scale = FX_Div(FX32(1), size);
        for (s32 i = 0; i < HALF_HEIGHT; i++) {
            s32 line = FX_Mul(HALF_HEIGHT - i, scale);
            s32 border;
            if (line >= GX_LCD_HEIGHT || size == 0)
                border = HALF_WIDTH;
            else
                border = clampBorder(HALF_WIDTH - (FX_Mul(size, staticCircleBounds[line]) >> 12));
            staticMask[GX_LCD_HEIGHT - 1 - i] = border;
            staticMask[i] = staticMask[GX_LCD_HEIGHT - 1 - i];
        }
        setOpenPart(staticMask[0], 0);
        break;
    }
    }
}

void Fader::setupStaticMask(u32 flags, s32 playerID)
{
    GX_SetVisibleWnd(GX_WND_W0 | GX_WND_W1);
    G2_SetWnd0InsidePlane(GX_PLANE_ALL, true);
    G2_SetWnd1InsidePlane(GX_PLANE_ALL, true);
    G2_SetWndOutsidePlane(GX_PLANE_NONE, false);
    if (flags & MASK_CLOSED) {
        G2_SetWnd0Position(HALF_WIDTH, 0, HALF_WIDTH, 0);
        G2_SetWnd1Position(0, 0, 0, 0);
        for (s32 i = 0; i < GX_LCD_HEIGHT; i++)
            staticMask[i] = HALF_WIDTH;
    } else {
        setOpenPart(0, 0);
        for (s32 i = 0; i < GX_LCD_HEIGHT; i++)
            staticMask[i] = 0;
    }
    if (fadeMaskShape[playerID] == RHOMBUS || fadeMaskShape[playerID] == ELLIPSE) {
        OS_DisableIrq();
        OS_SetIrqFunction(OS_IE_H_BLANK, hBlankIrqHandler);
        OS_EnableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(true);
        OS_EnableIrq();
        updateStaticMask(playerID);
    }
}

// The next line's borders.
void Fader::hBlankIrqHandler()
{
    s32 line = REG_VCOUNT;
    if (line < GX_LCD_HEIGHT)
        setOpenPart(staticMask[line], 0);
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
}

void Fader::prepareFadeOut()
{
    for (s32 i = 0; i < 2; i++)
        fadingState[i] |= FADING_OUT | START_OUT;
}

void Fader::prepareFadeIn()
{
    for (s32 i = 0; i < 2; i++)
        fadingState[i] |= FADING_IN | START_IN;
}

void Fader::disableSubScreenFading()
{
    for (s32 i = 0; i < 2; i++)
        fadingTarget[i] &= ~SUB_SCREEN;
}

void Fader::enableSubScreenFading()
{
    for (s32 i = 0; i < 2; i++)
        fadingTarget[i] |= SUB_SCREEN;
}

void Fader::disableMainScreenFading()
{
    for (s32 i = 0; i < 2; i++)
        fadingTarget[i] &= ~MAIN_SCREEN;
}

void Fader::enableMainScreenFading()
{
    for (s32 i = 0; i < 2; i++)
        fadingTarget[i] |= MAIN_SCREEN;
}

bool Fader::fadedOut()
{
    bool done = false;
    for (s32 i = 0; i < 2; i++)
        done |= !(fadingState[i] & FADING_OUT);
    return done;
}

bool Fader::fadedIn()
{
    bool done = false;
    for (s32 i = 0; i < 2; i++)
        done |= !(fadingState[i] & FADING_IN);
    return done;
}

bool Fader::updateFadeOut(s32 frames, s32 playerID)
{
    if (fadeFrames != 0)
        frames = fadeFrames;
    if (!(fadingState[playerID] & STARTED_OUT)) {
        fadingState[playerID] = FADING_OUT | STARTED_OUT;
        if (frames == 0)
            brightnessIncrement[playerID] = FX32(1);
        else
            brightnessIncrement[playerID] = FX_Div(FX32(1), frames << 12);
        if (playerID == (s32)Game::localPlayerID && (fadingTarget[playerID] & MAIN_SCREEN)) {
            switch (fadingType) {
            case STATIC_MASK:
                setupStaticMask(MASK_OPEN, playerID);
                break;
            case FADE_MASK:
                activeFadeMasks |= 1 << playerID;
                break;
            }
        }
    }
    return !(fadingState[playerID] & FADING_OUT);
}

bool Fader::fadeOut(s32 frames)
{
    for (s32 i = 0; i < 2; i++)
        updateFadeOut(frames, i);
    return fadedOut();
}

bool Fader::updateFadeIn(s32 frames, s32 playerID)
{
    if (fadeFrames != 0)
        frames = fadeFrames;
    if (!(fadingState[playerID] & STARTED_IN)) {
        fadingState[playerID] = FADING_IN | STARTED_IN;
        if (frames == 0)
            brightnessIncrement[playerID] = FX32(-1);
        else
            brightnessIncrement[playerID] = FX_Div(FX32(-1), frames << 12);
        if (playerID == (s32)Game::localPlayerID && (fadingTarget[playerID] & MAIN_SCREEN)) {
            GX_SetVisiblePlane(Game::visiblePlaneMain);
            switch (fadingType) {
            case STATIC_MASK:
                setupStaticMask(MASK_CLOSED, playerID);
                break;
            case FADE_MASK:
                enableDelay = 4;
                activeFadeMasks |= 1 << playerID;
                GX_SetVisiblePlane(GX_PLANE_NONE);
                break;
            }
        }
    }
    return !(fadingState[playerID] & FADING_IN);
}

static inline void stopLineInterrupts()
{
    OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(false);
    OS_EnableIrq();
}

void Fader::update()
{
    s32 localID = Game::localPlayerID;
    bool localFading = false;
    for (s32 i = 0; i < 2; i++) {
        if (fadingState[i] == 0)
            continue;
        if (i == localID)
            localFading = true;
        if (fadingStopped)
            continue;
        if (fadingState[i] & STARTED_IN) {
            brightnessFactor[i] += brightnessIncrement[i];
            if (brightnessFactor[i] > 0)
                continue;
            brightnessFactor[i] = 0;
            fadingState[i] = 0;
            activeFadeMasks &= ~(1 << i);
            if (i != localID)
                continue;
            localFading = false;
            if (fadingTarget[i] & MAIN_SCREEN) {
                if (fadingType == STATIC_MASK) {
                    GX_SetVisibleWnd(GX_WND_NONE);
                    stopLineInterrupts();
                }
                restoreAlphaBlending();
            }
        } else if (fadingState[i] & STARTED_OUT) {
            brightnessFactor[i] += brightnessIncrement[i];
            if (brightnessFactor[i] < FX32(1))
                continue;
            brightnessFactor[i] = FX32(1);
            fadingState[i] = FADED_OUT;
            activeFadeMasks &= ~(1 << i);
            if (i != localID)
                continue;
            localFading = false;
            if (fadingTarget[i] & MAIN_SCREEN) {
                GX_SetVisiblePlane(GX_PLANE_NONE);
                if (fadingType == STATIC_MASK) {
                    G2_SetWnd0Position(0, 0, 0, 0);
                    G2_SetWnd1Position(0, 0, 0, 0);
                    stopLineInterrupts();
                } else {
                    G2_SetBlendBrightness(PLANES_ALL, targetBrightness);
                }
            }
            if (fadingTarget[i] & SUB_SCREEN)
                G2S_SetBlendBrightness(PLANES_ALL, targetBrightness);
        }
    }
    if (!localFading)
        return;

    if (fadingTarget[localID] & MAIN_SCREEN) {
        if (fadingType == STATIC_MASK) {
            updateStaticMask(localID);
        } else if (fadingType == FADE_MASK) {
            if (enableDelay != 0 && --enableDelay == 0) {
                GX_SetVisiblePlane(Game::visiblePlaneMain);
                restoreAlphaBlending();
            }
            u8 shape = fadeMaskShape[localID];
            s32 alpha = 31;
            Vec3 scale;
            if (shape >= FadeMask::SLIDE_DOWN) {
                scale.x = FX32(1);
                scale.y = FX32(1);
                scale.z = brightnessFactor[localID];        // how far it slides
            } else {
                fx32 size = (FX32(1) - brightnessFactor[localID]) * 384;
                if (size < FX32(1))
                    size = FX32(1);
                scale.x = size;
                scale.y = size;
                scale.z = size;
                if (shape != FadeMask::CIRCLE && brightnessFactor[localID] < FX32(0.25))
                    alpha = brightnessFactor[localID] >> 5;
            }
            mask.update((FadeMask::Shape)shape, &scale, GX_RGB(0, 0, 0), alpha, (FadeMask::Mode)fadingMode);
        } else {
            G2_SetBlendBrightness(PLANES_ALL, targetBrightness * brightnessFactor[localID] >> 12);
        }
    }
    if (fadingTarget[localID] & SUB_SCREEN)
        G2S_SetBlendBrightness(PLANES_ALL, targetBrightness * brightnessFactor[localID] >> 12);
}

static inline void setMaskBlending()
{
    G2_SetBlendAlpha(GX_PLANE_BG0, PLANES_ALL & ~GX_PLANE_BG0, 15, 15);
}

void Fader::setupSceneFading(FadingType type, bool fadeBright, bool staticBlend)
{
    s32 localID = Game::localPlayerID;
    targetBrightness = fadeBright ? 16 : -16;
    for (s32 i = 0; i < 2; i++) {
        fadingState[i] = FADING_IN | START_IN;
        brightnessIncrement[i] = 0;
    }
    fadingType = type;
    enableDelay = 4;
    fadeFrames = 0;
    fadingStopped = false;
    fadingMode = FadeMask::MODE_CENTER;

    if (fadingTarget[localID] & MAIN_SCREEN) {
        if (fadingType == FADE_MASK) {
            if (mask.loadMaskModels()) {
                activeFadeMasks = 3;
                setMaskBlending();
            } else {
                fadingType = FADE_ONLY;
            }
        } else if (fadingType == STATIC_MASK) {
            setupStaticMask(MASK_CLOSED, localID);
            if (staticBlend)
                setMaskBlending();
        }
        if (fadingType != FADE_MASK && fadingType != STATIC_MASK) {
            G2_SetBlendBrightness(PLANES_ALL, targetBrightness);
            GX_SetVisibleWnd(GX_WND_NONE);
        }
    }
    if (fadingTarget[localID] & SUB_SCREEN) {
        G2S_SetBlendBrightness(PLANES_ALL, targetBrightness);
        GXS_SetVisibleWnd(GX_WND_NONE);
    }
}

Fader::Fader()
{
    for (s32 i = 0; i < 2; i++)
        fadingTarget[i] = MAIN_SCREEN | SUB_SCREEN;
}
