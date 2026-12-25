#pragma once

#include "Entity/Process.hpp"
#include "Game/StageController.hpp"
#include "Graphics/OAM.hpp"
#include "Math/SpringFunction.hpp"

#define OBJECT_STAGE_FX 0x12

// The messages in the middle of the screen when a stage starts or ends.
class StageFX : public StageController {
public:
    enum Type {
        START,
        CLEAR,
        LOSE,
        TIMES_UP,
        VS_TIMES_UP,
        VS_CLEAR,
        VS_LOSE,
        TYPE_COUNT
    };

    typedef void (StageFX::*StateFunction)();

    enum { SCALE_COUNT = 11, PALETTE_COUNT = 12 };

    u32 type;                       // Type
    u32 initialType;
    u32 step;
    u32 scalePaletteCounter;
    u32 waitTimer;
    u32 unk138;
    u32 character;                  // Character
    fx32 targetY;                   // of LOSE; pixels of VS_TIMES_UP
    GXOamAttr* oamData;
    SpringFunction loseSpring;
    u8 palette;
    bool renderLives;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~StageFX();

    void initStart();
    void renderStart();
    void updateStart();             // no message: lets the stage begin
    void initClear();
    void renderClear();
    void updateClear();
    void initLose();
    void renderLose();
    void updateLose();
    void initTimesUp();
    void renderTimesUp();
    void updateTimesUp();
    void initVsTimesUp();
    void renderVsTimesUp();
    void updateVsTimesUp();
    void initVsClear();
    void initVsLose();
    void updateVsClear();
    void updateVsLose();

    bool updateScalePalette(fx32* scales, u8* palettes);    // the next ones; true at the end. palettes may be NULL
    void renderLostLives();         // how often each player was beaten

    static u32 getSettings(Type type, u8 character, u8 unk);
    static Object* construct();

    // By character.
    static GXOamAttr* vsLoseOAMDatas[2];
    static u32 vsLoseFileIDs[2];
    static u32 stageClearFileIDs[2];
    static u8* stageClearPalettes[2];
    static u32 vsWinFileIDs[2];
    static GXOamAttr* vsWinOAMDatas[2];
    static GXOamAttr* stageClearOAMDatas[2];

    static u8 stageClearLuigiPalettes[PALETTE_COUNT];
    static u8 stageClearMarioPalettes[PALETTE_COUNT];
    static fx32 timesUpScales[SCALE_COUNT];
    static fx32 stageClearScales[SCALE_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(StageFX, 0x16C);

// The pictures. clear and timeUp are in ov054, the others in ov052.
namespace MessagePictures {

extern GXOamAttr clear[];
extern GXOamAttr timeUp[];

extern GXOamAttr battleWin[];
extern GXOamAttr battleLose[];
extern GXOamAttr* marioHead;
extern GXOamAttr* luigiHead;
extern GXOamAttr* times;
extern GXOamAttr marioName[];
extern GXOamAttr luigiName[];
extern GXOamAttr* digits[10];

}
