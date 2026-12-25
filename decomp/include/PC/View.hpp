#pragma once

// The one wide screen that the PC build draws for. The game's code uses these in #ifdef NSMB_PC.
#include "Math/Vec.hpp"
#include "Nitro/G3d.hpp"
#include "PC/Port.hpp"
#include "PC/Values.hpp"

inline s32 PC_value(u32 index) { return PC_shared.values[index]; }
inline fx32 PC_viewWidth() { return PC_value(PC_VIEW_WIDTH); }
fx32 PC_playerViewWidth(s32 playerID);      // in a match, both have to know the other's (pc/game/Link.cpp)

// How much more than the DS's screen a player's view shows on each side, in whole pixels: the DS's screen is its middle.
inline fx32 PC_viewSide(s32 playerID) { return (PC_playerViewWidth(playerID) - FX32(256)) >> 1 & ~(FX32(1) - 1); }

// Where a counter goes that the DS's screen has at x.
inline s32 PC_hudX(s32 x)
{
    s32 extra = PC_value(PC_HUD_EXTRA);
    return x > 160 ? x + extra : x >= 96 ? x + extra / 2 : x;
}

extern "C" {
extern u32 PC_owner;
extern u32 PC_picture;                  // how many the owner has drawn with sprites
extern bool PC_tagHeld;                 // a part of something is drawn that has its tag already
extern u32 PC_hudDrawn;                 // a bit for each PCHudPiece since the sprites were loaded

void PC_setOwner(u32 owner);
void PC_tag3D(u32 owner, u32 part);     // the polygons that come now are this part of it
void PC_tagDirect3D();                  // before an object sends polygons on its own

// The program may have other models to draw in place of the DS's (pc/render/models.h). While one of those is drawn, it is told
// which it is and where each joint is.
extern u32 PC_modelVariant;             // which of its colors the next one that is drawn has
// The same for Mario and Luigi (pc/game/Watch.cpp): 1 with the Fire Flower, 3 in one color (the Starman). In a pipe also PC_LOOK_PIPE,
// what is hidden (PCPipeSide) from bit 24 on, and from bit 4 on (16 bits, with a sign) how far from the player that begins, in
// sixteenths of a pixel to the right or up: the pipe's mouth, for a model that is wider than Mario.
#define PC_LOOK_PIPE 0x80000000
enum PCPipeSide { PC_PIPE_BELOW = 1, PC_PIPE_RIGHT, PC_PIPE_ABOVE, PC_PIPE_LEFT };
u32 PC_playerLook(const NNSG3dResMdl* model);
void PC_beginModel(const NNSG3dRenderObj* object);
void PC_sendJoint(u32 node);
void PC_endModel();
// And it may have models for what the DS has flat pictures of. time: how much of the motion is over, up to FX32(1).
bool PC_hasModel(u32 model);            // PCModel
void PC_drawModel(u32 model, const MtxFx43& matrix, const VecFx32* scale, u32 motion, fx32 time);

struct PCPicture {                      // where a picture is that one of them replaces
    Vec3 place;
    Vec3 scale;
    fx32 pivotY;                        // how far above its place what it turns around is
    s16 angle;
    s16 turn;                           // which way the model faces: as an entity's rotation.y
    s16 tilt;                           // up or down
};
void PC_drawInstead(const PCPicture& picture, u32 model, u32 motion, fx32 time);
static inline s32 PC_clamp(s32 value, s32 least, s32 most) { return value < least ? least : value > most ? most : value; }
s16 PC_turnBetween(s16 from, s16 to, s32 step, s32 steps);
}

// What is drawn while this exists is a piece of a level's HUD.
class PCHud {
public:
    explicit PCHud(u32 piece) : owner(PC_owner), picture(PC_picture)
    {
        PC_setOwner(PC_OWNER_HUD | piece);
        PC_hudDrawn |= 1 << piece;
    }
    ~PCHud()
    {
        PC_owner = owner;
        PC_picture = picture;
    }

private:
    u32 owner;
    u32 picture;
};

extern "C" fx32 PC_mapCameraMargin(const Vec3* eye, const Vec3* target, fx32 halfFov);

// StageLayout::modelTileMap holds 32 columns, those around the DS's screen: a wide view shows more to one side where the level
// ends on the other. So for each place in it, the tile of the level that is there (0: none); updateModelTiles gets what it needs.
extern u32 PC_modelTilePlaces[0x400];
inline u32 PC_tilePlace(u32 x, u32 y) { return 0x80000000 | (x & 0xFFF0) << 12 | (y & 0xFFF0) >> 4; }

// The map has something to save without asking (PC_AUTOSAVE): it does once the player stands, when all that a level opened is
// open.
extern bool PC_saveDue;
void PC_autosave();
