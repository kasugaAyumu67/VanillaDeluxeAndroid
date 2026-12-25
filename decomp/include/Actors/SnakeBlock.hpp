#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Physics/Collider.hpp"
#include "Physics/Platform.hpp"

class SnakeBlock;

// The first or the last block of the snake: only these two move, those between them are tiles that come and go.
class SnakeBlockEnd {
public:
    Vec3 position;
    Vec3 lastPosition;
    Vec2 lastTile;                          // where it was when it filled a tile
    s32 firstStep;                          // where its way begins and ends, for SnakeBlock::turnBack()
    s32 lastStep;
    u16 step;                               // of SnakeBlock::steps: the way it goes now
    Collider collider;
    SnakeBlock* owner;

    SnakeBlockEnd();
    ~SnakeBlockEnd();

    void init(SnakeBlock* owner, const Vec3& position, u16 step, const s32& firstStep, const s32& lastStep);
    void render();
    void move();
    void advanceStep();
    void linkCollider();
    void updateCollider();
    void unlinkCollider();

    static const ColliderInfo colliderInfo;

private:
    void setOwner(SnakeBlock* snake)
    {
        if (owner == NULL)
            owner = snake;
    }
};
CHECK_SIZEOF(SnakeBlockEnd, 0xA8);

// A block of a snake that falls down.
class SnakeBlockPiece {
public:
    u8 active;                              // bool
    Vec2 position;
    Vec2 lastPosition;
    Vec2 velocity;                          // y downward
    s16 timer;                              // until it is gone
    Collider collider;                      // while it hasn't begun to fall
    RotatingPlatform platform;              // and then
    SnakeBlock* owner;

    SnakeBlockPiece();
    ~SnakeBlockPiece();

    void render();
    void linkCollider();
    void updateCollider();
    void unlinkCollider();
    void linkPlatform();
    void updatePlatform();
    void unlinkPlatform();

    static const ColliderInfo colliderInfo;

    void init(SnakeBlock* snake, fx32 x, fx32 y);
    bool isActive() const { return active == true; }
    bool isOver() const { return timer < 0; }
    void fall()
    {
        velocity.y += FX32(0.1875);
        if (velocity.y > FX32(4))
            velocity.y = FX32(4);
        moveBy(velocity.x, -velocity.y);
        timer--;
    }
    void moveBy(fx32 x, fx32 y)
    {
        position.x += x;
        position.y += y;
    }
    void keepPosition()
    {
        lastPosition.x = position.x;
        lastPosition.y = position.y;
    }

private:
    void setOwner(SnakeBlock* snake)
    {
        if (owner == NULL)
            owner = snake;
    }
};
CHECK_SIZEOF(SnakeBlockPiece, 0x10C);

// A row of blocks that creeps along a path of the area once a player stands on it. Object 0xD6.
class SnakeBlock : public StageEntity {
public:
    typedef bool (SnakeBlock::*StateFunction)(s32 arg);
    typedef void (SnakeBlock::*EndFunction)();
    typedef void (SnakeBlock::*RenderFunction)();

    enum Setting {
        SETTING_PATH_SHIFT = 4,             // which path, 4 bits
        SETTING_LENGTH_SHIFT = 12,          // of the blocks between the two ends, less one; 4 bits
        SETTING_NODE_SHIFT = 16,            // where on the path it begins, 8 bits
        SETTING_SPEED_SHIFT = 24,           // 1 bit
        SETTING_END_SHIFT = 28              // what it does at the end of the path: EndAction
    };

    enum EndAction {
        END_STAYS,
        END_FALLS_IN_ROW,
        END_TURNS_BACK,
        END_FALLS,
        END_FALLS_FROM_START,
        END_ACTION_COUNT
    };

    enum Step {                             // a tile further
        STEP_NONE,                          // the path is over
        STEP_UP,
        STEP_DOWN,
        STEP_LEFT,
        STEP_RIGHT,
        STEP_COUNT
    };

    enum FallMode {
        FALLS_AT_ONCE,
        FALLS_BEHIND_HEAD,                  // the others creep on until it is their turn
        FALLS_ONE_BY_ONE
    };

    enum { END_COUNT = 2 };

    u8 backward;                            // which of the ends is the head
    u8 length;                              // of the blocks between the ends
    u8 blockCount;                          // nothing reads these two
    u8 unk3F6;
    Vec2* tiles;                            // where the blocks are, from the head on; the last one is where they have left
    s16 timer;
    u8 unk3FE;
    s8* steps;                              // Step: the whole path, between two STEP_NONE
    s32 stepCount;
    s8 solid;                               // bool: its tiles are there
    s8 fallMode;                            // FallMode
    s8 fallingPieces;                       // how many fall already, less one
    s8 fallTimer;
    EndFunction endFunction;
    u32 unk414;
    fx32 speed;
    RotatingPlatform platform;              // over all of it until it moves
    StateFunction updateFunction;
    s8 updateStep;                          // -1: the state ends
    RenderFunction renderFunction;
    SnakeBlockEnd ends[END_COUNT];
    SnakeBlockPiece* pieces;                // when it falls

    SnakeBlock();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~SnakeBlock();
    virtual bool updateMain();
    virtual bool skipRender();
    virtual void onStomped();

    void renderPieces();
    void renderFalling();
    void renderCreeping();

    void createSteps();
    void removeTiles();
    void placeTiles();
    void moveTiles();                       // by one: the head has a new one
    void createTiles();
    void createEnds();
    void initEndFunction();
    void initSpeed();
    void createPieces();

    bool updateState(s32 arg);
    void switchState(StateFunction function, s32 arg);
    bool fallInRowState(s32 arg);
    bool fallBehindHeadState(s32 arg);
    bool fallState(s32 arg);
    bool shakeState(s32 arg);
    bool waitState(s32 arg);
    bool creepState(s32 arg);

    // What endFunction can be.
    void beginFallInRow();
    void turnBack();
    void beginFall();
    void stay();

    bool isPlayerOnIt() const;
    void linkPlatform();
    bool isAtEnd() const;

    // Of the blocks at the ends.
    static void sideCallback(StageActor& self, StageActor& other);
    static void topCallback(StageActor& self, StageActor& other);

    static void drawBlock(const Vec3& position);
    static void drawBlock(const Vec2& position);

    static bool loadResources();
    static Object* construct();

    static const fx32 speeds[2];
    static const s32 stepsX[STEP_COUNT];    // in tiles
    static const s32 stepsY[STEP_COUNT];
    static const ActorProfile profile;

    static s8 count;                        // of those that are there

private:
    SnakeBlockEnd& getHead() { return ends[backward]; }
};
CHECK_SIZEOF(SnakeBlock, 0x5F4);

inline bool isSet(const SnakeBlock::StateFunction& function) { return *(const u32*)&function != 0; }
