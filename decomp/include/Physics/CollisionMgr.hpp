#pragma once

#include "Entity/Actor.hpp"
#include "Game/Game.hpp"
#include "Physics/Collider.hpp"

class ActiveCollider;
class PlatformMgr;
class Player;
class StageActor;

// | & and ~ for an enum of bits.
#define ENUM_BIT_OPERATORS(T)                                           \
    inline T operator|(T a, T b) { return (T)((u32)a | (u32)b); }       \
    inline T operator&(T a, T b) { return (T)((u32)a & (u32)b); }       \
    inline T operator~(T a) { return (T)~(u32)a; }                      \
    inline T& operator|=(T& a, T b) { return a = a | b; }               \
    inline T& operator&=(T& a, T b) { return a = a & b; }

// What a tile is. Its low byte says more: which slope, what is in a block, which pipe or door, where spikes point.
enum TileType {
    TILE_EMPTY = 0,

    // Dotted lines where coins appear: the whole number, without any bit.
    TILE_COIN_OUTLINE_FIRST = 0x28,
    TILE_COIN_OUTLINE_LAST = 0x2A,

    TILE_ID = 0xFF,
    TILE_EMPTY_BRICK = 0x100,           // a brick that needs SENSOR_BREAK_EMPTY_BRICKS too
    TILE_DONUT = 0x200,                 // falls when stood on
    TILE_UNK400 = 0x400,                // ground only for sensors with SENSOR_UNK4000

    TILE_CONVEYOR_FAST = 1,

    // Where a TILE_HARMFUL one harms: at one side, or everywhere.
    TILE_SPIKE_DIRECTION = 3,           // DamageTileType
    TILE_HARMFUL_ALL_AROUND = 4,

    // How the surface behaves, not with bits but one of 16.
    TILE_ICE = 0x1000,
    TILE_SNOW = 0x2000,
    TILE_QUICKSAND = 0x3000,
    TILE_CONVEYOR_RIGHT = 0x4000,
    TILE_CONVEYOR_LEFT = 0x5000,
    TILE_ROPE = 0x6000,
    TILE_STAIRS = 0x7000,               // with spikes at their sides
    TILE_SMOOTH = 0x8000,               // slides on it don't get slower
    TILE_LEDGE = 0x9000,
    TILE_POLE = 0xA000,                 // the top of one
    TILE_NO_SLIDING = 0xB000,
    TILE_SLOW = 0xC000,
    TILE_STACKED_SLOPE = 0xD000,        // a slope: when there is another right above, that one counts
    TILE_SAND = 0xE000,
    TILE_SURFACE = 0xF000,

    TILE_SOLID = 0x10000,
    TILE_COIN = 0x20000,
    TILE_QUESTION_BLOCK = 0x40000,
    TILE_BREAKABLE = 0x80000,           // only by who is as strong as Mega Mario
    TILE_BRICK = 0x100000,
    TILE_SLOPE = 0x200000,
    TILE_CEILING_SLOPE = 0x400000,
    TILE_SLOPE_FILLING = 0x800000,      // solid, but no wall for who stands on a slope
    TILE_ENTRANCE = 0x1000000,          // a pipe if it is solid, else a door
    TILE_WATER = 0x2000000,
    TILE_CLIMBABLE = 0x4000000,
    TILE_PARTIAL = 0x8000000,           // only the quarters given by the lowest 4 bits are solid
    TILE_HARMFUL = 0x10000000,          // the lowest bits are a DamageTileType
    TILE_INVISIBLE_BLOCK = 0x20000000,  // only there for who hits it from below
    TILE_SOLID_ON_BOTTOM = 0x40000000,  // a ceiling only
    TILE_SOLID_ON_TOP = 0x80000000,     // ground only

    TILE_ANY_SOLID = TILE_SOLID | TILE_BREAKABLE | TILE_BRICK | TILE_SLOPE_FILLING | TILE_PARTIAL,
    TILE_ANY_GROUND = TILE_ANY_SOLID | TILE_SOLID_ON_TOP,
    TILE_ANY_CEILING = TILE_ANY_SOLID | TILE_SOLID_ON_BOTTOM,
    TILE_ANY_BLOCK = TILE_QUESTION_BLOCK | TILE_BREAKABLE | TILE_BRICK,

    TILE_COIN_ACTOR = TILE_COIN | 2,    // of a collider: its owner gives the coin
    TILE_COIN_BLUE = TILE_COIN | 4,
    TILE_QUESTION_BLOCK_2F = TILE_SOLID | TILE_QUESTION_BLOCK | 0x2F,
    TILE_INVISIBLE_BLOCK_30 = TILE_INVISIBLE_BLOCK | TILE_QUESTION_BLOCK | 0x30,
    TILE_SLOPE_EDGE = TILE_SLOPE | 10,                  // SLOPE_EDGE
    TILE_CEILING_SLOPE_EDGE = TILE_CEILING_SLOPE | 10,
    TILE_BRICK_ONE_UP = TILE_BRICK | 3,
    TILE_BRICK_7 = TILE_BRICK | 7,      // no ground

    TILE_PIPE = TILE_SOLID | TILE_ENTRANCE,
    TILE_PIPE_COLOR = 0xE0,
    TILE_PIPE_TOP_LEFT = TILE_PIPE | 0,
    TILE_PIPE_TOP_RIGHT = TILE_PIPE | 1,
    TILE_PIPE_BOTTOM_LEFT = TILE_PIPE | 2,
    TILE_PIPE_BOTTOM_RIGHT = TILE_PIPE | 3,
    TILE_PIPE_LEFT_TOP = TILE_PIPE | 8,         // the mouth of one that opens to the left
    TILE_PIPE_LEFT_BOTTOM = TILE_PIPE | 9,
    TILE_PIPE_RIGHT_TOP = TILE_PIPE | 10,
    TILE_PIPE_RIGHT_BOTTOM = TILE_PIPE | 11,
    TILE_PIPE_MINI_TOP = TILE_PIPE | 16,        // for Mini Mario
    TILE_PIPE_MINI_BOTTOM = TILE_PIPE | 18,
    TILE_PIPE_MINI_LEFT = TILE_PIPE | 24,
    TILE_PIPE_MINI_RIGHT = TILE_PIPE | 26,
    TILE_DOOR_MINI = TILE_ENTRANCE | 2
};
ENUM_BIT_OPERATORS(TileType)

// How a surface behaves, as a number: TILE_SURFACE of a tile, shifted down.
enum TileModifier {
    TILE_MODIFIER_NONE,
    TILE_MODIFIER_ICE,
    TILE_MODIFIER_SNOW,
    TILE_MODIFIER_QUICKSAND,
    TILE_MODIFIER_CONVEYOR_RIGHT,
    TILE_MODIFIER_CONVEYOR_LEFT,
    TILE_MODIFIER_ROPE,
    TILE_MODIFIER_STAIRS,
    TILE_MODIFIER_8,
    TILE_MODIFIER_LEDGE,
    TILE_MODIFIER_POLE,
    TILE_MODIFIER_NO_SLIDING,
    TILE_MODIFIER_SLOW,
    TILE_MODIFIER_STACKED_SLOPE,
    TILE_MODIFIER_SAND,
    TILE_MODIFIER_15
};

#define TILE_MODIFIER(type) (((u32)(type) & TILE_SURFACE) >> 12)

enum DamageTileFlags {                  // where a harmful tile is: below, above, at its left or right
    DAMAGE_NONE = 0,
    DAMAGE_BOTTOM = 1,
    DAMAGE_TOP = 2,
    DAMAGE_LEFT = 4,
    DAMAGE_RIGHT = 8,
    DAMAGE_SHIELDED = 0x80              // a solid tile next to it is touched too: no harm
};

enum DamageTileType {
    DAMAGE_TILE_NONE = -1,
    DAMAGE_TILE_SPIKES_LEFT,
    DAMAGE_TILE_SPIKES_RIGHT,
    DAMAGE_TILE_SPIKES_UP,
    DAMAGE_TILE_SPIKES_DOWN,
    DAMAGE_TILE_LAVA,                   // this one and the next from all sides
    DAMAGE_TILE_POISON,
    DAMAGE_TILE_CRUSHED,
    DAMAGE_TILE_HIT
};

enum LiquidType {
    LIQUID_NONE,
    LIQUID_WATER,
    LIQUID_LAVA,
    LIQUID_JUNGLE,
    LIQUID_POISON
};

#define TILE_SIZE FX32(16)
#define HALF_TILE FX32(8)

// Tiles are looked up by the pixel, with y downwards from the top of the level.
#define TILE_PIXEL(x) ((u16)((x) >> 12))
#define TILE_PIXEL_UP(y) ((u16)-((y) >> 12))        // y as positions have it; between two pixels it isn't TILE_PIXEL(-y)
#define TILE_CORNER(pixel) ((u16)((pixel) & 0xFFF0))

// The same distance to the other side; a position is the left edge of a pixel.
#define MIRROR_X(x) (-FX32(1) - (x))

// Whether a place is in one of the solid quarters of a TILE_PARTIAL: upper left, upper right, lower left, lower right.
inline TileType getSolidQuarter(TileType type, u16 x, u16 y)
{
    return (TileType)(type & 1 << (((x & 8) >> 3) + ((y & 8) >> 2)));
}

// Where the ground, ceilings and walls are for something: it looks at the tiles and the colliders its sensors touch,
// moves it out of them and tells what it touched. Walls: direction 0 is right, 1 left.
class CollisionMgr {
public:
    enum SurfaceDirection { UP, LEFT, DOWN, RIGHT };    // where the surface something crawls along looks

    enum RaycastDirection { RAY_DOWN, RAY_UP, RAY_RIGHT, RAY_LEFT };

    enum SlopeType {                    // the part of a slope in a tile: width x height, parts from the left
        SLOPE_UP_1X1,
        SLOPE_DOWN_1X1,
        SLOPE_UP_2X1_PART1,
        SLOPE_UP_2X1_PART2,
        SLOPE_DOWN_2X1_PART1,
        SLOPE_DOWN_2X1_PART2,
        SLOPE_UP_1X2_PART1,
        SLOPE_UP_1X2_PART2,
        SLOPE_DOWN_1X2_PART1,
        SLOPE_DOWN_1X2_PART2,
        SLOPE_EDGE,                     // flat ground that slopes start from
        SLOPE_UP_4X1_PART1,
        SLOPE_UP_4X1_PART2,
        SLOPE_UP_4X1_PART3,
        SLOPE_UP_4X1_PART4,
        SLOPE_DOWN_4X1_PART1,
        SLOPE_DOWN_4X1_PART2,
        SLOPE_DOWN_4X1_PART3,
        SLOPE_DOWN_4X1_PART4,
        SLOPE_COUNT
    };

    enum SlopeDirection {               // seen from the way something moves
        SLOPE_DESCENDING,
        SLOPE_ASCENDING,
        SLOPE_NONE
    };

    enum Steepness {
        STEEPNESS_FLAT,
        STEEPNESS_4X1,
        STEEPNESS_2X1,
        STEEPNESS_1X1,
        STEEPNESS_1X2,
        STEEPNESS_COUNT
    };

    enum Modifier {                     // a tile's surface, the ones first that win over the others that are touched
        MODIFIER_CONVEYOR_RIGHT,
        MODIFIER_CONVEYOR_LEFT,
        MODIFIER_ROPE,
        MODIFIER_NONE,
        MODIFIER_QUICKSAND,
        MODIFIER_ICE,
        MODIFIER_STAIRS,
        MODIFIER_7,
        MODIFIER_LEDGE,
        MODIFIER_POLE,
        MODIFIER_NO_SLIDING,
        MODIFIER_SLOW,
        MODIFIER_STACKED_SLOPE,
        MODIFIER_SNOW,
        MODIFIER_SAND,
        MODIFIER_15,
        MODIFIER_UNSET,                 // no tile was touched
        MODIFIER_COUNT
    };

    enum Result {                       // what was touched
        NOTHING = 0,
        WALL_CLIP_RIGHT = 1,            // was in a wall and got moved out
        WALL_CLIP_LEFT = 2,
        WALL_RIGHT = 4,
        WALL_LEFT = 8,
        WALL_FULL_RIGHT = 0x10,         // by the whole sensor
        WALL_FULL_LEFT = 0x20,
        GROUND_COLLIDER_FLAT = 0x40,    // a collider with Collider's option 0x80
        GROUND_BELOW_SLOPE = 0x80,      // came through a slope from below
        GROUND_TILE = 0x100,
        GROUND_SLOPE = 0x200,
        GROUND_PLATFORM = 0x400,
        GROUND_DEFORMING = 0x800,
        GROUND_COLLIDER = 0x1000,
        CEILING_TILE = 0x2000,          // or a collider
        CEILING_SLOPE = 0x4000,
        CEILING_PARTIAL = 0x8000,       // a TILE_PARTIAL
        CLIMB_TOP_LEFT = 0x10000,
        CLIMB_TOP_RIGHT = 0x20000,
        CLIMB_BOTTOM_LEFT = 0x40000,
        CLIMB_BOTTOM_RIGHT = 0x80000,
        CEILING_DESTROYED = 0x100000,   // broke through the blocks above
        PIPE_DESTROYED = 0x200000,
        COLLECTED = 0x400000,           // a coin
        ON_POLE = 0x800000,
        BRICK_HIT_SMALL = 0x1000000,    // from above it also means a brick with a 1-Up
        SQUEEZED = 0x2000000,           // walls at both sides
        ON_TIGHTROPE = 0x4000000,
        SLOPE_BLOCKED = 0x8000000,      // the slope isn't used
        BRICK_HIT = 0x10000000,
        BLOCK_DESTROYED = 0x20000000,
        ON_ONE_WAY = 0x40000000,        // the ground is solid from above only; none of the results keep it
        BLOCK_HIT = 0x80000000,         // look for the blocks around too; none of the results keep it

        WALL_ANY_RIGHT = WALL_CLIP_RIGHT | WALL_RIGHT | WALL_FULL_RIGHT,
        WALL_ANY_LEFT = WALL_CLIP_LEFT | WALL_LEFT | WALL_FULL_LEFT,
        WALL_ANY = WALL_ANY_RIGHT | WALL_ANY_LEFT,
        GROUND_ANY_COLLIDER = GROUND_COLLIDER_FLAT | GROUND_PLATFORM | GROUND_DEFORMING | GROUND_COLLIDER,
        GROUND_ANY = GROUND_ANY_COLLIDER | GROUND_TILE | GROUND_SLOPE,
        CEILING_ANY = CEILING_TILE | CEILING_SLOPE | CEILING_PARTIAL,
        CLIMB_TOP = CLIMB_TOP_LEFT | CLIMB_TOP_RIGHT,
        CLIMB_ANY = CLIMB_TOP | CLIMB_BOTTOM_LEFT | CLIMB_BOTTOM_RIGHT
    };

    enum SensorFlags {                  // what a sensor is like and what it does to what it touches
        SENSOR_POINT = 0,
        SENSOR_LINE = 1,
        SENSOR_NO_COLLIDERS = 0x200,
        SENSOR_CEILING_SLOPES = 0x400,  // ceiling slopes are ground
        SENSOR_PUSH_PIPES_DOWN = 0x800, // Mega Mario's: pipes get pushed in or break off
        SENSOR_BREAK_PIPES = 0x1000,
        SENSOR_DESTROY_BLOCKS = 0x2000,
        SENSOR_UNK4000 = 0x4000,
        SENSOR_KEEP_OFF_SLOPES = 0x8000,        // who goes up a slope isn't taken down the next one
        SENSOR_NO_CONVEYORS = 0x10000,
        SENSOR_NO_QUICKSAND = 0x20000,
        SENSOR_BUMP_COINS = 0x80000,    // from below
        SENSOR_COINS = 0x100000,
        SENSOR_COIN_OUTLINES = 0x200000,
        SENSOR_QUESTION_BLOCKS = 0x400000,
        SENSOR_DONUTS = 0x800000,
        SENSOR_BRICKS_SMALL = 0x1000000,        // hits them without breaking
        SENSOR_BRICKS = 0x2000000,
        SENSOR_BREAK_SOUND = 0x4000000,
        SENSOR_BREAK_EMPTY_BRICKS = 0x8000000,
        SENSOR_THROUGH_BROKEN = 0x10000000,     // what broke doesn't stop it
        SENSOR_ON_SLOPE = 0x20000000,   // was on a slope and goes up: don't move it to the ground
        SENSOR_RISING = 0x40000000,     // goes up: the same
        SENSOR_ONLY_LOOK = 0x80000000,  // never move it

        SENSOR_PIPES = SENSOR_PUSH_PIPES_DOWN | SENSOR_BREAK_PIPES,
        SENSOR_STOMP_BLOCKS = SENSOR_DESTROY_BLOCKS | SENSOR_BRICKS,    // what breaks blocks below needs both
        SENSOR_DONT_MOVE = SENSOR_ONLY_LOOK | SENSOR_RISING,
        SENSOR_ANY_BLOCK = SENSOR_QUESTION_BLOCKS | SENSOR_DONUTS | SENSOR_BRICKS_SMALL | SENSOR_BRICKS | SENSOR_BREAK_SOUND
    };

    struct Sensor {                     // places are from the owner's position
        SensorFlags flags;
    };

    struct PointSensor : Sensor {
        fx32 x;                         // of a side sensor: at its right, mirrored for the left
        fx32 y;

        PointSensor() {}
        PointSensor(u32 flags_, fx32 x_, fx32 y_) : x(x_), y(y_) { flags = (SensorFlags)flags_; }
    };

    struct LineSensorH : Sensor {
        fx32 left;
        fx32 right;
        fx32 y;

        LineSensorH() {}
        LineSensorH(u32 flags_, fx32 left_, fx32 right_, fx32 y_) : left(left_), right(right_), y(y_)
        {
            flags = (SensorFlags)flags_;
        }
    };

    struct LineSensorV : Sensor {
        fx32 top;
        fx32 bottom;
        fx32 x;

        LineSensorV() {}
        LineSensorV(u32 flags_, fx32 top_, fx32 bottom_, fx32 x_) : top(top_), bottom(bottom_), x(x_)
        {
            flags = (SensorFlags)flags_;
        }
    };

    struct BlockTrigger {               // a block that waits to be hit until the whole line has been looked at
        fx32 x;
        fx32 y;
        TileType tileType;
    };

    struct SlopeLine {                  // a slope as a line through its tile, y = base + slope * x downwards from the top
        fx32 base;
        fx32 slope;
        fx32 unk8;
    };

    struct NeighborSlope {              // a slope in the next tile that ends under something whose middle is here
        fx32 x;                         // how close to that tile it must be
        u8 type;                        // SlopeType there
        u8 extendedType;                // and here, if the slope went on
    };

    typedef Result (CollisionMgr::*Solver)(SensorFlags flags, fx32 wrapOffset);
    typedef Result (CollisionMgr::*SideSolver)(SensorFlags flags, u8 direction, fx32 wrapOffset);
    typedef Result (CollisionMgr::*UnusedSideSolver)(const Collider* collider, u8 direction, fx32 wrapOffset);
    typedef Result (CollisionMgr::*AttachedFunction)();
    typedef void (CollisionMgr::*ModifierFunction)();

    StageActor* owner;                  // NULL when made without one
    const Sensor* bottomSensor;
    const Sensor* topSensor;
    const Sensor* sideSensor;
    const LineSensorV* climbSensor;     // for ladders, ropes and fences
    Vec3* linkedPosition;
    Vec3* linkedVelocity;
    s8* linkedPlayerID;
    PlatformMgr* linkedPlatformMgr;
    CollisionMgr* next[Collider::SIDE_COUNT];       // in the lists of who touches a collider
    Collider* head[Collider::SIDE_COUNT];           // the one whose list it is in
    Collider* colliders[Collider::SIDE_COUNT];      // the one it touched last
    fx32 heldColliderOffsetX;           // colliderOffsetX when it got in the list
    fx32 colliderOffsetX;               // from the left end of the collider it stands on
    Vec3 appliedForce;                  // what the ground does to who is on it: conveyors, quicksand
    Vec2 lastPosition;
    Vec2 positionStep;
    Result collisionResult;
    Result bottomResult;                // of the ground, when it goes up and the ground didn't stop it
    TileType bottomTileType;            // the first one its bottom sensor touched
    fx32 bottomTileY;                   // how deep it is in the tile, when it rises in quicksand
    s16 surfaceAngle;
    s8 playerID;
    u8 unk8F;
    u16 attachedTileX;                  // the corner of the tile it crawls on, in pixels
    u16 attachedTileY;
    u16 slopeTileX;                     // of the last tile looked at for slopes
    u16 slopeTileY;
    u16 bottomModifierFlags;            // the tile type's bits of bottomModifier
    u8 bottomModifier;                  // Modifier
    u8 lastBottomModifier;
    u16 topModifierFlags;
    u8 topModifier;
    u8 lastTopModifier;
    u16 sideModifierFlags[2];
    u8 sideModifier[2];
    u8 lastSideModifier[2];
    u8 playerFlags;                     // PlayerFlag
    u8 groundSlopeType;                 // SlopeType
    u8 ceilingSlopeType;
    u8 climbableType;                   // ClimbableType
    u8 changeFlags;                     // ChangeFlag
    u8 surfaceDirection;                // SurfaceDirection
    u8 moveDirection;                   // along the surface: 0 clockwise
    u8 attached;                        // bool: it crawls along the surface
    u8 damageFlags;                     // DamageTileFlags
    s8 damageTileType;                  // DamageTileType
    u8 slopeDirection;                  // SlopeDirection
    u8 lastMoveDirection;               // when it was last on the ground
    u8 stackedSlope;                    // bool: on a TILE_STACKED_SLOPE
    u8 lastStackedSlope;
    bool followSlope;                   // it was on a slope: a slope one tile further down counts too
    u8 layerID;                         // CollisionLayer

    enum ClimbableType {
        CLIMBABLE_VINE,
        CLIMBABLE_FENCE
    };

    enum PlayerFlag {
        SNAP_TO_CLIMB_TOP = 1,          // the player doesn't climb above the end
        HIT_PIPE = 2                    // in this frame
    };

    enum ChangeFlag {
        SLOPE_TURNED = 1                // from uphill to downhill or back
    };

    CollisionMgr();
    virtual ~CollisionMgr();

    void init(StageActor* owner, const Sensor* bottomSensor, const Sensor* topSensor, const Sensor* sideSensor,
              const LineSensorV* climbSensor);
    void init(Vec3* position, Vec3* velocity, s8* playerID, const Sensor* bottomSensor, const Sensor* topSensor,
              const Sensor* sideSensor, const LineSensorV* climbSensor);
    void reset();
    void clearCollision();
    // As if it had just appeared where it is.
    void forgetLastPosition()
    {
        lastPosition.x = 0;
        lastPosition.y = 0;
        positionStep.x = 0;
        positionStep.y = 0;
    }
    ActorType getOwnerType() const;

    // A frame: the ground first, then the ceiling, then walls. What they return is in collisionResult too.
    Result updateBottomSensor(bool searchSlopes);       // with searchSlopes: also slopes next to it
    Result updateTopSensor(Result bottomResult);
    Result updateSideSensors(fx32* velocityX, SensorFlags flags);       // the side it moves to; NULL: by linkedVelocity
    Result updateGroundCollision();                     // the bottom sensor and platforms
    Result updateGround();
    Result updateWallCollision(fx32* velocityX, SensorFlags flags);
    Result updatePlayerGroundCollision();
    Result updateCombined(Vec3* position, Vec3* velocity, s8* playerID, const Sensor* bottomSensor,
                          const Sensor* topSensor, const Sensor* sideSensor, PlatformMgr* platformMgr, u8 platformGroupID);
    Result updatePlayer(Player& player);
    Result updatePlayerVertical(Player& player);        // vertical sensors: both sides
    Result updatePlayerHorizontal(Player& player);      // horizontal ones: ground and ceiling
    Result scanClimbable(fx32 x, fx32 y, Result corner);
    Result scanPlayerClimbable(fx32 top, fx32 bottom, fx32 right, fx32 left);

    // The ground.
    Result updateBottomSensorPoint(const PointSensor& sensor, SensorFlags flags);
    Result updateBottomSensorLine(const LineSensorH& sensor, SensorFlags flags);
    Result bottomSensorScan(fx32 x, fx32 y, SensorFlags flags);
    Result bottomSensorScanSlope(SensorFlags flags, bool searchSlopes);
    Result bottomSensorBlockScan(fx32 x, fx32 y, SensorFlags flags, BlockTrigger* trigger);
    static TileType extendNeighborSlope(TileType neighbor, fx32 x, s32 index, s32 side);    // TILE_EMPTY: it doesn't reach here
    Result finishSlopeScan(Result result, bool onSlope, u16 tileX, u16 tileY, TileType type);
    Result calculateSlopeCollision(TileType type, SensorFlags flags);
    bool setBottomModifier(TileModifier modifier);      // the next three: false for quicksand
    bool switchBottomModifier(TileType type);
    bool switchBottomModifierNoStairs(TileType type);
    void modifierNone();
    void modifierQuicksand();
    void modifierConveyorBeltRight();
    void modifierConveyorBeltLeft();
    Result getGroundSlopeCollision() const;
    Result getActorGroundCollision() const;
    bool isGroundSteep() const;                         // both: on a slope that isn't flat
    bool isSlopeSteep() const;
    bool canSlide() const;                              // down this slope
    bool canSlideSteep() const;                         // the same, for the 45 degrees of a 1x1 slope only
    SlopeType getGroundSlope() const;                   // of platforms: the slope closest to their angle
    s16 getGroundAngle(u8 direction) const;             // along the ground
    s16 getGroundAngleAbs(u8 direction) const;          // how far up it goes to that side; negative: down
    bool isGroundUphill(u8 direction) const;
    bool isGroundUphillAbs() const;                     // to the right
    u32 getGroundSteepness() const;                     // Steepness
    SlopeDirection getSlopeDirection(bool flipped, SlopeType type) const;
    static u32 getSteepnessLevel(s16 angle);
    static fx32 getSlopeHeight(fx32 length, u32 steepness);

    // Factors for a player on a slope, by the way they go.
    fx32 getSlopeRunSpeed(u32 direction) const;
    fx32 getSlopeWalkSpeed(u32 direction) const;
    fx32 getSlopeBraking(u32 direction) const;
    fx32 getSlopeAcceleration(u32 direction) const;
    fx32 getSlopeDownhillBraking() const;               // and this one on top of it when they go down

    // Ceilings.
    Result updateTopSensorPoint(const PointSensor& sensor, SensorFlags flags);
    Result updateTopSensorLine(const LineSensorH& sensor, SensorFlags flags);
    Result topSensorScan(fx32 x, fx32 y, SensorFlags flags);
    Result topSensorScanSlope(SensorFlags flags);
    Result topSensorScanSlopeInverted(SensorFlags flags);       // for who crawls along the ceiling
    Result topSensorBlockScan(fx32 x, fx32 y, SensorFlags flags, BlockTrigger* trigger);
    void topSensorAdjustPosition(Result result, fx32 y, SensorFlags flags);
    fx32 getTopSensorY() const;
    void switchTopModifier(TileType type);

    // Walls.
    Result updateSideSensorPoint(const PointSensor& sensor, u8 direction, SensorFlags flags);
    Result updateSideSensorLine(const LineSensorV& sensor, u8 direction, SensorFlags flags);
    Result sideSensorScan(fx32 x, fx32 y, SensorFlags flags, u8 direction, u8 moveDirection);
    void switchSideModifier(TileType type, u8 direction);
    static Result getWallMask(u8 direction) { return (Result)(WALL_ANY_RIGHT << direction); }
    static Result getFullWall(u8 direction) { return (Result)(WALL_FULL_RIGHT << direction); }

    TileType getBottomModifierType() const;             // the TILE_SURFACE bits
    TileType getTopModifierType() const;
    TileType getSideModifierType(u8 direction) const;

    // Crawling along floors, walls and ceilings, around their corners.
    void restoreSurfaceDirection(u8 attached, u8 moveDirection);
    void attachToTile(u8 surfaceDirection, u8 moveDirection);
    void setSurfaceDirection(u8 direction);
    void setAttachedTile(fx32 x, fx32 y);
    void setAttachedTileAbs(u16 x, u16 y);
    Result updateAttached();                            // NOTHING when it has lost the surface
    void updateAttachedDirection(const Vec2& position); // turn back, at a place
    Result updateAttachedUpMove();                      // it went on to another tile
    Result updateAttachedUpScan();
    Result updateAttachedLeftMove();
    Result updateAttachedLeftScan();
    Result updateAttachedDownMove();
    Result updateAttachedDownScan();
    Result updateAttachedRightMove();
    Result updateAttachedRightScan();

    // Colliders.
    bool canTouch(const Collider& collider, SensorFlags flags, u8 skipFlag) const;
    Result touchColliderCoin(Collider& collider, fx32 left);
    Result breakCollider(const Collider& collider, fx32 left, fx32 right, u8 from) const;
    static Result hitColliderBrick(const Collider& collider, SensorFlags flags);
    void acquireColliders();            // get in the lists of the ones it touched
    void releaseColliders();
    bool getBottomSensorSize(Vec3& size);               // left, right and y; of the sides x, bottom and top
    bool getTopSensorSize(Vec3& size);
    bool getSideSensorSize(Vec3& size, u8 direction);
    Result updateColliderTop(SensorFlags flags, fx32 wrapOffset);       // the tops of colliders: the ground
    Result updateColliderBottom(SensorFlags flags, fx32 wrapOffset);
    Result updateColliderSide(SensorFlags flags, u8 direction, fx32 wrapOffset);
    Result updateColliderTopWrap(SensorFlags flags, fx32 wrapOffset);   // also a level's width further left and right
    Result updateColliderBottomWrap(SensorFlags flags, fx32 wrapOffset);
    Result updateColliderSideWrap(SensorFlags flags, u8 direction, fx32 wrapOffset);
    Result updateColliderSideUnused(const Collider* collider, u8 direction, fx32 wrapOffset);
    Result updateColliderSideWrapUnused(const Collider* collider, u8 direction, fx32 wrapOffset);
    static void setupColliderInterworking(Game::WrapType wrapType);
    static void onOpenArea();                           // empty

    // For players. The place to walk to comes back in position. The doors return a DoorType, pipes an
    // EntranceUseResult; 0 when there is nothing to enter.
    enum DoorType { DOOR_NONE, DOOR_NORMAL, DOOR_MINI, DOOR_BOSS };
    u32 accessDoor(Vec3& position) const;
    u32 accessPipeSides(Vec3& position, s32 direction) const;
    u32 accessPipeDown(Vec3& position) const;           // one that opens downwards, from below
    u32 accessPipeUp(Vec3* position) const;             // NULL: only see whether there is one

    // Tiles, without sensors.
    static TileType getTileTypeAbs(u16 x, u16 y);       // in pixels, y downwards
    static TileType getTileType(fx32 x, fx32 y);
    static TileType getFilteredTileType(fx32 x, fx32 y, TileType filter);
    static TileType getSolidTileType(fx32 x, fx32 y);
    static TileType scanSolidTile(fx32 x, fx32 y);      // with quarters
    static bool scanPointSolid(fx32 x, fx32 y);         // tiles and colliders
    static bool compareTileModifier(fx32 x, fx32 y, TileType surface);
    static TileType scanTileRow(fx32 x, fx32 y, fx32 width, TileType filter);
    static TileType raycastSolidTiles(fx32 x, fx32 y, fx32 length, RaycastDirection direction);
    static bool raycastSolidTileDown(const Vec3& position, Vec3& target);
    static void hitTilesInside(ActiveCollider& collider, SensorFlags flags, u8 from, s32 playerID, u8 actorType);
    static LiquidType getLiquidCollision(fx32 x, fx32 y, fx32* surfaceY, s32 playerID);

    void collectCoin(u32 x, u32 y, TileType type, const Vec3& position);
    static void spawnCoinParticles(const Vec3& position, TileType type);
    bool cacheTilePosition(u16 x, u16 y);               // false when it is the tile it was before
    static void forgetCachedTile() { cachedTileY = 0xFFFF; cachedTileX = 0xFFFF; }

    // What the scans of all sides do with a tile. A block's place is its top left corner; from: Block::HitDirection.
    void destroyBlock(fx32 x, fx32 y, TileType type, u8 from, SensorFlags flags, const Vec3& soundPosition);
    bool hitBlock(fx32 x, fx32 y, u32 id, u32 kind, u8 from, bool small);
    bool isMiniPlayer() const;
    void hitWaitingBlock(const BlockTrigger& trigger, u8 from);
    void touchHarmfulTile(TileType type, u32 side);     // DamageTileFlags
    Result scanWall(fx32 x, fx32 top, fx32 bottom, SensorFlags flags, u8 direction, u8 moveDirection);

    static void setPlayerUpdate();

    static u16 cachedTileX;             // the tile whose block was hit last: a sensor hits each only once
    static u16 cachedTileY;
    static u32 lastPlayerUpdate;        // Game::actorTimer
    static s32 ignoreBlocks;            // blocks don't stop anything: to see whether a growing player fits
    static AttachedFunction attachedScanTable[4];       // by surface direction
    static AttachedFunction attachedMoveTable[4];
    static ModifierFunction bottomSensorModifiers[MODIFIER_COUNT];
    static Solver bottomSensorSolver;   // the ones for the level's wrap type
    static UnusedSideSolver unusedSideSolver;
    static SideSolver sideSensorSolver;
    static Solver topSensorSolver;
    static Solver colliderSolversTop[3];                // by wrap type
    static SideSolver colliderSolversSide[3];
    static Solver colliderSolversBottom[3];
    static UnusedSideSolver colliderSolversUnusedSide[3];

    struct RaycastStep {                // in tiles, y downwards
        s32 x;
        s32 y;
    };

    struct RaycastFilter {
        u32 next;                       // what stops it in all other tiles
        u32 first;                      // and in the one it starts in
    };

    static const RaycastStep raycastSteps[4];           // by RaycastDirection
    static const RaycastFilter raycastFilters[4];
    static const u32 doorTypes[6];                      // DoorType by the tile's number
    static const u8 tileModifiers[17];                  // Modifier by TileModifier
    static const u8 slopeSteepness[SLOPE_COUNT];        // Steepness
    static const u8 slopeGoesUpRight[SLOPE_COUNT];
    static const fx32 downhillBraking[STEEPNESS_COUNT];
    static const fx32 steepnessSlope[STEEPNESS_COUNT];
    static const fx32 doorOffsetX[6];                   // from a tile of a door to its middle, by the tile's number
    static const s16 groundAngles[SLOPE_COUNT][2];      // [1]: along the ground to the left
    static const s16 ceilingAngles[SLOPE_COUNT][2];
    static const NeighborSlope neighborSlopes[8][2];    // the first 4 for the tile next to it, then one tile higher
    static const fx32 slopeAcceleration[SLOPE_COUNT][2];        // these three by the way the player goes
    static const fx32 slopeBraking[SLOPE_COUNT][2];
    static const VecFx32Pair slopePoints[SLOPE_COUNT];  // a point on each slope's line, from the tile's top left corner
    static const u32 attachedLeftSlopes[2];     // by moveDirection: what a crawler on a wall comes to in its own tile
    static const u32 attachedRightSlopes[2];
    static const u32 attachedLeftCorners[2];    // and in the next one
    static const u32 attachedRightCorners[2];
    static const SlopeLine attachedCeilingLines[SLOPE_COUNT];   // for who crawls along the ceiling
    static const SlopeLine groundLines[SLOPE_COUNT];
    static const SlopeLine ceilingLines[SLOPE_COUNT];
    static const fx32 slopeSpeed[SLOPE_COUNT][3][2];    // running, walking, not used
};
CHECK_SIZEOF(CollisionMgr, 0xB8);
ENUM_BIT_OPERATORS(CollisionMgr::Result)
ENUM_BIT_OPERATORS(CollisionMgr::SensorFlags)
