// Stand-ins for the SDK types that the reference's headers mention, so that clang can lay out its classes for
// tools/draft.py. Only sizes and fields that are used matter; the reference's own size checks confirm them.
#pragma once
#include <stddef.h>
#include <stdarg.h>
typedef signed char s8; typedef unsigned char u8; typedef short s16; typedef unsigned short u16;
typedef long s32; typedef unsigned long u32; typedef long long s64; typedef unsigned long long u64;
typedef volatile u8 vu8; typedef volatile u16 vu16; typedef volatile u32 vu32;
typedef int BOOL; typedef float f32;
typedef s16 fx16; typedef s32 fx32; typedef s64 fx64; typedef fx64 fx64c; typedef u16 GXRgb; typedef u64 OSTick;
struct VecFx32 { fx32 x, y, z; };
struct VecFx16 { fx16 x, y, z; };
struct MtxFx22 { fx32 a[2][2]; };
struct MtxFx33 { union { fx32 a[3][3]; fx32 m[3][3]; }; };
struct MtxFx43 { union { fx32 a[4][3]; fx32 m[4][3]; }; };
struct MtxFx44 { union { fx32 a[4][4]; fx32 m[4][4]; }; };
struct GXOamAttr { union { struct { u16 attr0, attr1, attr2, _3; }; u32 attr01; }; };
#define SIZED(name, size) struct name { u32 word[(size) / 4]; }
struct NNSG2dFont { void* pRes; void* cinfo; };
struct NNSG3dResMdlInfo { u8 sbcType, scalingRule, texMtxMode, numNode, numMat, numShp, firstUnusedMtxStackID, dummy_; fx32 posScale, invPosScale;
    u16 numVertex, numPolygon, numTriangle, numQuad; fx16 boxX, boxY, boxZ, boxW, boxH, boxD; fx32 boxPosScale, boxInvPosScale; };
struct NNSG3dResMdl { u32 size, ofsSbc, ofsMat, ofsShp, ofsEvpMtx; NNSG3dResMdlInfo info; };
struct NNSG3dRenderObj; struct NNSG3dRS { u8* c; NNSG3dRenderObj* pRenderObj; u32 flag; }; struct NNSG3dResTex; struct NNSG3dJntAnmResult { u32 flag; VecFx32 scale, scaleEx0, scaleEx1; MtxFx33 rot; VecFx32 trans; };
struct NNSG3dAnmObj { fx32 frame; void* resAnm; void* funcAnm; NNSG3dAnmObj* next; const NNSG3dResTex* resTex; u8 priority, numMapData; u16 mapData[1]; };
typedef void (*NNSG3dSbcCallBackFunc)(NNSG3dRS*);
struct NNSG3dRenderObj { u32 flag; NNSG3dResMdl* resMdl; NNSG3dAnmObj* anmMat; void* funcBlendMat; NNSG3dAnmObj* anmJnt; void* funcBlendJnt;
    NNSG3dAnmObj* anmVis; void* funcBlendVis; NNSG3dSbcCallBackFunc cbFunc; u8 cbCmd, cbTiming; u16 dummy_; NNSG3dSbcCallBackFunc cbInitFunc;
    void* ptrUser; u8* ptrUserSbc; NNSG3dJntAnmResult* recJntAnm; void* recMatAnm; u32 hintMatAnmExist[2], hintJntAnmExist[2], hintVisAnmExist[2]; };
struct NNSG3dResMatData; struct NNSG3dResNodeInfo; struct NNSG3dResName { char name[16]; };
typedef void* NNSFndHeapHandle; struct NNSFndArchive;
SIZED(FSFile, 0x48); struct FSFileID { void* arc; u32 file_id; }; SIZED(FSOverlayInfo, 0x2C);
SIZED(OSThread, 0xC0); SIZED(OSMutex, 0x18); struct MBGameRegistry { u32 w[10]; }; SIZED(WMBssDesc, 0xC0); SIZED(MBUserInfo, 0x18);
SIZED(MBGameInfo, 0x4C0); typedef u32 MBCommCState; struct NNSSndHandle { void* player; }; SIZED(NNSSndArc, 0x90);
enum MIProcessor { MI_PROCESSOR_ARM9, MI_PROCESSOR_ARM7 }; enum PMBackLightSwitch { PM_BACKLIGHT_OFF, PM_BACKLIGHT_ON };
enum NNSSndCaptureOutputEffectType { NNS_SND_CAPTURE_OUTPUT_EFFECT_NORMAL };
typedef u32 SNDCapture, SNDCommandID, SNDChannelDataShift, SNDWaveFormat, SNDDuty, SNDChannelLoop, SNDCaptureOut, SNDCaptureIn, SNDCaptureFormat, NNSG3dJntAnmResultFlag;
typedef void (*WMCallbackFunc)(void*); typedef u32 WMLinkLevel; SIZED(WMStartParentCallback, 0x24); struct TPData { u16 x, y, touch, validity; };
enum { FX32_SHIFT = 12, FX32_ONE = 4096, SND_TIMER_CLOCK = 1, SND_PITCH_TABLE_SIZE = 768, SND_CHANNEL_TIMER_MAX = 65535, SND_CHANNEL_TIMER_MIN = 16,
    SND_PITCH_TABLE_SHIFT = 16, SND_PITCH_TABLE_BIAS = 65536, SND_DECIBEL_TABLE_SIZE = 128, WM_SIZE_BSSID = 6,
    SND_COMMAND_SETUP_CHANNEL_PSG = 0, SND_COMMAND_SETUP_CHANNEL_NOISE, SND_COMMAND_MASTER_VOLUME, SND_COMMAND_MASTER_PAN, SND_COMMAND_CHANNEL_VOLUME,
    SND_COMMAND_CHANNEL_TIMER, SND_COMMAND_CHANNEL_PAN,
    PAD_BUTTON_A = 1, PAD_BUTTON_B = 2, PAD_BUTTON_SELECT = 4, PAD_BUTTON_START = 8, PAD_KEY_RIGHT = 16, PAD_KEY_LEFT = 32, PAD_KEY_UP = 64,
    PAD_KEY_DOWN = 128, PAD_BUTTON_R = 256, PAD_BUTTON_L = 512, PAD_BUTTON_X = 1024, PAD_BUTTON_Y = 2048, PAD_BUTTON_DEBUG = 8192,
    PAD_PLUS_KEY_MASK = 240, PAD_BUTTON_MASK = 0x2FFF, PAD_ALL_MASK = 0x2FFF, PAD_DETECT_FOLD_MASK = 0x8000,
    NNS_G3D_RENDEROBJ_FLAG_SKIP_SBC_DRAW = 16, NNS_G3D_ANMOBJ_MAPDATA_DISABLED = 512, NNS_G3D_ANMOBJ_MAPDATA_EXIST = 256, NNS_G3D_SBC_NODEDESC = 6,
    NNS_G3D_JNTANM_RESULTFLAG_TRANS_ZERO = 4, NNS_G3D_JNTANM_RESULTFLAG_SCALE_ONE = 1, NNS_G3D_JNTANM_RESULTFLAG_ROT_ZERO = 2,
    GX_OAM_ATTR01_Y_SHIFT = 0, GX_OAM_ATTR01_X_SHIFT = 16, GX_OAM_MODE_BITMAPOBJ = 3, GX_OAM_EFFECT_AFFINE_DOUBLE = 768, GX_OAM_EFFECT_AFFINE = 256,
    GX_OAM_ATTR2_PRIORITY_SHIFT = 10, GX_OAM_ATTR2_CPARAM_SHIFT = 12, GX_OAM_ATTR01_Y_MASK = 255, GX_OAM_ATTR01_X_MASK = 0x1FF0000, GX_OAM_ATTR01_RS_SHIFT = 25,
    GX_OAM_ATTR01_MOSAIC_SHIFT = 12, GX_OAM_ATTR01_MODE_SHIFT = 10, GX_OAM_ATTR01_CM_SHIFT = 13 };
typedef u32 GXOamMode, GXOamEffect, GXOamShape, GXOamColorMode, OSArenaId; struct FSArchive; struct NNSFndList { void* head; void* tail; u16 num, offset; };
typedef void (*OSSwitchThreadCallback)(OSThread*, OSThread*); struct NNSG2dGlyph { void* pWidths; const u8* image; };
void VEC_Add(const VecFx32*, const VecFx32*, VecFx32*); void VEC_Subtract(const VecFx32*, const VecFx32*, VecFx32*); fx32 VEC_DotProduct(const VecFx32*, const VecFx32*);
int OS_VSNPrintf(char*, u32, const char*, va_list); NNSG3dRenderObj* NNS_G3dRSGetRenderObj(NNSG3dRS*);
#define GX_RGB(r, g, b) (GXRgb)((r) | (g) << 5 | (b) << 10)
#define FX64_CONST(x) ((fx64)((x) * 4096))
#define MATH_CLAMP(x, a, b) ((x) < (a) ? (a) : (x) > (b) ? (b) : (x))
fx32 FX_Whole(fx32); fx32 FX_Sqrt(fx32); int FX_SinIdx(int); int FX_CosIdx(int); fx32 FX_Inv(fx32); fx64c FX_DivFx64c(fx32, fx32); fx32 FX_Div(fx32, fx32);
fx32 VEC_Mag(const VecFx32*); void SND_StopTimer(u32, u32, u32, u32); void SND_StartTimer(u32, u32, u32, u32); u16 SND_CalcChannelVolume(int);
typedef void (*SNDAlarmHandler)(void*); typedef void* NNSSndHeapHandle; struct NNSG3dResDict;
void SND_SetupAlarm(int, u32, u32, SNDAlarmHandler, void*); void SND_SetupCapture(SNDCapture, SNDCaptureFormat, void*, u32, int, SNDCaptureIn, SNDCaptureOut);
void SND_SetupChannelPcm(int, SNDWaveFormat, const void*, SNDChannelLoop, int, int, int, SNDChannelDataShift, int, int);
enum NNSG3dSbcCallBackTiming { NNS_G3D_SBC_CALLBACK_TIMING_A = 1, NNS_G3D_SBC_CALLBACK_TIMING_B, NNS_G3D_SBC_CALLBACK_TIMING_C };
struct NNSG3dMatAnmResult; struct NNSG3dVisAnmResult; struct NNSG3dResMat; typedef void* OSMessage; SIZED(OSMessageQueue, 0x20); typedef u32 CARDBackupType;
extern "C" {
NNSG3dMatAnmResult* NNS_G3dRSGetMatAnmResult(NNSG3dRS*); NNSG3dJntAnmResult* NNS_G3dRSGetJntAnmResult(NNSG3dRS*); NNSG3dVisAnmResult* NNS_G3dRSGetVisAnmResult(NNSG3dRS*);
void NNS_G3dRenderObjSetFlag(NNSG3dRenderObj*, u32); void NNS_G3dRenderObjResetFlag(NNSG3dRenderObj*, u32); void NNS_G3dRenderObjSetUserPtr(NNSG3dRenderObj*, void*);
void NNS_G3dAnmObjSetFrame(NNSG3dAnmObj*, fx32); void MTX_Concat43(const MtxFx43*, const MtxFx43*, MtxFx43*);
}
