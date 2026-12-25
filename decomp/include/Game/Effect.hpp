#pragma once

#include "Graphics/OAM.hpp"
#include "Math/Vec.hpp"

// Small things that fly off or rise without being actors: the numbers of points and coins, pieces of bricks.
namespace Effects {

enum EffectID {
    EFFECT_POINTS = 0,              // 100, 200, 400, 800, 1000, 2000, 4000, 8000
    EFFECT_ONE_UP = 8,
    EFFECT_POINTS_10 = 9,
    EFFECT_GLITTER = 0xA,           // five kinds
    EFFECT_DISPLAY_STAR = 0xF,      // versus: rises, then flies to its place among the player's
    EFFECT_FALLING_STAR = 0x10,     // keeps its place on the screen
    EFFECT_DROPPED_STAR = 0x11,     // away from the closest player
    EFFECT_FIREBALL_TRAIL = 0x12,   // type: OAM::Flags
    EFFECT_SHINE = 0x13,
    EFFECT_STAR = 0x14,
    EFFECT_PIPE_SHARDS = 0x15,      // settingB: 1 for the other way; type: color, 0x100 for small ones
    EFFECT_BLOCK_PIECES = 0x16,     // type: the way the block was hit, and which pieces << 8
    EFFECT_VOLCANO_DEBRIS = 0x17,   // type: 1 for the big one
    EFFECT_RED_COINS = 0x18,        // type: the number of red coins found so far, from 0
    EFFECT_COUNT
};

bool spawn(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type);
bool spawn(s8 id, const Vec3& position, s8 playerID);
void destroy(s8 slot);
bool init();
void update();
void render();

extern s16 activeBricks;            // how many EFFECT_BLOCK_PIECES there are

}

class ChildEffect {                 // one of an effect's parts
public:
    u8 palette;                     // or OAM::Flags
    u8 frame;
    Vec3 position;
    Vec3 velocity;

    ChildEffect();
    ~ChildEffect();
};
CHECK_SIZEOF(ChildEffect, 0x24);

class Effect {
public:
    typedef void (Effect::*StateFunction)();

    enum { CHILD_COUNT = 4 };

    enum { SLOW_PIECES = 0x10 };    // type of EFFECT_BLOCK_PIECES

    StateFunction renderFunction;
    StateFunction updateFunction;
    OAM::Anim anim;
    Vec3 position;
    Vec3 velocity;
    Vec3 targetVelocity;
    Vec3 scale;
    Vec3s rotation;
    fx32 gravity;
    u32 settingA;                   // nothing looks at it
    fx32 relativeX;                 // on the screen, y downwards
    fx32 relativeY;
    u32 unk88[2];
    s32 ticker;                     // pieces of bricks: how many
    u32 palette;
    u32 unk98[2];
    s16 data[4];                    // for each kind something else
    s16 settingB;
    s8 slot;
    bool active;
    s8 id;                          // Effects::EffectID
    s8 updateStep;
    u8 life;
    s8 playerID;
    u32 type;
    ChildEffect pipeChildren[CHILD_COUNT];
    ChildEffect brickMeteorChildren[CHILD_COUNT];

    Effect();
    virtual ~Effect();
    void create(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type);
    void switchUpdate(StateFunction function);
    void disable();
    void render();
    void update();
    void applyVelocity();
    void applyVelocity(const Vec3& velocity);
    void applyGravity();            // down to the target velocity

    void initPoints();
    void renderPoints();
    void updatePoints();
    void initRedNumber();
    void renderRedNumber();
    void updateRedNumber();
    void initGlitter();
    void renderGlitter();
    void updateGlitter();
    void initCard();                // the three stars
    void renderCard();
    void updateDisplayStar();
    void updateStarCollect();
    void updateFallingStar();
    void updateDroppedStar();
    void initFireballTrail();
    void renderFireballTrail();
    void updateFireballTrail();
    void initShine();
    void renderShine();
    void updateShine();
    void initStar();
    void renderStar();
    void initPipeShards();
    void renderPipeShards();
    void updatePipeShards();
    void initBricks();
    void renderBricks();
    void updateBricks();
    static void incrementBrickCounter();
    static void decrementBrickCounter();
    void initVolcanoDebris();
    void renderVolcanoDebris();
    void updateVolcanoDebris();

    struct BrickPiece {
        struct Speed {
            fx32 x;
            fx32 y;
        };
        fx32 x;                     // from the block's middle
        fx32 y;
        Speed speeds[4];            // by the way the block was hit
    };

    enum { GLITTER_COUNT = 5, GLITTER_FRAMES_MAX = 8 };

    static const u8 glitterDurations[GLITTER_COUNT];        // of a frame
    static const u8 glitterFrameCounts[GLITTER_COUNT];
    static const fx32 droppedStarVelocitiesX[2];            // by direction
    static const u16 redNumberPalettes[4];
    static const fx32 pipeShardVelocitiesX[CHILD_COUNT];
    static const fx32 volcanoDebrisVelocitiesX[CHILD_COUNT];
    static const fx32 starPlaces[8];                        // on the screen
    static const fx32 volcanoDebrisOffsets[2][CHILD_COUNT]; // x, y
    static const u8 glitterFrames[GLITTER_COUNT * GLITTER_FRAMES_MAX];
    static const fx32 pipeShardVelocitiesY[3][CHILD_COUNT];
    static const BrickPiece brickPieces1[CHILD_COUNT];
    static const BrickPiece brickPieces2[CHILD_COUNT];
    static const BrickPiece bigBrickPieces1[CHILD_COUNT];
    static const BrickPiece bigBrickPieces2[CHILD_COUNT];
    static const BrickPiece* const brickPieces[4];          // the big ones are a mega player's

public:
    static GXOamAttr* const pipeShardPictures[2];
    static GXOamAttr* const starPictures[5];
    static GXOamAttr* const shinePictures[6];
    static GXOamAttr* const redNumberPictures[8];
    static GXOamAttr* const glitterPictures[];
    static GXOamAttr* const brickPictures[8][4];            // by color
    static GXOamAttr cardPicture[];
    static GXOamAttr* const debrisPictures[8];
    static const OAM::Anim::FrameEntry volcanoDebrisPictures[2];
    static GXOamAttr* const pointsPictures[];               // by id
};
CHECK_SIZEOF(Effect, 0x1D4);

inline bool isSet(const Effect::StateFunction& function) { return *(const u32*)&function != 0; }

// All of them, in the stage's scene.
class EffectHandler {
public:
    enum { EFFECT_COUNT = 32 };

    Effect effects[EFFECT_COUNT];
    s8 slots[EFFECT_COUNT];         // the active ones, oldest first
    s8 effectCount;

    EffectHandler();
    virtual ~EffectHandler();
    bool init();
    bool spawn(s8 id, const Vec3& position, u32 settingA, s16 settingB, s8 playerID, u32 type);
    void destroy(s8 slot);
    void update();
    void render();
};
CHECK_SIZEOF(EffectHandler, 0x3AA8);

namespace Effects {

extern EffectHandler* effectHandler;

}
