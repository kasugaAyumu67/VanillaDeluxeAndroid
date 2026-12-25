#pragma once

#include "Math/Vec.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/Model.hpp"

namespace Minigame {

// ov127: the Toad in the background of the casino. He walks along one of four paths after the other, stops now and then and
// looks at the player.
class CasinoToad {
public:
    typedef void (CasinoToad::*StateFunction)();

    struct Path {
        s32 pointCount;
        const VecFx32* points;
    };

    class Shadow : public ShapeModel {
    public:
        virtual ~Shadow();
    };

    ModelFile modelFile;
    ModelFile shadowFile;
    DataFile waitFile;                  // animations
    DataFile walkFile;
    BlendModelAnm model;
    Shadow shadow;
    const Path* path;
    StateFunction updateFunction;
    Vec3 scale;
    Vec3 position;
    Vec3 direction;                     // from the next point to him, length 1
    s32 point;                          // of the path, where he goes to
    s32 pathID;
    Vec3s rotation;
    s16 targetAngle;
    s16 headAngle;                      // to the side
    s16 timer;
    s32 looksAtPlayer;

    CasinoToad();
    ~CasinoToad();

    void create();
    void update();
    void draw();
    void drawShadow();
    void updateMatrix();
    void turnHead(NNSG3dRS* rs);

    void startPath();                   // the next one
    void walkOn();
    void startWaiting();
    // States.
    void updateWalk();
    void updateWait();

    static void onNodeDrawn(NNSG3dRS* rs);

    bool isInState(StateFunction function) const { return updateFunction == function; }
};
CHECK_SIZEOF(CasinoToad, 0x154);

}
