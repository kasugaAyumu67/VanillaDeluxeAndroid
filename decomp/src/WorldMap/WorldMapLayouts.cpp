// ov008
#include "WorldMap/WorldMap.hpp"

// Where the nodes and paths of the eight worlds are, and what stands there. A way out of a node: where to, the path and the
// key; what a node has: its ways out, the stage, the node that the camera looks at as well, its type and flags.

#define LAST_WAY { WorldmapLink::END, 0, 0 }
#define LAST_STEP { WorldmapStep::END, 0 }
#define NO_STAGE WORLDMAP_NO_STAGE

namespace WorldMap {

enum LinkFlag {
    DOWN = DIRECTION_DOWN,
    RIGHT = DIRECTION_RIGHT,
    UP = DIRECTION_UP,
    LEFT = DIRECTION_LEFT,
    OR_A = WorldmapLink::LINK_A_BUTTON,
    BACK = WorldmapLink::LINK_BACKWARDS
};

enum NodeFlag {
    STAR_COINS = WorldmapNode::NODE_HAS_STAR_COINS,
    TOWER = WorldmapNode::NODE_IS_TOWER,
    CASTLE = WorldmapNode::NODE_IS_CASTLE,
    SHOWN = WorldmapNode::NODE_SHOWN,
    NEXT_WORLD = WorldmapNode::NODE_NEXT_WORLD,
    TOWER_2 = WorldmapNode::NODE_IS_TOWER_2,
    FINAL_CASTLE = WorldmapNode::NODE_IS_FINAL_CASTLE,
    RAISES_BRIDGE = WorldmapNode::NODE_RAISES_BRIDGE,
    WALK_THROUGH = WorldmapNode::NODE_WALK_THROUGH
};

enum PathFlag {
    SECRET = WorldmapPath::PATH_SECRET,
    SIGN = WorldmapPath::PATH_HAS_SIGN,
    PIPE = WorldmapPath::PATH_IS_PIPE,
    BOWSER_JR = WorldmapPath::PATH_BOWSER_JR,
    DOUBLE = WorldmapPath::PATH_DOUBLE
};

enum StepFlag {
    ENTERS = WorldmapStep::STEP_ENTERS,
    LEAVES = WorldmapStep::STEP_LEAVES,
    BACKWARDS = WorldmapStep::STEP_BACKWARDS,
    SOUND = WorldmapStep::STEP_SOUND
};

// ---------------------------------------------------------------- world 1

static const WorldmapLink world1Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world1Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, { 17, 21, UP }, LAST_WAY };
static const WorldmapLink world1Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, { 18, 10, DOWN }, LAST_WAY };
static const WorldmapLink world1Links3[] = { { 2, 2, LEFT | BACK }, { 14, 3, RIGHT }, { 8, 11, UP }, LAST_WAY };
static const WorldmapLink world1Links4[] = { { 14, 4, LEFT | BACK }, { 5, 5, RIGHT }, { 9, 12, DOWN }, LAST_WAY };
static const WorldmapLink world1Links5[] = { { 4, 5, LEFT | BACK }, { 15, 6, RIGHT }, { 10, 13, UP }, LAST_WAY };
static const WorldmapLink world1Links6[] = { { 15, 7, LEFT | BACK }, { 16, 8, RIGHT }, { 13, 17, DOWN }, LAST_WAY };
static const WorldmapLink world1Links7[] = { { 16, 9, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world1Links8[] = { { 3, 11, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world1Links9[] = { { 4, 12, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world1Links10[] = { { 5, 13, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world1Links11[] = { { 12, 14, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world1Links12[] = { { 15, 15, UP | BACK }, { 11, 14, LEFT }, { 16, 16, RIGHT }, LAST_WAY };
static const WorldmapLink world1Links13[] = { { 6, 17, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world1Links14[] = {
    { 3, 3, LEFT | BACK }, { 4, 4, RIGHT }, { 18, 22, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world1Links15[] = { { 5, 6, LEFT | BACK }, { 6, 7, UP }, { 12, 15, DOWN }, LAST_WAY };
static const WorldmapLink world1Links16[] = {
    { 6, 8, UP | BACK }, { 12, 16, DOWN | BACK }, { 7, 9, RIGHT }, LAST_WAY
};
static const WorldmapLink world1Links17[] = { { 1, 21, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world1Links18[] = { { 2, 10, LEFT | BACK }, { 14, 22, RIGHT }, LAST_WAY };

static const WorldmapNode world1Nodes[] = {
    { world1Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world1Links1, 0, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world1Links2, 3, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world1Links3, 6, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world1Links4, 14, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world1Links5, 7, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world1Links6, 10, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world1Links7, 17, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world1Links8, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world1Links9, 20, 0, NODE_CANNON, SHOWN, 0 },
    { world1Links10, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world1Links11, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world1Links12, 12, 11, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world1Links13, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world1Links14, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world1Links15, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world1Links16, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world1Links17, 179, 0, NODE_BLUE_TOAD_HOUSE, SHOWN, 0 },
    { world1Links18, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 }
};

static const WorldmapPath world1Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 0, SECRET, 0 }, { 11, 5, SIGN, 0 },
    { 12, 0, SECRET, 0 }, { 13, 5, SIGN, 0 }, { 14, 0, 0, 0 }, { 15, 5, SIGN, 0 }, { 16, 0, 0, 0 },
    { 17, 5, SIGN, 0 }, { 18, 0, BOWSER_JR, 0 }, { 19, 0, BOWSER_JR, 0 }, { 20, 0, BOWSER_JR, 0 },
    { 21, 0, SECRET, 0 }, { 22, 0, SECRET, 0 }
};

static const WorldmapSpawn world1Spawns[WORLDMAP_ACTORS] = {
    { 3, MainSave::WorldmapActor::FLYING_BLOCK },
    { 6, MainSave::WorldmapActor::FLYING_BLOCK }
};

static const WorldmapPoint world1Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -352, 0, 0 },
    { { { 1 }, { 1 } }, { 2, 2 }, -288, 0, 0 },
    { { { 2 }, { 10, 22, 4 } }, { 3, 4 }, -224, 0, 0 },
    { { { 3, 4, 11 }, { 3, 4, 11 } }, { 4, 4 }, -96, 0, 0 },
    { { { 5 }, { 12 } }, { 5, 9 }, 32, 0, 0 },
    { { { 6, 7, 13, 15 }, { 6, 7, 13, 15 } }, { 6, 6 }, 160, 0, 0 },
    { { { 8, 17, 9 }, { 8, 17, 9 } }, { 7, 7 }, 352, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 160, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, 64 },
    { { { 14, 16, 9 }, { 14, 16, 9 } }, { 7, 7 }, 288, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -32, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 480, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -160, 0, 64 }
};

static const WorldmapObject world1Signs[] = {
    { 11, { FX32(-98), 0, FX32(-22) } },
    { 13, { FX32(160), 0, FX32(-22) } },
    { 15, { FX32(288), 0, FX32(24) } },
    { 17, { FX32(352), 0, FX32(-16) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world1Towers[] = {
    { 4, { FX32(32), 0, FX32(-32) } },
    { 7, { FX32(544), 0, FX32(-45) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world1Houses[] = {
    { 0, { FX32(-352), 0, FX32(-33) } },
    { 8, { FX32(-96), 0, FX32(-93) } },
    { 10, { FX32(160), 0, FX32(-93) } },
    { 11, { FX32(224), 0, FX32(35) } },
    { 13, { FX32(416), 0, FX32(-29) } },
    { 17, { FX32(-288), 0, FX32(-93) } },
    { 18, { FX32(-160), 0, FX32(35) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world1RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 19, ENTERS }, LAST_STEP
};
static const WorldmapStep world1RouteTower[] = {
    { 19, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 20, 2 | ENTERS },
    LAST_STEP
};
static const WorldmapStep world1RouteCastle[] = { { 20, 2 | LEAVES | BACKWARDS }, { 18, SOUND }, LAST_STEP };
static const WorldmapStep* const world1Routes[] = { world1RouteStart, world1RouteTower, world1RouteCastle };

// ---------------------------------------------------------------- world 2

static const WorldmapLink world2Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, { 11, 10, UP }, LAST_WAY };
static const WorldmapLink world2Links3[] = { { 2, 2, LEFT | BACK }, { 4, 3, RIGHT }, { 12, 11, DOWN }, LAST_WAY };
static const WorldmapLink world2Links4[] = {
    { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 15, 14, UP }, { 16, 15, DOWN }, LAST_WAY
};
static const WorldmapLink world2Links5[] = { { 4, 4, LEFT | BACK }, { 6, 5, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links6[] = { { 5, 5, LEFT | BACK }, { 7, 6, RIGHT }, { 17, 17, UP }, LAST_WAY };
static const WorldmapLink world2Links7[] = { { 6, 6, LEFT | BACK }, { 8, 7, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, { 18, 18, UP }, LAST_WAY };
static const WorldmapLink world2Links9[] = {
    { 8, 8, LEFT | BACK }, { 10, 9, RIGHT }, { 16, 16, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world2Links10[] = { { 9, 9, LEFT | BACK }, { 19, 19, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world2Links11[] = { { 2, 10, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world2Links12[] = { { 3, 11, UP | BACK }, { 13, 12, LEFT }, { 14, 13, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links13[] = { { 12, 12, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world2Links14[] = { { 12, 13, LEFT | BACK }, { 19, 20, DOWN | OR_A }, LAST_WAY };
static const WorldmapLink world2Links15[] = { { 4, 14, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world2Links16[] = { { 4, 15, LEFT | BACK }, { 9, 16, RIGHT }, LAST_WAY };
static const WorldmapLink world2Links17[] = { { 6, 17, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world2Links18[] = { { 8, 18, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world2Links19[] = { { 10, 19, UP }, { 14, 20, DOWN | OR_A | BACK }, LAST_WAY };

static const WorldmapNode world2Nodes[] = {
    { world2Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world2Links1, 21, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world2Links2, 24, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world2Links3, 26, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world2Links4, 28, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world2Links5, 37, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world2Links6, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world2Links7, 30, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world2Links8, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world2Links9, 32, 0, NODE_LEVEL_6, STAR_COINS | SHOWN, 0 },
    { world2Links10, 40, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world2Links11, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world2Links12, 34, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world2Links13, 43, 0, NODE_CANNON, SHOWN, 0 },
    { world2Links14, NO_STAGE, 0, NODE_PIPE, 0, 0 },
    { world2Links15, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world2Links16, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world2Links17, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world2Links18, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world2Links19, NO_STAGE, 0, NODE_PIPE, 0, 0 }
};

static const WorldmapPath world2Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 5, SIGN, 0 }, { 11, 0, SECRET, 0 },
    { 12, 0, SECRET, 0 }, { 13, 0, SECRET, 0 }, { 14, 5, SIGN, 0 }, { 15, 0, SECRET, 0 }, { 16, 0, SECRET, 0 },
    { 17, 5, SIGN, 0 }, { 18, 5, SIGN, 0 }, { 19, 0, SECRET, 0 }, { 20, 0, PIPE, 0 }, { 21, 0, BOWSER_JR, 0 },
    { 22, 0, BOWSER_JR, 0 }, { 23, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world2Spawns[WORLDMAP_ACTORS] = {
    { 4, MainSave::WorldmapActor::FLYING_BLOCK },
    { 9, MainSave::WorldmapActor::FLYING_BLOCK }
};

static const WorldmapPoint world2Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1 }, { 1 } }, { 2, 2 }, -224, 0, 0 },
    { { { 2, 10 }, { 2, 10 } }, { 3, 3 }, -160, 0, 0 },
    { { { 3 }, { 11 } }, { 4, 12 }, -32, 0, 0 },
    { { { 4, 14 }, { 15, 16 } }, { 5, 9 }, 96, 0, 0 },
    { { { 5, 6, 17 }, { 5, 6, 17 } }, { 7, 7 }, 160, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, 0 },
    { { { 7, 8, 18 }, { 7, 8, 18 } }, { 9, 9 }, 352, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 0 },
    { { { 9 }, { 9 } }, { 10, 10 }, 480, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -160, 0, -64 },
    { { { 13, 19, 20 }, { 12 } }, { 14, 13 }, -32, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 32, 18, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 288, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 18, 64 }
};

static const WorldmapObject world2Signs[] = {
    { 10, { FX32(-160), 0, FX32(-25) } },
    { 14, { FX32(96), 0, FX32(-25) } },
    { 17, { FX32(224), 0, FX32(-25) } },
    { 18, { FX32(416), 0, FX32(-25) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world2Towers[] = {
    { 5, { FX32(160), 0, FX32(-34) } },
    { 10, { FX32(544), 0, FX32(-45) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world2Houses[] = {
    { 0, { FX32(-288), 0, FX32(-31) } },
    { 11, { FX32(-160), 0, FX32(-95) } },
    { 15, { FX32(96), 0, FX32(-95) } },
    { 17, { FX32(224), 0, FX32(-95) } },
    { 16, { FX32(288), 0, FX32(34) } },
    { 18, { FX32(416), 0, FX32(-95) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world2RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 22, ENTERS }, LAST_STEP
};
static const WorldmapStep world2RouteTower[] = {
    { 22, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 23, 2 | ENTERS },
    LAST_STEP
};
static const WorldmapStep world2RouteCastle[] = { { 23, 2 | LEAVES | BACKWARDS }, { 21, SOUND }, LAST_STEP };
static const WorldmapStep* const world2Routes[] = { world2RouteStart, world2RouteTower, world2RouteCastle };

// ---------------------------------------------------------------- world 3

static const WorldmapLink world3Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, UP }, { 11, 10, DOWN }, LAST_WAY };
static const WorldmapLink world3Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links3[] = {
    { 2, 2, UP | BACK }, { 4, 3, RIGHT }, { 11, 12, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world3Links4[] = { { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 13, 13, DOWN }, LAST_WAY };
static const WorldmapLink world3Links5[] = { { 4, 4, LEFT | BACK }, { 7, 5, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links6[] = { LAST_WAY };
static const WorldmapLink world3Links7[] = { { 5, 5, DOWN | BACK }, { 8, 7, RIGHT }, { 14, 15, LEFT }, LAST_WAY };
static const WorldmapLink world3Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, { 17, 19, DOWN }, LAST_WAY };
static const WorldmapLink world3Links9[] = {
    { 8, 8, UP | BACK }, { 10, 9, RIGHT }, { 15, 18, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world3Links10[] = { { 9, 9, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world3Links11[] = { { 1, 10, LEFT | BACK }, { 12, 11, UP }, { 3, 12, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links12[] = { { 11, 11, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world3Links13[] = { { 4, 13, LEFT | BACK }, { 15, 16, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links14[] = { { 7, 15, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world3Links15[] = { { 13, 16, LEFT | BACK }, { 16, 17, UP }, { 9, 18, RIGHT }, LAST_WAY };
static const WorldmapLink world3Links16[] = { { 15, 17, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world3Links17[] = { { 8, 19, LEFT | BACK }, LAST_WAY };

static const WorldmapNode world3Nodes[] = {
    { world3Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world3Links1, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world3Links2, 44, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world3Links3, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world3Links4, 46, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world3Links5, 61, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world3Links6, NO_STAGE, 0, NODE_FORK, 0, 0 },
    { world3Links7, 48, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world3Links8, 58, 0, NODE_GHOST_HOUSE, STAR_COINS | SHOWN, 0 },
    { world3Links9, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world3Links10, 63, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world3Links11, 51, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world3Links12, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world3Links13, 54, 0, NODE_LEVEL_B, STAR_COINS | SHOWN, 0 },
    { world3Links14, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world3Links15, 56, 0, NODE_LEVEL_C, STAR_COINS | SHOWN, 0 },
    { world3Links16, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world3Links17, 65, 0, NODE_CANNON, SHOWN, 0 }
};

static const WorldmapPath world3Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 5, 0, DOUBLE, 0 }, { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 5, SIGN, 0 }, { 10, 0, 0, 0 },
    { 11, 0, 0, 0 }, { 12, 0, SECRET, 0 }, { 12, 0, DOUBLE, 0 }, { 13, 5, SIGN, 0 }, { 14, 0, SECRET, 0 },
    { 15, 5, SIGN, 0 }, { 16, 0, SECRET, 0 }, { 17, 0, SECRET, 0 }, { 18, 0, BOWSER_JR, 0 },
    { 19, 0, BOWSER_JR, 0 }, { 20, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world3Spawns[WORLDMAP_ACTORS] = {
    { 4, MainSave::WorldmapActor::FLYING_BLOCK },
    { 8, MainSave::WorldmapActor::FLYING_BLOCK }
};

static const WorldmapPoint world3Points[] = {
    { { { 1 }, { 1 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1 }, { 1 } }, { 0, 0 }, -224, -17, 0 },
    { { { 2, 3 }, { 2, 3 } }, { 4, 4 }, -160, -17, -65 },
    { { { 0 }, { 0 } }, { 0, 0 }, -32, -17, 0 },
    { { { 4 }, { 13 } }, { 5, 13 }, 32, 0, 0 },
    { { { 5 }, { 5 } }, { 7, 7 }, 96, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 0, 0, 0 },
    { { { 7, 15 }, { 7, 15 } }, { 8, 8 }, 224, -17, -65 },
    { { { 8, 9 }, { 19 } }, { 10, 17 }, 352, 0, -65 },
    { { { 0 }, { 0 } }, { 0, 0 }, 480, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 11, 12, 3 }, { 11, 12, 3 } }, { 4, 4 }, -96, -17, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, 0 },
    { { { 16 }, { 16 } }, { 15, 15 }, 160, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 160, 0, -65 },
    { { { 17, 18, 9 }, { 17, 18, 9 } }, { 10, 10 }, 288, -17, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 0 }
};

static const WorldmapObject world3Signs[] = {
    { 10, { FX32(-222), FX32(-16), FX32(48) } },
    { 15, { FX32(188), 0, FX32(-64) } },
    { 17, { FX32(288), FX32(-16), FX32(41) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world3Towers[] = {
    { 5, { FX32(96), 0, FX32(-32) } },
    { 10, { FX32(544), 0, FX32(-40) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world3Houses[] = {
    { 0, { FX32(-288), 0, FX32(-32) } },
    { 12, { FX32(-96), 0, FX32(-32) } },
    { 14, { FX32(160), 0, FX32(-96) } },
    { 16, { FX32(288), 0, FX32(-32) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world3RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 21, ENTERS }, LAST_STEP
};
static const WorldmapStep world3RouteTower[] = {
    { 21, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 22, 2 | ENTERS },
    LAST_STEP
};
static const WorldmapStep world3RouteCastle[] = { { 22, 2 | LEAVES | BACKWARDS }, { 20, SOUND }, LAST_STEP };
static const WorldmapStep* const world3Routes[] = { world3RouteStart, world3RouteTower, world3RouteCastle };

// ---------------------------------------------------------------- world 4

static const WorldmapLink world4Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world4Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, { 13, 12, DOWN }, LAST_WAY };
static const WorldmapLink world4Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, { 12, 11, UP }, LAST_WAY };
static const WorldmapLink world4Links3[] = { { 2, 2, LEFT | BACK }, { 4, 3, RIGHT }, LAST_WAY };
static const WorldmapLink world4Links4[] = {
    { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 13, 13, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world4Links5[] = { { 4, 4, LEFT | BACK }, { 6, 5, DOWN }, { 14, 14, UP }, LAST_WAY };
static const WorldmapLink world4Links6[] = { { 5, 5, LEFT | BACK }, { 7, 6, UP }, LAST_WAY };
static const WorldmapLink world4Links7[] = {
    { 6, 6, DOWN | BACK }, { 8, 7, RIGHT }, { 14, 16, UP | BACK }, LAST_WAY
};
static const WorldmapLink world4Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, { 16, 17, DOWN }, LAST_WAY };
static const WorldmapLink world4Links9[] = { { 8, 8, LEFT | BACK }, { 10, 9, RIGHT }, { 17, 18, UP }, LAST_WAY };
static const WorldmapLink world4Links10[] = { { 9, 9, LEFT | BACK }, { 11, 10, RIGHT }, { 18, 19, UP }, LAST_WAY };
static const WorldmapLink world4Links11[] = { { 10, 10, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world4Links12[] = { { 2, 11, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world4Links13[] = { { 1, 12, LEFT | BACK }, { 4, 13, RIGHT }, LAST_WAY };
static const WorldmapLink world4Links14[] = { { 5, 14, DOWN | BACK }, { 7, 16, RIGHT }, { 15, 15, LEFT }, LAST_WAY };
static const WorldmapLink world4Links15[] = { { 14, 15, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world4Links16[] = { { 8, 17, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world4Links17[] = { { 9, 18, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world4Links18[] = { { 10, 19, DOWN | BACK }, LAST_WAY };

static const WorldmapNode world4Nodes[] = {
    { world4Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world4Links1, 66, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world4Links2, 67, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world4Links3, 69, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world4Links4, 83, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world4Links5, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world4Links6, 71, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world4Links7, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world4Links8, 80, 0, NODE_GHOST_HOUSE, STAR_COINS | SHOWN, 0 },
    { world4Links9, 73, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world4Links10, 76, 0, NODE_LEVEL_6, STAR_COINS | SHOWN, 0 },
    { world4Links11, 85, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world4Links12, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world4Links13, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world4Links14, 78, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world4Links15, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world4Links16, 87, 0, NODE_CANNON, SHOWN, 0 },
    { world4Links17, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world4Links18, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 }
};

static const WorldmapPath world4Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 0, 0, 0 }, { 11, 5, SIGN, 0 },
    { 12, 0, SECRET, 0 }, { 13, 0, SECRET, 0 }, { 14, 5, SIGN, 0 }, { 15, 5, SIGN, 0 }, { 16, 0, 0, 0 },
    { 17, 0, SECRET, 0 }, { 18, 5, SIGN, 0 }, { 19, 5, SIGN, 0 }, { 20, 0, BOWSER_JR, 0 },
    { 21, 0, BOWSER_JR, 0 }, { 22, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world4Spawns[WORLDMAP_ACTORS] = {
    { 3, MainSave::WorldmapActor::FLYING_BLOCK },
    { 9, MainSave::WorldmapActor::FLYING_BLOCK }
};

static const WorldmapPoint world4Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1 }, { 12, 13 } }, { 2, 4 }, -224, 0, 0 },
    { { { 2, 11 }, { 2, 11 } }, { 3, 3 }, -160, 0, 0 },
    { { { 3 }, { 3 } }, { 4, 4 }, -32, 0, 0 },
    { { { 4, 5, 14 }, { 4, 5, 14 } }, { 6, 6 }, 32, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 160, 0, 0 },
    { { { 6, 7 }, { 6, 7 } }, { 8, 8 }, 224, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, 0 },
    { { { 8 }, { 17 } }, { 9, 16 }, 288, 0, 0 },
    { { { 9, 18 }, { 9, 18 } }, { 10, 10 }, 416, 0, 0 },
    { { { 10, 19 }, { 10, 19 } }, { 11, 11 }, 480, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -160, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, 64 },
    { { { 15, 16, 7 }, { 15, 16, 7 } }, { 8, 8 }, 160, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 352, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 480, 0, -64 }
};

static const WorldmapObject world4Signs[] = {
    { 11, { FX32(-160), 0, FX32(-25) } },
    { 14, { FX32(160), 0, FX32(-25) } },
    { 15, { FX32(128), 0, FX32(-65) } },
    { 18, { FX32(416), 0, FX32(-25) } },
    { 19, { FX32(480), 0, FX32(-25) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world4Towers[] = {
    { 4, { FX32(32), 0, FX32(-34) } },
    { 11, { FX32(544), 0, FX32(-45) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world4Houses[] = {
    { 0, { FX32(-288), 0, FX32(-31) } },
    { 12, { FX32(-160), 0, FX32(-95) } },
    { 13, { FX32(-96), 0, FX32(34) } },
    { 15, { FX32(96), 0, FX32(-95) } },
    { 17, { FX32(416), 0, FX32(-95) } },
    { 18, { FX32(480), 0, FX32(-95) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world4RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 21, ENTERS }, LAST_STEP
};
static const WorldmapStep world4RouteTower[] = {
    { 21, LEAVES | BACKWARDS }, { 4, SOUND }, { 5, 0 }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 },
    { 22, 2 | ENTERS }, LAST_STEP
};
static const WorldmapStep world4RouteCastle[] = { { 22, 2 | LEAVES | BACKWARDS }, { 20, SOUND }, LAST_STEP };
static const WorldmapStep* const world4Routes[] = { world4RouteStart, world4RouteTower, world4RouteCastle };

// ---------------------------------------------------------------- world 5

static const WorldmapLink world5Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world5Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, LAST_WAY };
static const WorldmapLink world5Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, UP }, { 13, 12, DOWN }, LAST_WAY };
static const WorldmapLink world5Links3[] = { { 2, 2, LEFT | BACK }, { 4, 3, RIGHT }, { 12, 11, DOWN }, LAST_WAY };
static const WorldmapLink world5Links4[] = {
    { 3, 3, UP | BACK }, { 5, 4, RIGHT }, { 13, 13, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world5Links5[] = { { 4, 4, LEFT | BACK }, { 6, 5, RIGHT }, { 14, 14, DOWN }, LAST_WAY };
static const WorldmapLink world5Links6[] = { { 5, 5, LEFT | BACK }, { 7, 6, UP }, { 16, 16, DOWN }, LAST_WAY };
static const WorldmapLink world5Links7[] = { { 6, 6, DOWN | BACK }, { 8, 7, RIGHT }, { 15, 15, LEFT }, LAST_WAY };
static const WorldmapLink world5Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, { 20, 21, DOWN }, LAST_WAY };
static const WorldmapLink world5Links9[] = {
    { 8, 8, LEFT | BACK }, { 10, 9, RIGHT }, { 18, 19, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world5Links10[] = { { 9, 9, UP | BACK }, { 11, 10, RIGHT }, { 22, 23, LEFT }, LAST_WAY };
static const WorldmapLink world5Links11[] = { { 10, 10, LEFT | BACK }, { 23, 24, DOWN }, LAST_WAY };
static const WorldmapLink world5Links12[] = { { 3, 11, UP | BACK }, { 15, 25, DOWN | OR_A }, LAST_WAY };
static const WorldmapLink world5Links13[] = { { 2, 12, LEFT | BACK }, { 4, 13, RIGHT }, LAST_WAY };
static const WorldmapLink world5Links14[] = { { 5, 14, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world5Links15[] = { { 7, 15, RIGHT | BACK }, { 12, 25, DOWN | OR_A | BACK }, LAST_WAY };
static const WorldmapLink world5Links16[] = { { 6, 16, LEFT | BACK }, { 17, 17, RIGHT }, { 19, 20, UP }, LAST_WAY };
static const WorldmapLink world5Links17[] = { { 16, 17, LEFT | BACK }, { 18, 18, UP }, { 21, 22, RIGHT }, LAST_WAY };
static const WorldmapLink world5Links18[] = { { 9, 19, UP }, { 17, 18, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world5Links19[] = { { 16, 20, DOWN | BACK }, { 23, 26, DOWN | OR_A }, LAST_WAY };
static const WorldmapLink world5Links20[] = { { 8, 21, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world5Links21[] = { { 17, 22, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world5Links22[] = { { 10, 23, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world5Links23[] = { { 11, 24, UP | BACK }, { 19, 26, DOWN | OR_A | BACK }, LAST_WAY };

static const WorldmapNode world5Nodes[] = {
    { world5Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world5Links1, 88, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world5Links2, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world5Links3, 89, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world5Links4, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world5Links5, 102, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world5Links6, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world5Links7, 91, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world5Links8, 99, 0, NODE_GHOST_HOUSE, STAR_COINS | SHOWN, 0 },
    { world5Links9, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world5Links10, 93, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world5Links11, 104, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world5Links12, NO_STAGE, 0, NODE_PIPE, 0, 0 },
    { world5Links13, 94, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world5Links14, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world5Links15, NO_STAGE, 0, NODE_PIPE, 0, 0 },
    { world5Links16, 96, 0, NODE_LEVEL_B, STAR_COINS | SHOWN, 0 },
    { world5Links17, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world5Links18, 97, 0, NODE_LEVEL_C, STAR_COINS | SHOWN, 0 },
    { world5Links19, NO_STAGE, 0, NODE_PIPE, 0, 0 },
    { world5Links20, 106, 0, NODE_CANNON, SHOWN, 0 },
    { world5Links21, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world5Links22, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world5Links23, NO_STAGE, 0, NODE_PIPE, 0, 0 }
};

static const WorldmapPath world5Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 0, 0, 0 }, { 11, 0, SECRET, 0 },
    { 12, 5, SIGN, 0 }, { 13, 0, 0, 0 }, { 14, 5, SIGN, 0 }, { 15, 0, SECRET, 0 }, { 16, 5, SIGN, 0 },
    { 17, 0, 0, 0 }, { 18, 0, 0, 0 }, { 19, 0, 0, 0 }, { 20, 0, SECRET, 0 }, { 21, 0, SECRET, 0 },
    { 22, 5, SIGN, 0 }, { 23, 5, SIGN, 0 }, { 24, 0, SECRET, 0 }, { 25, 0, PIPE, 0 }, { 26, 0, PIPE, 0 },
    { 27, 0, BOWSER_JR, 0 }, { 28, 0, BOWSER_JR, 0 }, { 29, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world5Spawns[WORLDMAP_ACTORS] = {
    { 5, MainSave::WorldmapActor::FLYING_BLOCK },
    { 10, MainSave::WorldmapActor::HAMMER_BRO }
};

static const WorldmapPoint world5Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1, 2, 12 }, { 1, 2, 12 } }, { 3, 3 }, -224, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -160, 0, 0 },
    { { { 3, 4 }, { 11, 25, 15 } }, { 5, 12 }, -96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -32, 0, 0 },
    { { { 5, 14, 6, 16 }, { 0 } }, { 7, 7 }, 32, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 160, 0, 0 },
    { { { 7 }, { 0 } }, { 8, 8 }, 160, 0, -64 },
    { { { 8, 9 }, { 21 } }, { 10, 20 }, 352, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, -65 },
    { { { 10, 23 }, { 0 } }, { 11, 11 }, 608, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 672, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 18, 0 },
    { { { 13, 4 }, { 0 } }, { 5, 5 }, -96, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 18, -65 },
    { { { 17, 18, 22 }, { 20, 26, 24 } }, { 18, 19 }, 224, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 64 },
    { { { 19, 9 }, { 0 } }, { 10, 10 }, 416, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 18, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 480, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 672, 18, 64 }
};

static const WorldmapObject world5Signs[] = {
    { 12, { FX32(-160), 0, FX32(50) } },
    { 14, { FX32(32), 0, FX32(50) } },
    { 16, { FX32(160), 0, FX32(50) } },
    { 22, { FX32(448), 0, FX32(62) } },
    { 23, { FX32(576), 0, FX32(-2) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world5Towers[] = {
    { 5, { FX32(32), 0, FX32(-34) } },
    { 11, { FX32(672), 0, FX32(-45) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world5Houses[] = {
    { 0, { FX32(-288), 0, FX32(-31) } },
    { 14, { FX32(96), 0, FX32(34) } },
    { 21, { FX32(480), 0, FX32(34) } },
    { 22, { FX32(544), 0, FX32(-31) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world5RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 28, ENTERS }, LAST_STEP
};
static const WorldmapStep world5RouteTower[] = {
    { 28, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 },
    { 29, 2 | ENTERS }, LAST_STEP
};
static const WorldmapStep world5RouteCastle[] = { { 29, 2 | LEAVES | BACKWARDS }, { 27, SOUND }, LAST_STEP };
static const WorldmapStep* const world5Routes[] = { world5RouteStart, world5RouteTower, world5RouteCastle };

// ---------------------------------------------------------------- world 6

static const WorldmapLink world6Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world6Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, UP }, { 13, 12, DOWN }, LAST_WAY };
static const WorldmapLink world6Links2[] = { { 1, 1, DOWN | BACK }, { 3, 2, RIGHT }, LAST_WAY };
static const WorldmapLink world6Links3[] = {
    { 2, 2, UP | BACK }, { 4, 3, RIGHT }, { 13, 14, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world6Links4[] = { { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 15, 15, UP }, LAST_WAY };
static const WorldmapLink world6Links5[] = { { 4, 4, LEFT | BACK }, { 6, 5, RIGHT }, LAST_WAY };
static const WorldmapLink world6Links6[] = { { 5, 5, LEFT | BACK }, { 7, 6, RIGHT }, { 17, 17, UP }, LAST_WAY };
static const WorldmapLink world6Links7[] = { { 6, 6, LEFT | BACK }, { 8, 7, RIGHT }, { 18, 18, UP }, LAST_WAY };
static const WorldmapLink world6Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, LAST_WAY };
static const WorldmapLink world6Links9[] = { { 8, 8, LEFT | BACK }, { 10, 9, UP }, { 19, 19, DOWN }, LAST_WAY };
static const WorldmapLink world6Links10[] = { { 9, 9, DOWN | BACK }, { 11, 10, RIGHT }, LAST_WAY };
static const WorldmapLink world6Links11[] = {
    { 10, 10, UP | BACK }, { 12, 11, RIGHT }, { 19, 21, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world6Links12[] = { { 11, 11, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world6Links13[] = { { 1, 12, LEFT | BACK }, { 3, 14, RIGHT }, { 14, 13, UP }, LAST_WAY };
static const WorldmapLink world6Links14[] = { { 13, 13, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world6Links15[] = { { 4, 15, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world6Links16[] = { { 5, 16, UP | BACK }, LAST_WAY };
static const WorldmapLink world6Links17[] = { { 6, 17, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world6Links18[] = { { 7, 18, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world6Links19[] = { { 9, 19, LEFT | BACK }, { 11, 21, RIGHT }, { 20, 20, UP }, LAST_WAY };
static const WorldmapLink world6Links20[] = { { 19, 20, DOWN | BACK }, LAST_WAY };

static const WorldmapNode world6Nodes[] = {
    { world6Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world6Links1, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world6Links2, 107, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world6Links3, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world6Links4, 109, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world6Links5, 122, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world6Links6, 111, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world6Links7, 113, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world6Links8, 124, 0, NODE_TOWER_2, STAR_COINS | SHOWN | TOWER_2, 0 },
    { world6Links9, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world6Links10, 114, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world6Links11, 116, 0, NODE_LEVEL_6, STAR_COINS | SHOWN, 0 },
    { world6Links12, 126, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world6Links13, 119, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world6Links14, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world6Links15, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world6Links16, 128, 0, NODE_FORK, 0, 0 },
    { world6Links17, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world6Links18, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world6Links19, 121, 0, NODE_LEVEL_B, STAR_COINS | SHOWN, 0 },
    { world6Links20, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 }
};

static const WorldmapPath world6Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 0, 0, 0 }, { 11, 0, 0, 0 },
    { 12, 5, SIGN, 0 }, { 13, 0, 0, 0 }, { 14, 0, 0, 0 }, { 15, 5, SIGN, 0 }, { 15, 0, DOUBLE, 0 },
    { 16, 5, SIGN, 0 }, { 17, 5, SIGN, 0 }, { 18, 5, SIGN, 0 }, { 19, 0, 0, 0 }, { 20, 0, 0, 0 },
    { 21, 0, BOWSER_JR, 0 }, { 22, 0, BOWSER_JR, 0 }, { 23, 0, BOWSER_JR, 0 }, { 24, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world6Spawns[WORLDMAP_ACTORS] = {
    { 8, MainSave::WorldmapActor::FLYING_BLOCK },
    { 10, MainSave::WorldmapActor::HAMMER_BRO }
};

static const WorldmapPoint world6Points[] = {
    { { { 1 }, { 1 } }, { 0, 0 }, -288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -224, 0, 0 },
    { { { 2, 3 }, { 2, 3 } }, { 4, 4 }, -224, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, 0 },
    { { { 4, 15 }, { 4, 15 } }, { 5, 5 }, -32, 0, 0 },
    { { { 5 }, { 5 } }, { 6, 6 }, 32, 0, 0 },
    { { { 6, 17 }, { 6, 17 } }, { 7, 7 }, 96, 0, 0 },
    { { { 7, 18 }, { 7, 18 } }, { 8, 8 }, 224, 0, 0 },
    { { { 8, 9, 19 }, { 8, 9, 19 } }, { 10, 10 }, 288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 352, 0, 0 },
    { { { 10 }, { 10 } }, { 11, 11 }, 352, 0, -64 },
    { { { 11 }, { 11 } }, { 12, 12 }, 480, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, 0 },
    { { { 13, 14, 3 }, { 13, 14, 3 } }, { 4, 4 }, -160, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -160, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -32, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 0, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, -64 },
    { { { 20, 21 }, { 20, 21 } }, { 11, 11 }, 416, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 0 }
};

static const WorldmapObject world6Signs[] = {
    { 12, { FX32(-224), 0, FX32(50) } },
    { 15, { FX32(-32), 0, FX32(-35) } },
    { 17, { FX32(96), 0, FX32(-25) } },
    { 18, { FX32(224), 0, FX32(-25) } },
    { 19, { FX32(352), 0, FX32(50) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world6Towers[] = {
    { 5, { FX32(32), 0, FX32(-34) } },
    { 8, { FX32(288), 0, FX32(-34) } },
    { 12, { FX32(544), 0, FX32(-45) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world6Houses[] = {
    { 0, { FX32(-288), 0, FX32(-31) } },
    { 14, { FX32(-160), 0, FX32(-31) } },
    { 15, { FX32(-32), 0, FX32(-95) } },
    { 17, { FX32(96), 0, FX32(-95) } },
    { 18, { FX32(224), 0, FX32(-95) } },
    { 20, { FX32(416), 0, FX32(-31) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world6RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 23, ENTERS }, LAST_STEP
};
static const WorldmapStep world6RouteTower[] = {
    { 23, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 24, 1 | ENTERS }, LAST_STEP
};
static const WorldmapStep world6RouteCastle[] = { { 25, 2 | LEAVES | BACKWARDS }, { 22, SOUND }, LAST_STEP };
static const WorldmapStep world6RouteTower2[] = {
    { 24, 1 | LEAVES | BACKWARDS }, { 8, SOUND }, { 9, 0 }, { 10, 0 }, { 11, 0 }, { 25, 2 | ENTERS }, LAST_STEP
};
static const WorldmapStep* const world6Routes[] = {
    world6RouteStart, world6RouteTower, world6RouteCastle, world6RouteTower2
};

// ---------------------------------------------------------------- world 7

static const WorldmapLink world7Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world7Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, { 11, 10, UP }, LAST_WAY };
static const WorldmapLink world7Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, { 14, 13, DOWN }, LAST_WAY };
static const WorldmapLink world7Links3[] = { { 2, 2, LEFT | BACK }, { 4, 3, RIGHT }, { 12, 11, UP }, LAST_WAY };
static const WorldmapLink world7Links4[] = { { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 13, 12, UP }, LAST_WAY };
static const WorldmapLink world7Links5[] = {
    { 4, 4, LEFT | BACK }, { 6, 5, RIGHT }, { 14, 14, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world7Links6[] = {
    { 5, 5, LEFT | BACK }, { 7, 6, RIGHT }, { 15, 15, UP }, { 16, 17, DOWN }, LAST_WAY
};
static const WorldmapLink world7Links7[] = {
    { 6, 6, LEFT | BACK }, { 8, 7, RIGHT }, { 16, 18, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world7Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, LAST_WAY };
static const WorldmapLink world7Links9[] = {
    { 8, 8, LEFT | BACK }, { 10, 9, RIGHT }, { 15, 16, UP | BACK }, { 17, 20, DOWN | BACK }, LAST_WAY
};
static const WorldmapLink world7Links10[] = { { 9, 9, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world7Links11[] = { { 1, 10, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world7Links12[] = { { 3, 11, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world7Links13[] = { { 4, 12, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world7Links14[] = { { 2, 13, LEFT | BACK }, { 5, 14, RIGHT }, LAST_WAY };
static const WorldmapLink world7Links15[] = { { 6, 15, LEFT | BACK }, { 9, 16, RIGHT }, LAST_WAY };
static const WorldmapLink world7Links16[] = { { 6, 17, LEFT | BACK }, { 17, 19, RIGHT }, { 7, 18, UP }, LAST_WAY };
static const WorldmapLink world7Links17[] = { { 16, 19, LEFT | BACK }, { 9, 20, RIGHT }, LAST_WAY };

static const WorldmapNode world7Nodes[] = {
    { world7Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world7Links1, 129, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world7Links2, 144, 0, NODE_GHOST_HOUSE, STAR_COINS | SHOWN, 0 },
    { world7Links3, 130, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world7Links4, 132, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world7Links5, 147, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world7Links6, 134, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world7Links7, 135, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world7Links8, 142, 0, NODE_LEVEL_A, STAR_COINS | SHOWN, 0 },
    { world7Links9, NO_STAGE, 0, NODE_FORK, WALK_THROUGH, 0 },
    { world7Links10, 149, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | NEXT_WORLD, 0 },
    { world7Links11, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world7Links12, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world7Links13, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world7Links14, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world7Links15, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world7Links16, 138, 0, NODE_LEVEL_6, STAR_COINS | SHOWN, 0 },
    { world7Links17, 141, 0, NODE_LEVEL_7, STAR_COINS | SHOWN, 0 }
};

static const WorldmapPath world7Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, 0, 0 }, { 7, 0, SECRET, 0 }, { 8, 0, SECRET, 0 }, { 9, 0, 0, 0 }, { 10, 5, SIGN, 0 },
    { 11, 5, SIGN, 0 }, { 12, 5, SIGN, 0 }, { 13, 0, SECRET, 0 }, { 14, 0, SECRET, 0 }, { 15, 0, SECRET, 0 },
    { 16, 0, SECRET, 0 }, { 17, 0, 0, 0 }, { 18, 0, 0, 0 }, { 19, 0, SECRET, 0 }, { 20, 0, SECRET, 0 },
    { 21, 0, BOWSER_JR, 0 }, { 22, 0, BOWSER_JR, 0 }, { 23, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world7Spawns[WORLDMAP_ACTORS] = {
    { 3, MainSave::WorldmapActor::FLYING_BLOCK },
    { 7, MainSave::WorldmapActor::HAMMER_BRO }
};

static const WorldmapPoint world7Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1, 10 }, { 1, 10 } }, { 2, 2 }, -224, 0, 0 },
    { { { 2 }, { 13, 14 } }, { 3, 5 }, -160, 0, 0 },
    { { { 3, 11 }, { 3, 11 } }, { 4, 4 }, -96, 0, 0 },
    { { { 4, 12 }, { 4, 12 } }, { 5, 5 }, -32, 0, 0 },
    { { { 5 }, { 5 } }, { 6, 6 }, 96, 0, 0 },
    { { { 6 }, { 15, 16, 9 } }, { 7, 10 }, 160, 0, 0 },
    { { { 18 }, { 7 } }, { 16, 8 }, 224, 0, 0 },
    { { { 8, 9 }, { 8, 9 } }, { 10, 10 }, 288, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 352, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 416, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -224, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, -32, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 32, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 224, 0, -64 },
    { { { 17 }, { 19 } }, { 6, 17 }, 224, 0, 64 },
    { { { 20, 9 }, { 20, 9 } }, { 10, 10 }, 288, 0, 64 }
};

static const WorldmapObject world7Signs[] = {
    { 10, { FX32(-224), 0, FX32(-22) } },
    { 11, { FX32(-96), 0, FX32(-22) } },
    { 12, { FX32(-32), 0, FX32(-36) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world7Towers[] = {
    { 5, { FX32(96), 0, FX32(-32) } },
    { 10, { FX32(416), 0, FX32(-48) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world7Houses[] = {
    { 0, { FX32(-288), 0, FX32(-28) } },
    { 11, { FX32(-224), 0, FX32(-92) } },
    { 12, { FX32(-96), 0, FX32(-92) } },
    { 13, { FX32(-32), 0, FX32(-92) } },
    { 14, { FX32(32), 0, FX32(36) } },
    { 15, { FX32(224), 0, FX32(-92) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world7RouteStart[] = {
    { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 22, ENTERS }, LAST_STEP
};
static const WorldmapStep world7RouteTower[] = {
    { 22, LEAVES | BACKWARDS }, { 5, SOUND }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 23, 2 | ENTERS },
    LAST_STEP
};
static const WorldmapStep world7RouteCastle[] = { { 23, 2 | LEAVES | BACKWARDS }, { 21, SOUND }, LAST_STEP };
static const WorldmapStep* const world7Routes[] = { world7RouteStart, world7RouteTower, world7RouteCastle };

// ---------------------------------------------------------------- world 8

static const WorldmapLink world8Links0[] = { { 1, 0, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links1[] = { { 0, 0, LEFT | BACK }, { 2, 1, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links2[] = { { 1, 1, LEFT | BACK }, { 3, 2, RIGHT }, { 16, 15, UP }, LAST_WAY };
static const WorldmapLink world8Links3[] = { { 2, 2, LEFT | BACK }, { 4, 3, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links4[] = { { 3, 3, LEFT | BACK }, { 5, 4, RIGHT }, { 17, 16, UP }, LAST_WAY };
static const WorldmapLink world8Links5[] = { { 4, 4, LEFT | BACK }, { 6, 5, RIGHT }, { 13, 12, DOWN }, LAST_WAY };
static const WorldmapLink world8Links6[] = { { 5, 5, LEFT | BACK }, { 7, 6, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links7[] = { { 6, 6, LEFT | BACK }, { 8, 7, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links8[] = { { 7, 7, LEFT | BACK }, { 9, 8, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links9[] = { { 8, 8, LEFT | BACK }, { 10, 9, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links10[] = { { 9, 9, LEFT | BACK }, { 11, 10, RIGHT }, LAST_WAY };
static const WorldmapLink world8Links11[] = { { 10, 10, LEFT | BACK }, { 12, 11, DOWN }, LAST_WAY };
static const WorldmapLink world8Links12[] = { { 11, 11, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world8Links13[] = { { 5, 12, RIGHT | BACK }, LAST_WAY };
static const WorldmapLink world8Links14[] = { { 7, 13, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world8Links15[] = { { 9, 14, UP | BACK }, LAST_WAY };
static const WorldmapLink world8Links16[] = { { 2, 15, LEFT | BACK }, LAST_WAY };
static const WorldmapLink world8Links17[] = { { 4, 16, DOWN | BACK }, LAST_WAY };
static const WorldmapLink world8Links18[] = { { 11, 17, LEFT | BACK }, LAST_WAY };

static const WorldmapNode world8Nodes[] = {
    { world8Links0, NO_STAGE, 0, NODE_ARROW, SHOWN, 0 },
    { world8Links1, 151, 0, NODE_LEVEL_1, STAR_COINS | SHOWN, 0 },
    { world8Links2, 153, 0, NODE_LEVEL_2, STAR_COINS | SHOWN, 0 },
    { world8Links3, 167, 0, NODE_TOWER, STAR_COINS | TOWER | SHOWN, 0 },
    { world8Links4, 156, 0, NODE_LEVEL_3, STAR_COINS | SHOWN, 0 },
    { world8Links5, 158, 0, NODE_LEVEL_4, STAR_COINS | SHOWN, 0 },
    { world8Links6, 171, 0, NODE_CASTLE, STAR_COINS | CASTLE | SHOWN | RAISES_BRIDGE, 0 },
    { world8Links7, 160, 0, NODE_LEVEL_5, STAR_COINS | SHOWN, 0 },
    { world8Links8, 162, 0, NODE_LEVEL_6, STAR_COINS | SHOWN, 0 },
    { world8Links9, 164, 0, NODE_LEVEL_7, STAR_COINS | SHOWN, 0 },
    { world8Links10, 165, 0, NODE_LEVEL_8, STAR_COINS | SHOWN, 0 },
    { world8Links11, 169, 0, NODE_TOWER_2, STAR_COINS | SHOWN | TOWER_2, 0 },
    { world8Links12, 173, 0, NODE_FINAL_CASTLE, STAR_COINS | SHOWN | NEXT_WORLD | FINAL_CASTLE, 0 },
    { world8Links13, 176, 0, NODE_GREEN_TOAD_HOUSE, SHOWN, 0 },
    { world8Links14, 177, 0, NODE_FORK, 0, 0 },
    { world8Links15, 178, 0, NODE_FORK, 0, 0 },
    { world8Links16, 178, 0, NODE_YELLOW_TOAD_HOUSE, SHOWN, 0 },
    { world8Links17, 177, 0, NODE_RED_TOAD_HOUSE, SHOWN, 0 },
    { world8Links18, 176, 0, NODE_FORK, 0, 0 }
};

static const WorldmapPath world8Paths[] = {
    { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { 2, 0, 0, 0 }, { 3, 0, 0, 0 }, { 4, 0, 0, 0 }, { 5, 0, 0, 0 },
    { 6, 0, SECRET, 0 }, { 7, 0, 0, 0 }, { 8, 0, 0, 0 }, { 9, 0, 0, 0 }, { 10, 0, 0, 0 }, { 11, 0, 0, 0 },
    { 12, 5, SIGN, 0 }, { 12, 0, DOUBLE, 0 }, { 12, 0, DOUBLE, 0 }, { 13, 5, SIGN, 0 }, { 14, 5, SIGN, 0 },
    { 14, 0, DOUBLE, 0 }, { 15, 0, BOWSER_JR, 0 }, { 16, 0, BOWSER_JR, 0 }, { 17, 0, BOWSER_JR, 0 },
    { 18, 0, BOWSER_JR, 0 }
};

static const WorldmapSpawn world8Spawns[WORLDMAP_ACTORS] = {
    { 2, MainSave::WorldmapActor::FLYING_BLOCK },
    { 5, MainSave::WorldmapActor::HAMMER_BRO }
};

static const WorldmapPoint world8Points[] = {
    { { { 0 }, { 0 } }, { 0, 0 }, -288, 0, 0 },
    { { { 1 }, { 1 } }, { 2, 2 }, -224, 0, 0 },
    { { { 2, 15 }, { 2, 15 } }, { 3, 3 }, -160, 0, 0 },
    { { { 3 }, { 3 } }, { 4, 4 }, -32, 0, 0 },
    { { { 4, 16 }, { 4, 16 } }, { 5, 5 }, 32, 0, 0 },
    { { { 5, 12 }, { 5, 12 } }, { 6, 6 }, 160, 0, 0 },
    { { { 6 }, { 6 } }, { 7, 7 }, 224, 0, 0 },
    { { { 7, 13 }, { 7, 13 } }, { 8, 8 }, 544, 0, 0 },
    { { { 8 }, { 8 } }, { 9, 9 }, 608, 0, 0 },
    { { { 9 }, { 9 } }, { 10, 10 }, 672, 0, 0 },
    { { { 10 }, { 10 } }, { 11, 11 }, 736, 0, 0 },
    { { { 11, 17 }, { 11, 17 } }, { 12, 12 }, 800, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 1056, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, 96, 0, 64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 544, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 0, 0, 0 },
    { { { 0 }, { 0 } }, { 0, 0 }, -96, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 32, 0, -64 },
    { { { 0 }, { 0 } }, { 0, 0 }, 864, 0, 64 }
};

static const WorldmapObject world8Signs[] = {
    { 12, { FX32(160), 0, FX32(40) } },
    { 15, { FX32(-160), 0, FX32(-22) } },
    { 16, { FX32(32), 0, FX32(-22) } },
    { 0, { 0, 0, 0 } }
};

static const WorldmapObject world8Towers[] = {
    { 3, { FX32(-32), 0, FX32(-32) } },
    { 11, { FX32(800), 0, FX32(-32) } },
    { 6, { FX32(224), 0, FX32(-48) } },
    { 12, { FX32(1056), 0, 0 } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapObject world8Houses[] = {
    { 0, { FX32(-288), 0, FX32(-28) } },
    { 13, { FX32(96), 0, FX32(36) } },
    { 16, { FX32(-96), 0, FX32(-92) } },
    { 17, { FX32(32), 0, FX32(-92) } },
    { -1, { 0, 0, 0 } }
};

static const WorldmapStep world8RouteStart[] = { { 0, 0 }, { 1, SOUND }, { 2, 0 }, { 18, ENTERS }, LAST_STEP };
static const WorldmapStep world8RouteTower[] = {
    { 18, LEAVES | BACKWARDS }, { 3, SOUND }, { 4, 0 }, { 5, 0 }, { 19, 2 | ENTERS }, LAST_STEP
};
static const WorldmapStep world8RouteCastle[] = {
    { 19, 2 | LEAVES | BACKWARDS }, { 6, SOUND }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 0 }, { 20, 1 | ENTERS },
    LAST_STEP
};
static const WorldmapStep world8RouteTower2[] = {
    { 20, 1 | LEAVES | BACKWARDS }, { 11, SOUND }, { 21, 3 | ENTERS }, LAST_STEP
};
static const WorldmapStep world8RouteFinalCastle[] = { { 21, 3 | LEAVES | BACKWARDS }, { 11, SOUND }, LAST_STEP };
static const WorldmapStep* const world8Routes[] = {
    world8RouteStart, world8RouteTower, world8RouteCastle, world8RouteTower2, world8RouteFinalCastle
};

// ----------------------------------------------------------------

#define WORLD(name) \
    { \
        name##Nodes, name##Paths, name##Spawns, name##Points, name##Signs, name##Towers, name##Houses, name##Routes, \
        sizeof(name##Nodes) / sizeof(WorldmapNode), sizeof(name##Paths) / sizeof(WorldmapPath), 0 \
    }

extern const WorldInfo worlds[8] = {
    WORLD(world1),
    WORLD(world2),
    WORLD(world3),
    WORLD(world4),
    WORLD(world5),
    WORLD(world6),
    WORLD(world7),
    WORLD(world8)
};

}
