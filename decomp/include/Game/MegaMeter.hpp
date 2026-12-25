#pragma once

#include "Entity/Object.hpp"
#include "Entity/Process.hpp"
#include "Math/Vec.hpp"
#include "Nitro/Gx.hpp"

// How much mega Mario has destroyed: object 0xA0. Each of the five parts that is full becomes a 1-Up in the end. The
// stage's scene makes it.
class MegaMeter : public Object {
public:
    struct Position {               // pixels
        s16 x;
        s16 y;

        Position() {}
        ~Position() {}
    };

    enum State {
        STATE_HIDDEN,
        STATE_COMES,                // down from above the picture
        STATE_COUNTS,
        STATE_LEAVES,
        STATE_GIVES                 // blinks while its 1-Ups come out
    };
    struct StateFunctions {
        bool (MegaMeter::*begin)(); // false: it doesn't change to the state
        void (MegaMeter::*update)();
    };

    enum GiveStep { GIVE_WAITS, GIVE_DROPS, GIVE_NOTHING };
    typedef void (MegaMeter::*StepFunction)();
    typedef void (MegaMeter::*DropFunction)(const Vec3& position, s32 part);

    enum {
        PART_COUNT = 5,
        PART_SCORE = 200,
        FILL_COUNT = 20,            // pictures of a part that isn't full yet
        NO_PART = -1
    };

    Position framePosition;
    Position fillPosition;
    Position partPositions[PART_COUNT];
    s16 offsetY;                    // less than 0 while it is above its place
    s16 fullOffsetY;                // offsetY for the full parts
    bool visible;
    u16 fullParts;                  // a bit for each that has not become a 1-Up
    s16 timer;                      // frames
    s16 score;                      // follows the player's
    s16 drawnScore;
    u8 unk86;
    u8 unk87;
    s8 droppedPart;                 // the 1-Up is there, the part goes in the next frame
    void (MegaMeter::*updateFunction)();
    StepFunction giveFunction;
    DropFunction dropFunction;

    MegaMeter();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~MegaMeter();

    void dropParts();               // one after the other
    void throwOneUp(const Vec3& position, s32 part);
    void dropOneUp(const Vec3& position, s32 part);
    void getThrowVelocity(Vec3& velocity, const Vec3& position, s32 part);
    void waitToDrop();

    void updateGiving();
    bool beginGiving();
    void updateLeaving();
    void updateCounting();
    void updateComing();
    bool beginComing();
    void updateHidden();
    bool beginHidden();

    void setGiveStep(s32 step);     // GiveStep
    void setState(s32 state);       // State
    bool findFullParts();           // false: there is none
    void updateFill();
    void clearFill();

    static Object* construct();

    static MegaMeter* instance;
    static StepFunction giveFunctions[2];
    static StateFunctions states[5];
    static GXOamAttr* fillPicture;                          // a sprite for each part; they get the pictures below
    static GXOamAttr* framePicture;
    static GXOamAttr* fullPartPicture;
    static GXOamAttr* fillPictures[FILL_COUNT + 1];         // the last one is full
    static const ObjectProfile profile;
};
CHECK_SIZEOF(MegaMeter, 0xA4);

// The pictures, a tile more or less of each. fullPart is the 1-Up's (ov011, ItemPictures.cpp).
namespace MegaMeterPictures {
extern GXOamAttr fill[];
extern GXOamAttr frame[];
extern GXOamAttr fullPart[];
extern GXOamAttr full[];
extern GXOamAttr fill0[];
extern GXOamAttr fill1[];
extern GXOamAttr fill2[];
extern GXOamAttr fill3[];
extern GXOamAttr fill4[];
extern GXOamAttr fill5[];
extern GXOamAttr fill6[];
extern GXOamAttr fill7[];
extern GXOamAttr fill8[];
extern GXOamAttr fill9[];
extern GXOamAttr fill10[];
extern GXOamAttr fill11[];
extern GXOamAttr fill12[];
extern GXOamAttr fill13[];
extern GXOamAttr fill14[];
extern GXOamAttr fill15[];
extern GXOamAttr fill16[];
extern GXOamAttr fill17[];
extern GXOamAttr fill18[];
extern GXOamAttr fill19[];
}
