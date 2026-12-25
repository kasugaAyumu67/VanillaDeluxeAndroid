#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Graphics/PipeRenderer.hpp"
#include "Physics/Collider.hpp"

// A piece of a pipe that Mega Mario broke off or pushes: object 0xD3, made by Pipe::spawnPiece().
class PipePiece : public StageEntity {
public:
    typedef bool (PipePiece::*StateFunction)(s32 unused);

    enum { ENDS_COUNT = 25 };                   // of Pipe::Piece without the mini ones

    PipeRenderer pipe;
    Collider collider;
    Vec3 start;                                 // the corner of its first tile
    Vec3 middle;                                // where it was before it moved
    fx32 shake;
    s32 pushedTiles;                            // the next one; its middle moves half as far, the other end stays
    StateFunction updateFunction;
    s16 step;                                   // -1: the state ends
    s32 length;                                 // in tiles
    s32 pushLength;                             // how many of them are pushed away
    s32 color;                                  // Pipe::Color
    s32 piece;                                  // Pipe::Piece
    s32 direction;                              // Pipe::Direction
    s32 playerID;
    s32 miniFlag;                               // of EFFECT_PIPE_SHARDS
    fx32 moved;
    s32 timer;
    Vec3 slowdown;                              // of its flight; y is taken off
    u32 unk6B4;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~PipePiece();
    virtual bool updateMain();
    virtual void onStageBeaten(Player& player);

    bool switchState(StateFunction function, s32 unused);
    bool pushedState(s32 unused);               // slides, then its tiles come back where it is
    bool shakingState(s32 unused);              // loose, comes back where it was
    bool flyingState(s32 unused);

    static void topCallback(StageActor& self, StageActor& other);
    static void bottomCallback(StageActor& self, StageActor& other);
    static void sideCallback(StageActor& self, StageActor& other);

    static Object* construct();

    static const AcConfig acConfig;
    static const u16 firstEnds[ENDS_COUNT];     // PipeRenderer::EndType of the top or left
    static const u16 lastEnds[ENDS_COUNT];
    static const ActorProfile profile;
};
CHECK_SIZEOF(PipePiece, 0x6B8);

inline bool isSet(const PipePiece::StateFunction& function) { return *(const u32*)&function != 0; }
