#pragma once

#include "Entity/Process.hpp"
#include "Entity/Scene.hpp"
#include "Nitro/Gx.hpp"
#include "Nitro/Os.hpp"

class BNCL;

// Which stage it is and how many lives are left, before each stage of a normal game. Meanwhile the stage's files are
// loaded.
class StageIntroScene : public Scene {
public:
    typedef OSTick Time __attribute__((aligned(4)));

    Time startTime;
    BNCL* layout;

    StageIntroScene();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual ~StageIntroScene();

    static void loadStage(void* scene);     // the task

    static Object* construct();
    static const ObjectProfile profile;

    static u16 backdropColorSub;            // both black
    static u16 backdropColor;
    static GXOamAttr* digitPictures[10];
    static GXOamAttr* nodePictures[24];     // as StageHUD's: numbers, or by StageHUD::Node
    static GXOamAttr worldPicture[];        // the word and the dash
    static GXOamAttr marioLivesPicture[];   // the first two sprites are the digits
    static GXOamAttr luigiLivesPicture[];
};
CHECK_SIZEOF(StageIntroScene, 0x70);

namespace StageIntroPictures {

extern GXOamAttr zero[];                    // these are small ones, of the lives
extern GXOamAttr one[];
extern GXOamAttr two[];
extern GXOamAttr three[];
extern GXOamAttr four[];
extern GXOamAttr five[];
extern GXOamAttr six[];
extern GXOamAttr seven[];
extern GXOamAttr eight[];
extern GXOamAttr nine[];
extern GXOamAttr nodeOne[];
extern GXOamAttr nodeTwo[];
extern GXOamAttr nodeThree[];
extern GXOamAttr nodeFour[];
extern GXOamAttr nodeFive[];
extern GXOamAttr nodeSix[];
extern GXOamAttr nodeSeven[];
extern GXOamAttr nodeEight[];
extern GXOamAttr letterA[];
extern GXOamAttr letterB[];
extern GXOamAttr letterC[];
extern GXOamAttr ghostHouse[];
extern GXOamAttr tower[];
extern GXOamAttr fortress[];
extern GXOamAttr warpCannon[];
extern GXOamAttr tower2[];
extern GXOamAttr castle[];
extern GXOamAttr unknownNode[];

extern GXOamAttr* all[32];                  // as the file has them

}
