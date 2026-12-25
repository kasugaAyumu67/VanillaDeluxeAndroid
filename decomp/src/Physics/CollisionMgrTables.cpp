// ov000
#include "Physics/CollisionMgr.hpp"

// What the kinds of ground and slopes are like. Slopes are in the order of SlopeType.

const u8 CollisionMgr::tileModifiers[17] = {
    MODIFIER_NONE, MODIFIER_ICE, MODIFIER_SNOW, MODIFIER_QUICKSAND, MODIFIER_CONVEYOR_RIGHT,
    MODIFIER_CONVEYOR_LEFT, MODIFIER_ROPE, MODIFIER_STAIRS, MODIFIER_7, MODIFIER_LEDGE, MODIFIER_POLE,
    MODIFIER_NO_SLIDING, MODIFIER_SLOW, MODIFIER_STACKED_SLOPE, MODIFIER_SAND, MODIFIER_15, MODIFIER_UNSET
};

const u8 CollisionMgr::slopeSteepness[SLOPE_COUNT] = {
    STEEPNESS_1X1, STEEPNESS_1X1, STEEPNESS_2X1, STEEPNESS_2X1, STEEPNESS_2X1, STEEPNESS_2X1, STEEPNESS_1X2,
    STEEPNESS_1X2, STEEPNESS_1X2, STEEPNESS_1X2, STEEPNESS_FLAT, STEEPNESS_4X1, STEEPNESS_4X1, STEEPNESS_4X1,
    STEEPNESS_4X1, STEEPNESS_4X1, STEEPNESS_4X1, STEEPNESS_4X1, STEEPNESS_4X1
};

const u8 CollisionMgr::slopeGoesUpRight[SLOPE_COUNT] = {
    true, false, true, true, false, false, true, true, false, false, false, true, true, true, true, false,
    false, false, false
};

// By Steepness.
const fx32 CollisionMgr::downhillBraking[STEEPNESS_COUNT] = { FX32(1), FX32(1.625), FX32(2.6875), FX32(3), FX32(1.625) };

const fx32 CollisionMgr::steepnessSlope[STEEPNESS_COUNT] = { 0, FX32(0.25), FX32(0.5), FX32(1), FX32(2) };

const s16 CollisionMgr::groundAngles[SLOPE_COUNT][2] = {
    { 0x2000, -0x2000 },  // SLOPE_UP_1X1
    { -0x2000, 0x2000 },  // SLOPE_DOWN_1X1
    { 0x12EA, -0x12EA },  // SLOPE_UP_2X1_PART1
    { 0x12EA, -0x12EA },  // SLOPE_UP_2X1_PART2
    { -0x12EA, 0x12EA },  // SLOPE_DOWN_2X1_PART1
    { -0x12EA, 0x12EA },  // SLOPE_DOWN_2X1_PART2
    { 0x2D16, -0x2D16 },  // SLOPE_UP_1X2_PART1
    { 0x2D16, -0x2D16 },  // SLOPE_UP_1X2_PART2
    { -0x2D16, 0x2D16 },  // SLOPE_DOWN_1X2_PART1
    { -0x2D16, 0x2D16 },  // SLOPE_DOWN_1X2_PART2
    { 0, 0 },             // SLOPE_EDGE
    { 0x9FB, -0x9FB },    // SLOPE_UP_4X1_PART1
    { 0x9FB, -0x9FB },    // SLOPE_UP_4X1_PART2
    { 0x9FB, -0x9FB },    // SLOPE_UP_4X1_PART3
    { 0x9FB, -0x9FB },    // SLOPE_UP_4X1_PART4
    { -0x9FB, 0x9FB },    // SLOPE_DOWN_4X1_PART1
    { -0x9FB, 0x9FB },    // SLOPE_DOWN_4X1_PART2
    { -0x9FB, 0x9FB },    // SLOPE_DOWN_4X1_PART3
    { -0x9FB, 0x9FB },    // SLOPE_DOWN_4X1_PART4
};

const s16 CollisionMgr::ceilingAngles[SLOPE_COUNT][2] = {
    { 0x6000, -0x2000 },  // SLOPE_UP_1X1
    { -0x6000, 0x2000 },  // SLOPE_DOWN_1X1
    { 0x6D16, -0x12EA },  // SLOPE_UP_2X1_PART1
    { 0x6D16, -0x12EA },  // SLOPE_UP_2X1_PART2
    { -0x6D16, 0x12EA },  // SLOPE_DOWN_2X1_PART1
    { -0x6D16, 0x12EA },  // SLOPE_DOWN_2X1_PART2
    { 0x52EA, -0x2D16 },  // SLOPE_UP_1X2_PART1
    { 0x52EA, -0x2D16 },  // SLOPE_UP_1X2_PART2
    { -0x52EA, 0x2D16 },  // SLOPE_DOWN_1X2_PART1
    { -0x52EA, 0x2D16 },  // SLOPE_DOWN_1X2_PART2
    { -0x8000, 0 },       // SLOPE_EDGE
    { 0x7605, -0x9FB },   // SLOPE_UP_4X1_PART1
    { 0x7605, -0x9FB },   // SLOPE_UP_4X1_PART2
    { 0x7605, -0x9FB },   // SLOPE_UP_4X1_PART3
    { 0x7605, -0x9FB },   // SLOPE_UP_4X1_PART4
    { -0x7605, 0x9FB },   // SLOPE_DOWN_4X1_PART1
    { -0x7605, 0x9FB },   // SLOPE_DOWN_4X1_PART2
    { -0x7605, 0x9FB },   // SLOPE_DOWN_4X1_PART3
    { -0x7605, 0x9FB },   // SLOPE_DOWN_4X1_PART4
};

// { a slope to the right, one to the left }: each tile's slope goes on in the part of it before or after.
const CollisionMgr::NeighborSlope CollisionMgr::neighborSlopes[8][2] = {
    { { FX32(8), SLOPE_UP_2X1_PART2, SLOPE_UP_2X1_PART1 },
      { FX32(8), SLOPE_DOWN_2X1_PART1, SLOPE_DOWN_2X1_PART2 } },
    { { FX32(8), SLOPE_UP_4X1_PART2, SLOPE_UP_4X1_PART1 },
      { FX32(8), SLOPE_DOWN_4X1_PART3, SLOPE_DOWN_4X1_PART4 } },
    { { FX32(8), SLOPE_UP_4X1_PART3, SLOPE_UP_4X1_PART2 },
      { FX32(8), SLOPE_DOWN_4X1_PART2, SLOPE_DOWN_4X1_PART3 } },
    { { FX32(8), SLOPE_UP_4X1_PART4, SLOPE_UP_4X1_PART3 },
      { FX32(8), SLOPE_DOWN_4X1_PART1, SLOPE_DOWN_4X1_PART2 } },
    { { 0xA57E, SLOPE_UP_1X1, SLOPE_UP_1X1 },
      { 0x5A82, SLOPE_DOWN_1X1, SLOPE_DOWN_1X1 } },
    { { FX32(8), SLOPE_UP_2X1_PART1, SLOPE_UP_2X1_PART2 },
      { FX32(8), SLOPE_DOWN_2X1_PART2, SLOPE_DOWN_2X1_PART1 } },
    { { 0xB619, SLOPE_UP_1X2_PART1, SLOPE_UP_1X2_PART2 },
      { 0x49E7, SLOPE_DOWN_1X2_PART1, SLOPE_DOWN_1X2_PART2 } },
    { { FX32(8), SLOPE_UP_4X1_PART1, SLOPE_UP_4X1_PART4 },
      { FX32(8), SLOPE_DOWN_4X1_PART4, SLOPE_DOWN_4X1_PART1 } }
};

// Factors for a player going { to the right, to the left }.
const fx32 CollisionMgr::slopeAcceleration[SLOPE_COUNT][2] = {
    { FX32(0.3125), FX32(1.0625) },  // SLOPE_UP_1X1
    { FX32(1.0625), FX32(0.3125) },  // SLOPE_DOWN_1X1
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_2X1_PART1
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_2X1_PART2
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_2X1_PART1
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_2X1_PART2
    { FX32(0.125), FX32(1.0625) },   // SLOPE_UP_1X2_PART1
    { FX32(0.125), FX32(1.0625) },   // SLOPE_UP_1X2_PART2
    { FX32(1.0625), FX32(0.125) },   // SLOPE_DOWN_1X2_PART1
    { FX32(1.0625), FX32(0.125) },   // SLOPE_DOWN_1X2_PART2
    { FX32(1), FX32(1) },            // SLOPE_EDGE
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_4X1_PART1
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_4X1_PART2
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_4X1_PART3
    { FX32(0.5), FX32(1.0625) },     // SLOPE_UP_4X1_PART4
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_4X1_PART1
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_4X1_PART2
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_4X1_PART3
    { FX32(1.0625), FX32(0.5) },     // SLOPE_DOWN_4X1_PART4
};

const fx32 CollisionMgr::slopeBraking[SLOPE_COUNT][2] = {
    { FX32(0.5), FX32(0.3125) },    // SLOPE_UP_1X1
    { FX32(0.3125), FX32(0.5) },    // SLOPE_DOWN_1X1
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_2X1_PART1
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_2X1_PART2
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_2X1_PART1
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_2X1_PART2
    { FX32(1.0625), FX32(0.125) },  // SLOPE_UP_1X2_PART1
    { FX32(1.0625), FX32(0.125) },  // SLOPE_UP_1X2_PART2
    { FX32(0.125), FX32(1.0625) },  // SLOPE_DOWN_1X2_PART1
    { FX32(0.125), FX32(1.0625) },  // SLOPE_DOWN_1X2_PART2
    { FX32(1), FX32(1) },           // SLOPE_EDGE
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_4X1_PART1
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_4X1_PART2
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_4X1_PART3
    { FX32(1.0625), FX32(0.5) },    // SLOPE_UP_4X1_PART4
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_4X1_PART1
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_4X1_PART2
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_4X1_PART3
    { FX32(0.5), FX32(1.0625) },    // SLOPE_DOWN_4X1_PART4
};

const VecFx32Pair CollisionMgr::slopePoints[SLOPE_COUNT] = {
    { 0, -FX32(16) },        // SLOPE_UP_1X1
    { 0, 0 },                // SLOPE_DOWN_1X1
    { 0, -FX32(16) },        // SLOPE_UP_2X1_PART1
    { 0, -FX32(8) },         // SLOPE_UP_2X1_PART2
    { 0, 0 },                // SLOPE_DOWN_2X1_PART1
    { 0, -FX32(8) },         // SLOPE_DOWN_2X1_PART2
    { 0, -FX32(16) },        // SLOPE_UP_1X2_PART1
    { FX32(8), -FX32(16) },  // SLOPE_UP_1X2_PART2
    { FX32(8), 0 },          // SLOPE_DOWN_1X2_PART1
    { 0, 0 },                // SLOPE_DOWN_1X2_PART2
    { 0, 0 },                // SLOPE_EDGE
    { 0, -FX32(16) },        // SLOPE_UP_4X1_PART1
    { 0, -FX32(12) },        // SLOPE_UP_4X1_PART2
    { 0, -FX32(8) },         // SLOPE_UP_4X1_PART3
    { 0, -FX32(4) },         // SLOPE_UP_4X1_PART4
    { 0, 0 },                // SLOPE_DOWN_4X1_PART1
    { 0, -FX32(4) },         // SLOPE_DOWN_4X1_PART2
    { 0, -FX32(8) },         // SLOPE_DOWN_4X1_PART3
    { 0, -FX32(12) },        // SLOPE_DOWN_4X1_PART4
};

const CollisionMgr::SlopeLine CollisionMgr::attachedCeilingLines[SLOPE_COUNT] = {
    { 0, FX32(1), FX32(1) },             // SLOPE_UP_1X1
    { FX32(16), -FX32(1), FX32(1) },     // SLOPE_DOWN_1X1
    { 0, FX32(0.5), FX32(1) },           // SLOPE_UP_2X1_PART1
    { FX32(8), FX32(0.5), FX32(1) },     // SLOPE_UP_2X1_PART2
    { FX32(16), -FX32(0.5), FX32(1) },   // SLOPE_DOWN_2X1_PART1
    { FX32(8), -FX32(0.5), FX32(1) },    // SLOPE_DOWN_2X1_PART2
    { 0, FX32(2), FX32(1) },             // SLOPE_UP_1X2_PART1
    { -FX32(16), FX32(2), FX32(1) },     // SLOPE_UP_1X2_PART2
    { FX32(32), -FX32(2), FX32(1) },     // SLOPE_DOWN_1X2_PART1
    { FX32(16), -FX32(2), FX32(1) },     // SLOPE_DOWN_1X2_PART2
    { FX32(16), 0, 0 },                  // SLOPE_EDGE
    { 0, FX32(0.25), FX32(1) },          // SLOPE_UP_4X1_PART1
    { FX32(4), FX32(0.25), FX32(1) },    // SLOPE_UP_4X1_PART2
    { FX32(8), FX32(0.25), FX32(1) },    // SLOPE_UP_4X1_PART3
    { FX32(12), FX32(0.25), FX32(1) },   // SLOPE_UP_4X1_PART4
    { FX32(16), -FX32(0.25), FX32(1) },  // SLOPE_DOWN_4X1_PART1
    { FX32(12), -FX32(0.25), FX32(1) },  // SLOPE_DOWN_4X1_PART2
    { FX32(8), -FX32(0.25), FX32(1) },   // SLOPE_DOWN_4X1_PART3
    { FX32(4), -FX32(0.25), FX32(1) },   // SLOPE_DOWN_4X1_PART4
};

const CollisionMgr::SlopeLine CollisionMgr::groundLines[SLOPE_COUNT] = {
    { FX32(16), -FX32(1), FX32(1) },     // SLOPE_UP_1X1
    { 0, FX32(1), FX32(1) },             // SLOPE_DOWN_1X1
    { FX32(16), -FX32(0.5), FX32(1) },   // SLOPE_UP_2X1_PART1
    { FX32(8), -FX32(0.5), FX32(1) },    // SLOPE_UP_2X1_PART2
    { 0, FX32(0.5), FX32(1) },           // SLOPE_DOWN_2X1_PART1
    { FX32(8), FX32(0.5), FX32(1) },     // SLOPE_DOWN_2X1_PART2
    { FX32(16), -FX32(2), FX32(1) },     // SLOPE_UP_1X2_PART1
    { FX32(32), -FX32(2), FX32(1) },     // SLOPE_UP_1X2_PART2
    { -FX32(16), FX32(2), FX32(1) },     // SLOPE_DOWN_1X2_PART1
    { 0, FX32(2), FX32(1) },             // SLOPE_DOWN_1X2_PART2
    { 0, 0, 0 },                         // SLOPE_EDGE
    { FX32(16), -FX32(0.25), FX32(1) },  // SLOPE_UP_4X1_PART1
    { FX32(12), -FX32(0.25), FX32(1) },  // SLOPE_UP_4X1_PART2
    { FX32(8), -FX32(0.25), FX32(1) },   // SLOPE_UP_4X1_PART3
    { FX32(4), -FX32(0.25), FX32(1) },   // SLOPE_UP_4X1_PART4
    { 0, FX32(0.25), FX32(1) },          // SLOPE_DOWN_4X1_PART1
    { FX32(4), FX32(0.25), FX32(1) },    // SLOPE_DOWN_4X1_PART2
    { FX32(8), FX32(0.25), FX32(1) },    // SLOPE_DOWN_4X1_PART3
    { FX32(12), FX32(0.25), FX32(1) },   // SLOPE_DOWN_4X1_PART4
};

const CollisionMgr::SlopeLine CollisionMgr::ceilingLines[SLOPE_COUNT] = {
    { 0, FX32(1), FX32(1) },             // SLOPE_UP_1X1
    { FX32(16), -FX32(1), FX32(1) },     // SLOPE_DOWN_1X1
    { 0, FX32(0.5), FX32(1) },           // SLOPE_UP_2X1_PART1
    { FX32(8), FX32(0.5), FX32(1) },     // SLOPE_UP_2X1_PART2
    { FX32(16), -FX32(0.5), FX32(1) },   // SLOPE_DOWN_2X1_PART1
    { FX32(8), -FX32(0.5), FX32(1) },    // SLOPE_DOWN_2X1_PART2
    { 0, FX32(2), FX32(1) },             // SLOPE_UP_1X2_PART1
    { -FX32(16), FX32(2), FX32(1) },     // SLOPE_UP_1X2_PART2
    { FX32(32), -FX32(2), FX32(1) },     // SLOPE_DOWN_1X2_PART1
    { FX32(16), -FX32(2), FX32(1) },     // SLOPE_DOWN_1X2_PART2
    { 0, 0, 0 },                         // SLOPE_EDGE
    { 0, FX32(0.25), FX32(1) },          // SLOPE_UP_4X1_PART1
    { FX32(4), FX32(0.25), FX32(1) },    // SLOPE_UP_4X1_PART2
    { FX32(8), FX32(0.25), FX32(1) },    // SLOPE_UP_4X1_PART3
    { FX32(12), FX32(0.25), FX32(1) },   // SLOPE_UP_4X1_PART4
    { FX32(16), -FX32(0.25), FX32(1) },  // SLOPE_DOWN_4X1_PART1
    { FX32(12), -FX32(0.25), FX32(1) },  // SLOPE_DOWN_4X1_PART2
    { FX32(8), -FX32(0.25), FX32(1) },   // SLOPE_DOWN_4X1_PART3
    { FX32(4), -FX32(0.25), FX32(1) },   // SLOPE_DOWN_4X1_PART4
};

const fx32 CollisionMgr::slopeSpeed[SLOPE_COUNT][3][2] = {
    { { FX32(0.5), FX32(1.4375) }, { FX32(0.5), FX32(1.4375) }, { FX32(0.5), FX32(1.8125) } },    // SLOPE_UP_1X1
    { { FX32(1.4375), FX32(0.5) }, { FX32(1.4375), FX32(0.5) }, { FX32(1.8125), FX32(0.5) } },    // SLOPE_DOWN_1X1
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_2X1_PART1
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_2X1_PART2
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_2X1_PART1
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_2X1_PART2
    { { 0, FX32(1.625) }, { 0, FX32(1.625) }, { FX32(0.25), FX32(2.6875) } },                     // SLOPE_UP_1X2_PART1
    { { 0, FX32(1.625) }, { 0, FX32(1.625) }, { FX32(0.25), FX32(2.6875) } },                     // SLOPE_UP_1X2_PART2
    { { FX32(1.625), 0 }, { FX32(1.625), 0 }, { FX32(2.6875), FX32(0.25) } },                     // SLOPE_DOWN_1X2_PART1
    { { FX32(1.625), 0 }, { FX32(1.625), 0 }, { FX32(2.6875), FX32(0.25) } },                     // SLOPE_DOWN_1X2_PART2
    { { FX32(1), FX32(1) }, { FX32(1), FX32(1) }, { FX32(1), FX32(1) } },                         // SLOPE_EDGE
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_4X1_PART1
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_4X1_PART2
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_4X1_PART3
    { { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.25) }, { FX32(0.6875), FX32(1.5) } },  // SLOPE_UP_4X1_PART4
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_4X1_PART1
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_4X1_PART2
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_4X1_PART3
    { { FX32(1.25), FX32(0.6875) }, { FX32(1.25), FX32(0.6875) }, { FX32(1.5), FX32(0.6875) } },  // SLOPE_DOWN_4X1_PART4
};
