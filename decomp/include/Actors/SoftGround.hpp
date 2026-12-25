#pragma once

#include "Entity/Process.hpp"
#include "Game/StageEntity.hpp"
#include "Math/Vec.hpp"
#include "Physics/Collider.hpp"

class SoftGround;

// Its picture: one color that gets darker to the bottom, below a curve.
class SoftGroundPicture {
public:
    fx16 bottom;                            // in 64 pixels, as the points that are drawn

    // curve: room for the points between the points, CURVE_POINTS for each.
    void render(const Vec3& position, const Vec2* points, const Vec2* pointsEnd, Vec2* curve);
    void setBottom(fx32 bottom);
};
CHECK_SIZEOF(SoftGroundPicture, 2);

// A hole that a player's ground pound makes: gets deeper until it is as deep as it should be.
class SoftGroundHole {
public:
    typedef void (SoftGroundHole::*StateFunction)();

    StateFunction updateFunction;
    Vec2 place;                             // its middle and how deep it is, from the ground's position
    fx32 targetY;
    fx32 groundY;                           // nobody reads it
    u8 playerID;
    u8 isWide;                              // a mega player's

    bool getPlace(Vec2& place) const;       // false: it isn't getting deeper
    void start(const Vec2& place, u32 playerID, fx32 lowest);
    void init(fx32 groundY);
    void update() { (this->*updateFunction)(); }
    void digState();
    void idleState();
};
CHECK_SIZEOF(SoftGroundHole, 0x20);

// A piece of the ground to stand on.
class SoftGroundColumn : public Collider {
public:
    s16 riseSpeed;
    u8 waitTime;                            // it rises slowly for so long

    void setRect(Vec2 origin, Vec2 end) { initRect(origin, end, NULL); }
};
CHECK_SIZEOF(SoftGroundColumn, 0x70);

// Ground that a ground pound makes a hole in, object 0xC7. The hole fills again after a while.
class SoftGround : public StageEntity {
public:
    enum Setting {
        SETTING_WIDTH = 0xF,                // in tiles, less one
        SETTING_HEIGHT = 0xF0,
        SETTING_HEIGHT_SHIFT = 4
    };

    enum {
        COLUMN_MAX = 16,
        POINT_MAX = 2 * COLUMN_MAX + 2,     // two for each column, and one more at each end
        CURVE_POINTS = 4,
        PLAYER_COUNT = 2
    };

    SoftGroundPicture picture;
    SoftGroundColumn columns[COLUMN_MAX];
    SoftGroundHole holes[PLAYER_COUNT];
    Vec2 points[POINT_MAX];                 // of the surface
    Vec2 curve[2 * COLUMN_MAX * CURVE_POINTS + 1];
    Vec2* pointsEnd;
    SoftGroundColumn* columnsEnd;
    u32 unk12E4;
    fx32 lowest;                            // that a hole can get to
    u8 columnCount;

    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onRender();
    virtual ~SoftGround() {}
    virtual bool updateMain();

    void setPoints();
    void applyHoles();
    void updateHoles();
    void initHoles();
    void initPoints();
    void updatePlayers();
    void riseColumns();
    void unlinkColumns();
    void updateColumns();
    void initColumns(fx32 bottom);

    static Object* construct();

    static const ActorProfile profile;
};
CHECK_SIZEOF(SoftGround, 0x12F0);
