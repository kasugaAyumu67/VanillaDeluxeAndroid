// ov008
#include "WorldMap/WorldOverview.hpp"

// What the lower screen shows of each world: where the nodes are, and which tiles stop covering the paths.

#define PATH(number) (1 << (number))
#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

#define NOWHERE { -9, -13 }                     // a node that isn't on this screen

typedef WorldOverview::Paths::Tile Tile;
typedef WorldOverview::Paths::Piece Piece;
typedef WorldOverview::Paths::PieceList PieceList;

namespace OverviewTables {

extern const Vec2s world1Nodes[] = {
    { 11, 55 }, { 31, 55 }, { 51, 55 }, { 71, 55 }, { 103, 55 }, { 131, 55 }, { 175, 35 }, { 223, 55 },
    { 71, 35 }, { 119, 75 }, { 131, 35 }, { 143, 75 }, { 159, 75 }, { 187, 55 }, { 87, 55 }, { 159, 55 },
    { 203, 55 }, { 31, 35 }, { 63, 75 }
};

extern const Vec2s world2Nodes[] = {
    { 11, 55 }, { 31, 55 }, { 51, 55 }, { 75, 55 }, { 111, 55 }, { 131, 55 }, { 151, 55 }, { 167, 55 },
    { 183, 55 }, { 199, 55 }, { 223, 55 }, { 51, 35 }, { 75, 75 }, { 55, 75 }, { 95, 75 }, { 111, 35 },
    { 159, 75 }, { 151, 35 }, { 183, 35 }, { 223, 75 }
};

extern const Vec2s world3Nodes[] = {
    { 11, 55 }, { 31, 55 }, { 43, 35 }, { 67, 55 }, { 87, 55 }, { 107, 55 }, NOWHERE, { 139, 35 }, { 171, 35 },
    { 203, 55 }, { 223, 55 }, { 51, 75 }, { 51, 55 }, { 119, 75 }, { 119, 35 }, { 155, 75 }, { 155, 55 },
    { 187, 55 }
};

extern const Vec2s world4Nodes[] = {
    { 11, 55 }, { 31, 55 }, { 51, 55 }, { 71, 55 }, { 91, 55 }, { 119, 55 }, { 135, 75 }, { 135, 55 },
    { 155, 55 }, { 179, 55 }, { 199, 55 }, { 223, 55 }, { 51, 35 }, { 63, 75 }, { 119, 35 }, { 99, 35 },
    { 171, 75 }, { 179, 35 }, { 199, 35 }
};

extern const Vec2s world5Nodes[] = {
    { 11, 55 }, { 27, 55 }, { 43, 55 }, { 59, 35 }, { 75, 55 }, { 91, 55 }, { 115, 55 }, { 115, 35 },
    { 155, 35 }, { 171, 35 }, { 203, 55 }, { 223, 55 }, { 59, 55 }, { 59, 75 }, { 99, 75 }, { 99, 35 },
    { 131, 75 }, { 171, 75 }, { 171, 55 }, { 131, 55 }, { 147, 55 }, { 183, 75 }, { 187, 55 }, { 223, 75 }
};

extern const Vec2s world6Nodes[] = {
    { 11, 55 }, { 27, 55 }, { 27, 35 }, { 59, 55 }, { 75, 55 }, { 95, 55 }, { 115, 55 }, { 135, 55 },
    { 155, 55 }, { 171, 55 }, { 171, 35 }, { 203, 55 }, { 223, 55 }, { 43, 75 }, { 43, 55 }, { 75, 35 },
    NOWHERE, { 115, 35 }, { 135, 35 }, { 187, 75 }, { 187, 55 }
};

extern const Vec2s world7Nodes[] = {
    { 11, 55 }, { 31, 55 }, { 51, 55 }, { 71, 55 }, { 95, 55 }, { 123, 55 }, { 147, 55 }, { 167, 55 },
    { 187, 55 }, { 203, 55 }, { 223, 55 }, { 31, 35 }, { 71, 35 }, { 95, 35 }, { 107, 75 }, { 167, 35 },
    { 167, 75 }, { 187, 75 }
};

extern const Vec2s world8Nodes[] = {
    { 27, 55 }, { 51, 55 }, { 75, 55 }, { 111, 55 }, { 143, 55 }, { 179, 55 }, { 207, 55 }, NOWHERE, NOWHERE,
    NOWHERE, NOWHERE, NOWHERE, NOWHERE, { 163, 75 }, NOWHERE, NOWHERE, { 91, 35 }, { 143, 35 }, NOWHERE
};

extern const Vec2s world8AfterNodes[] = {
    { 11, 55 }, { 27, 55 }, { 43, 55 }, { 59, 55 }, { 75, 55 }, { 91, 55 }, { 111, 55 }, { 131, 55 },
    { 147, 55 }, { 163, 55 }, { 179, 55 }, { 199, 55 }, { 223, 55 }, { 83, 75 }, NOWHERE, NOWHERE, { 51, 35 },
    { 75, 35 }
};

extern const Tile world1Path11Tiles[] = {
    { 0xA9, 0 }, { 0xAA, 0 }, { 0xC9, 0 }, { 0xCA, 0 }, { 0xE9, 0 }, { 0xEA, 0 }, { 0x109, 0 }, { 0x10A, 0 }
};
extern const Piece world1Path11 = { PATH(11), world1Path11Tiles, COUNT(world1Path11Tiles) };

extern const Tile world1Path10Tiles[] = {
    { 0x107, 0 }, { 0x10B, 0 }, { 0x10C, 0 }, { 0x127, 0 }, { 0x12B, 0 }, { 0x12C, 0 }, { 0x147, 0 },
    { 0x148, 0 }, { 0x149, 0 }, { 0x14A, 0 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x167, 0 }, { 0x168, 0 },
    { 0x169, 0 }, { 0x16A, 0 }, { 0x16B, 0 }, { 0x16C, 0 }, { 0x187, 0 }, { 0x188, 0 }, { 0x189, 0 },
    { 0x18A, 0 }, { 0x18B, 0 }, { 0x18C, 0 }
};
extern const Piece world1Path10 = { PATH(10), world1Path10Tiles, COUNT(world1Path10Tiles) };

extern const Tile world1Path12Tiles[] = {
    { 0x12D, 0 }, { 0x12E, 0 }, { 0x14D, 0 }, { 0x14E, 0 }, { 0x14F, 0 }, { 0x150, 0 }, { 0x16D, 0 },
    { 0x16E, 0 }, { 0x16F, 0 }, { 0x170, 0 }
};
extern const Piece world1Path12 = { PATH(12), world1Path12Tiles, COUNT(world1Path12Tiles) };

extern const Tile world1Path13Tiles[] = {
    { 0xB1, 0 }, { 0xD1, 0 }, { 0xF1, 0 }, { 0x111, 0 }
};
extern const Piece world1Path13 = { PATH(13), world1Path13Tiles, COUNT(world1Path13Tiles) };

extern const Tile world1Path15Tiles[] = {
    { 0x114, 0 }, { 0x115, 0 }, { 0x134, 0 }, { 0x135, 0 }, { 0x154, 0 }, { 0x155, 0 }, { 0x174, 0 },
    { 0x175, 0 }
};
extern const Piece world1Path15 = { PATH(15), world1Path15Tiles, COUNT(world1Path15Tiles) };

extern const Tile world1Path17Tiles[] = {
    { 0xB6, 0 }, { 0xB7, 0 }, { 0xD6, 0 }, { 0xD7, 0 }, { 0xF6, 0 }, { 0xF7, 0 }, { 0x116, 0 }, { 0x117, 0 },
    { 0x118, 0 }
};
extern const Piece world1Path17 = { PATH(17), world1Path17Tiles, COUNT(world1Path17Tiles) };

extern const Tile world1Path21Tiles[] = {
    { 0xA4, 0 }, { 0xA5, 0 }, { 0xC4, 0 }, { 0xC5, 0 }, { 0xE4, 0 }, { 0xE5, 0 }, { 0x104, 0 }, { 0x105, 0 }
};
extern const Piece world1Path21 = { PATH(21), world1Path21Tiles, COUNT(world1Path21Tiles) };

extern const Piece* const world1Pieces[] = {
    &world1Path11, &world1Path10, &world1Path12, &world1Path13, &world1Path15, &world1Path17, &world1Path21
};
extern const PieceList world1 = { world1Pieces, COUNT(world1Pieces) };

extern const Tile world2Path10Tiles[] = {
    { 0xA7, 0 }, { 0xC7, 0 }, { 0xE7, 0 }, { 0x107, 0 }
};
extern const Piece world2Path10 = { PATH(10), world2Path10Tiles, COUNT(world2Path10Tiles) };

extern const Tile world2Path17Tiles[] = {
    { 0xB3, 0 }, { 0xB4, 0 }, { 0xD3, 0 }, { 0xD4, 0 }, { 0xF3, 0 }, { 0xF4, 0 }, { 0x113, 0 }, { 0x114, 0 }
};
extern const Piece world2Path17 = { PATH(17), world2Path17Tiles, COUNT(world2Path17Tiles) };

extern const Tile world2Path18Tiles[] = {
    { 0xB7, 0 }, { 0xB8, 0 }, { 0xD7, 0 }, { 0xD8, 0 }, { 0xF7, 0 }, { 0xF8, 0 }, { 0x117, 0 }, { 0x118, 0 }
};
extern const Piece world2Path18 = { PATH(18), world2Path18Tiles, COUNT(world2Path18Tiles) };

extern const Tile world2Path19Tiles[] = {
    { 0x13C, 0 }, { 0x13D, 0 }, { 0x15C, 0 }, { 0x15D, 0 }, { 0x17C, 0 }, { 0x17D, 0 }
};
extern const Piece world2Path19 = { PATH(19), world2Path19Tiles, COUNT(world2Path19Tiles) };

extern const Tile world2Path11Tiles[] = {
    { 0x10A, 0 }, { 0x12A, 0 }, { 0x14A, 0xA3 }, { 0x16A, 0xC3 }
};
extern const Piece world2Path11 = { PATH(11), world2Path11Tiles, COUNT(world2Path11Tiles) };

extern const Tile world2Paths11_12_13Tiles[] = {
    { 0x147, 0 }, { 0x148, 0 }, { 0x149, 0 }, { 0x167, 0 }, { 0x168, 0 }, { 0x169, 0 }, { 0x14A, 0 },
    { 0x16A, 0 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x14D, 0 }, { 0x16B, 0 }, { 0x16C, 0 }, { 0x16D, 0 }
};
extern const Piece world2Paths11_12_13 = { PATH(11) | PATH(12) | PATH(13), world2Paths11_12_13Tiles, COUNT(world2Paths11_12_13Tiles) };

extern const Tile world2Path12Tiles[] = {
    { 0x147, 0 }, { 0x148, 0 }, { 0x149, 0 }, { 0x167, 0 }, { 0x168, 0 }, { 0x169, 0 }, { 0x14A, 0xA4 },
    { 0x16A, 0xC4 }
};
extern const Piece world2Path12 = { PATH(12), world2Path12Tiles, COUNT(world2Path12Tiles) };

extern const Tile world2Path13Tiles[] = {
    { 0x14A, 0xA5 }, { 0x16A, 0xC5 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x14D, 0 }, { 0x16B, 0 }, { 0x16C, 0 },
    { 0x16D, 0 }
};
extern const Piece world2Path13 = { PATH(13), world2Path13Tiles, COUNT(world2Path13Tiles) };

extern const Tile world2Paths14_15Tiles[] = {
    { 0xAE, 0 }, { 0xAF, 0 }, { 0xCE, 0 }, { 0xCF, 0 }, { 0xEE, 0 }, { 0xEF, 0 }, { 0x10E, 0 }, { 0x10F, 0 },
    { 0x119, 0x112 }, { 0x11A, 0x113 }, { 0x12E, 0 }, { 0x12F, 0 }, { 0x139, 0 }, { 0x13A, 0 }, { 0x14E, 0 },
    { 0x14F, 0 }, { 0x150, 0 }, { 0x151, 0 }, { 0x152, 0 }, { 0x153, 0 }, { 0x154, 0 }, { 0x155, 0 },
    { 0x156, 0 }, { 0x157, 0 }, { 0x158, 0 }, { 0x159, 0 }, { 0x15A, 0 }, { 0x16E, 0 }, { 0x16F, 0 },
    { 0x170, 0 }, { 0x171, 0 }, { 0x172, 0 }, { 0x173, 0 }, { 0x174, 0 }, { 0x175, 0 }, { 0x176, 0 },
    { 0x177, 0 }, { 0x178, 0 }, { 0x179, 0 }, { 0x17A, 0 }
};
extern const Piece world2Paths14_15 = { PATH(14) | PATH(15), world2Paths14_15Tiles, COUNT(world2Paths14_15Tiles) };

extern const Tile world2Path14Tiles[] = {
    { 0xAE, 0 }, { 0xAF, 0 }, { 0xCE, 0 }, { 0xCF, 0 }, { 0xEE, 0 }, { 0xEF, 0 }, { 0x10E, 0x110 },
    { 0x10F, 0x111 }
};
extern const Piece world2Path14 = { PATH(14), world2Path14Tiles, COUNT(world2Path14Tiles) };

extern const Tile world2Path15Tiles[] = {
    { 0x10E, 0x112 }, { 0x10F, 0x113 }, { 0x119, 0x112 }, { 0x11A, 0x113 }, { 0x12E, 0 }, { 0x12F, 0 },
    { 0x139, 0 }, { 0x13A, 0 }, { 0x14E, 0 }, { 0x14F, 0 }, { 0x150, 0 }, { 0x151, 0 }, { 0x152, 0 },
    { 0x153, 0 }, { 0x154, 0 }, { 0x155, 0 }, { 0x156, 0 }, { 0x157, 0 }, { 0x158, 0 }, { 0x159, 0 },
    { 0x15A, 0 }, { 0x16E, 0 }, { 0x16F, 0 }, { 0x170, 0 }, { 0x171, 0 }, { 0x172, 0 }, { 0x173, 0 },
    { 0x174, 0 }, { 0x175, 0 }, { 0x176, 0 }, { 0x177, 0 }, { 0x178, 0 }, { 0x179, 0 }, { 0x17A, 0 }
};
extern const Piece world2Path15 = { PATH(15), world2Path15Tiles, COUNT(world2Path15Tiles) };

extern const Piece* const world2Pieces[] = {
    &world2Path10, &world2Path17, &world2Path18, &world2Path19, &world2Path11, &world2Paths11_12_13,
    &world2Path12, &world2Path13, &world2Paths14_15, &world2Path14, &world2Path15
};
extern const PieceList world2 = { world2Pieces, COUNT(world2Pieces) };

extern const Tile world3Path10Tiles[] = {
    { 0x104, 0 }, { 0x105, 0 }, { 0x124, 0 }, { 0x125, 0 }, { 0x144, 0 }, { 0x145, 0 }, { 0x146, 0 },
    { 0x147, 0 }, { 0x164, 0 }, { 0x165, 0 }, { 0x166, 0 }, { 0x167, 0 }
};
extern const Piece world3Path10 = { PATH(10), world3Path10Tiles, COUNT(world3Path10Tiles) };

extern const Tile world3Path15Tiles[] = {
    { 0xAF, 0 }, { 0xB0, 0 }, { 0xB1, 0 }, { 0xB2, 0 }, { 0xCF, 0 }, { 0xD0, 0 }, { 0xD1, 0 }, { 0xD2, 0 }
};
extern const Piece world3Path15 = { PATH(15), world3Path15Tiles, COUNT(world3Path15Tiles) };

extern const Tile world3Path19Tiles[] = {
    { 0xB6, 0 }, { 0xD6, 0 }, { 0xF6, 0 }, { 0x116, 0 }, { 0x117, 0 }, { 0x118, 0 }
};
extern const Piece world3Path19 = { PATH(19), world3Path19Tiles, COUNT(world3Path19Tiles) };

extern const Tile world3Path13Tiles[] = {
    { 0x10B, 0 }, { 0x10C, 0 }, { 0x12B, 0 }, { 0x12C, 0 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x14D, 0 },
    { 0x14E, 0 }, { 0x16B, 0 }, { 0x16C, 0 }, { 0x16D, 0 }, { 0x16E, 0 }, { 0x14F, 0xCE }, { 0x150, 0xCF },
    { 0x16F, 0xEE }, { 0x170, 0xEF }
};
extern const Piece world3Path13 = { PATH(13), world3Path13Tiles, COUNT(world3Path13Tiles) };

extern const Tile world3Path16Tiles[] = {
    { 0x14F, 0 }, { 0x150, 0 }, { 0x16F, 0 }, { 0x170, 0 }, { 0x151, 0 }, { 0x152, 0 }, { 0x153, 0 },
    { 0x171, 0 }, { 0x172, 0 }, { 0x173, 0 }, { 0x154, 0xA1 }, { 0x174, 0xC1 }
};
extern const Piece world3Path16 = { PATH(16), world3Path16Tiles, COUNT(world3Path16Tiles) };

extern const Tile world3Paths17_18Tiles[] = {
    { 0x114, 0 }, { 0x134, 0 }, { 0x154, 0 }, { 0x174, 0 }, { 0x155, 0 }, { 0x156, 0 }, { 0x157, 0 },
    { 0x158, 0 }, { 0x159, 0 }, { 0x15A, 0 }, { 0x175, 0 }, { 0x176, 0 }, { 0x177, 0 }, { 0x178, 0 },
    { 0x179, 0 }, { 0x17A, 0 }, { 0x11A, 0 }, { 0x13A, 0 }
};
extern const Piece world3Paths17_18 = { PATH(17) | PATH(18), world3Paths17_18Tiles, COUNT(world3Paths17_18Tiles) };

extern const Tile world3Path18Tiles[] = {
    { 0x154, 0xA2 }, { 0x174, 0xC2 }, { 0x155, 0 }, { 0x156, 0 }, { 0x157, 0 }, { 0x158, 0 }, { 0x159, 0 },
    { 0x15A, 0 }, { 0x175, 0 }, { 0x176, 0 }, { 0x177, 0 }, { 0x178, 0 }, { 0x179, 0 }, { 0x17A, 0 },
    { 0x11A, 0 }, { 0x13A, 0 }
};
extern const Piece world3Path18 = { PATH(18), world3Path18Tiles, COUNT(world3Path18Tiles) };

extern const Tile world3Path17Tiles[] = {
    { 0x114, 0 }, { 0x134, 0 }, { 0x154, 0 }, { 0x174, 0 }
};
extern const Piece world3Path17 = { PATH(17), world3Path17Tiles, COUNT(world3Path17Tiles) };

extern const Piece* const world3Pieces[] = {
    &world3Path10, &world3Path15, &world3Path19, &world3Path13, &world3Path16, &world3Paths17_18,
    &world3Path18, &world3Path17
};
extern const PieceList world3 = { world3Pieces, COUNT(world3Pieces) };

extern const Tile world4Path11Tiles[] = {
    { 0xA7, 0 }, { 0xC7, 0 }, { 0xE7, 0 }, { 0x107, 0 }
};
extern const Piece world4Path11 = { PATH(11), world4Path11Tiles, COUNT(world4Path11Tiles) };

extern const Tile world4Path12Tiles[] = {
    { 0x104, 0 }, { 0x105, 0 }, { 0x124, 0 }, { 0x125, 0 }, { 0x12B, 0 }, { 0x12C, 0 }, { 0x12D, 0 },
    { 0x144, 0 }, { 0x145, 0 }, { 0x146, 0 }, { 0x147, 0 }, { 0x148, 0 }, { 0x149, 0 }, { 0x14A, 0 },
    { 0x14B, 0 }, { 0x14C, 0 }, { 0x164, 0 }, { 0x165, 0 }, { 0x166, 0 }, { 0x167, 0 }, { 0x168, 0 },
    { 0x169, 0 }, { 0x16A, 0 }, { 0x16B, 0 }, { 0x16C, 0 }
};
extern const Piece world4Path12 = { PATH(12), world4Path12Tiles, COUNT(world4Path12Tiles) };

extern const Tile world4Path17Tiles[] = {
    { 0x114, 0 }, { 0x134, 0 }, { 0x154, 0 }, { 0x155, 0 }, { 0x156, 0 }, { 0x174, 0 }, { 0x175, 0 },
    { 0x176, 0 }
};
extern const Piece world4Path17 = { PATH(17), world4Path17Tiles, COUNT(world4Path17Tiles) };

extern const Tile world4Path18Tiles[] = {
    { 0xB7, 0 }, { 0xD7, 0 }, { 0xF7, 0 }, { 0x117, 0 }
};
extern const Piece world4Path18 = { PATH(18), world4Path18Tiles, COUNT(world4Path18Tiles) };

extern const Tile world4Path19Tiles[] = {
    { 0xB9, 0 }, { 0xBA, 0 }, { 0xD9, 0 }, { 0xDA, 0 }, { 0xF9, 0 }, { 0xFA, 0 }, { 0x119, 0 }, { 0x11A, 0 }
};
extern const Piece world4Path19 = { PATH(19), world4Path19Tiles, COUNT(world4Path19Tiles) };

extern const Tile world4Path14Tiles[] = {
    { 0xAF, 0xD4 }, { 0xB0, 0xD5 }, { 0xCF, 0xF4 }, { 0xD0, 0xF5 }, { 0xEF, 0 }, { 0xF0, 0 }, { 0x10F, 0 },
    { 0x110, 0 }
};
extern const Piece world4Path14 = { PATH(14), world4Path14Tiles, COUNT(world4Path14Tiles) };

extern const Tile world4Path15Tiles[] = {
    { 0xAD, 0 }, { 0xAE, 0 }, { 0xAF, 0 }, { 0xB0, 0 }, { 0xCD, 0 }, { 0xCE, 0 }, { 0xCF, 0 }, { 0xD0, 0 },
    { 0xEF, 0 }, { 0xF0, 0 }, { 0x10F, 0 }, { 0x110, 0 }
};
extern const Piece world4Path15 = { PATH(15), world4Path15Tiles, COUNT(world4Path15Tiles) };

extern const Piece* const world4Pieces[] = {
    &world4Path11, &world4Path12, &world4Path17, &world4Path18, &world4Path19, &world4Path14, &world4Path15
};
extern const PieceList world4 = { world4Pieces, COUNT(world4Pieces) };

extern const Tile world5Path12Tiles[] = {
    { 0x106, 0 }, { 0x126, 0 }, { 0x146, 0 }, { 0x147, 0 }, { 0x148, 0 }, { 0x166, 0 }, { 0x167, 0 },
    { 0x168, 0 }
};
extern const Piece world5Path12 = { PATH(12), world5Path12Tiles, COUNT(world5Path12Tiles) };

extern const Tile world5Path11Tiles[] = {
    { 0xA8, 0 }, { 0xC8, 0 }, { 0xE8, 0 }, { 0x108, 0 }
};
extern const Piece world5Path11 = { PATH(11), world5Path11Tiles, COUNT(world5Path11Tiles) };

extern const Tile world5Path14Tiles[] = {
    { 0x12B, 0 }, { 0x12C, 0 }, { 0x12D, 0 }, { 0x14C, 0 }, { 0x14D, 0 }, { 0x14E, 0 }, { 0x16C, 0 },
    { 0x16D, 0 }, { 0x16E, 0 }
};
extern const Piece world5Path14 = { PATH(14), world5Path14Tiles, COUNT(world5Path14Tiles) };

extern const Tile world5Path15Tiles[] = {
    { 0xAC, 0 }, { 0xAD, 0 }, { 0xAE, 0 }, { 0xAF, 0 }, { 0xCC, 0 }, { 0xCD, 0 }, { 0xCE, 0 }, { 0xCF, 0 }
};
extern const Piece world5Path15 = { PATH(15), world5Path15Tiles, COUNT(world5Path15Tiles) };

extern const Tile world5Path21Tiles[] = {
    { 0xB4, 0 }, { 0xD4, 0 }, { 0xF4, 0 }, { 0x113, 0 }, { 0x114, 0 }
};
extern const Piece world5Path21 = { PATH(21), world5Path21Tiles, COUNT(world5Path21Tiles) };

extern const Tile world5Path22Tiles[] = {
    { 0x156, 0 }, { 0x157, 0 }, { 0x158, 0 }, { 0x176, 0 }, { 0x177, 0 }, { 0x178, 0 }
};
extern const Piece world5Path22 = { PATH(22), world5Path22Tiles, COUNT(world5Path22Tiles) };

extern const Tile world5Path23Tiles[] = {
    { 0x118, 0 }, { 0x119, 0 }, { 0x11A, 0 }
};
extern const Piece world5Path23 = { PATH(23), world5Path23Tiles, COUNT(world5Path23Tiles) };

extern const Tile world5Path24Tiles[] = {
    { 0x13C, 0 }, { 0x13D, 0 }, { 0x15C, 0 }, { 0x15D, 0 }, { 0x17C, 0 }, { 0x17D, 0 }
};
extern const Piece world5Path24 = { PATH(24), world5Path24Tiles, COUNT(world5Path24Tiles) };

extern const Tile world5Path16Tiles[] = {
    { 0x10F, 0 }, { 0x12F, 0 }, { 0x14F, 0 }, { 0x150, 0 }, { 0x16F, 0 }, { 0x170, 0 }, { 0x151, 0xA2 },
    { 0x171, 0xC2 }
};
extern const Piece world5Path16 = { PATH(16), world5Path16Tiles, COUNT(world5Path16Tiles) };

extern const Tile world5Path20Tiles[] = {
    { 0x111, 0 }, { 0x131, 0 }, { 0x151, 0 }, { 0x171, 0 }
};
extern const Piece world5Path20 = { PATH(20), world5Path20Tiles, COUNT(world5Path20Tiles) };

extern const Piece* const world5Pieces[] = {
    &world5Path12, &world5Path11, &world5Path14, &world5Path15, &world5Path21, &world5Path22, &world5Path23,
    &world5Path24, &world5Path16, &world5Path20
};
extern const PieceList world5 = { world5Pieces, COUNT(world5Pieces) };

extern const Tile world6Path12Tiles[] = {
    { 0x104, 0 }, { 0x124, 0 }, { 0x144, 0 }, { 0x145, 0 }, { 0x146, 0 }, { 0x164, 0 }, { 0x165, 0 },
    { 0x166, 0 }
};
extern const Piece world6Path12 = { PATH(12), world6Path12Tiles, COUNT(world6Path12Tiles) };

extern const Tile world6Path15Tiles[] = {
    { 0xAA, 0 }, { 0xCA, 0 }, { 0xEA, 0 }, { 0x10A, 0 }
};
extern const Piece world6Path15 = { PATH(15), world6Path15Tiles, COUNT(world6Path15Tiles) };

extern const Tile world6Path17Tiles[] = {
    { 0xAF, 0 }, { 0xCF, 0 }, { 0xEF, 0 }, { 0x10F, 0 }
};
extern const Piece world6Path17 = { PATH(17), world6Path17Tiles, COUNT(world6Path17Tiles) };

extern const Tile world6Path18Tiles[] = {
    { 0xB1, 0 }, { 0xB2, 0 }, { 0xD1, 0 }, { 0xD2, 0 }, { 0xF1, 0 }, { 0xF2, 0 }, { 0x111, 0 }, { 0x112, 0 }
};
extern const Piece world6Path18 = { PATH(18), world6Path18Tiles, COUNT(world6Path18Tiles) };

extern const Tile world6Path19Tiles[] = {
    { 0x116, 0 }, { 0x136, 0 }, { 0x156, 0 }, { 0x157, 0 }, { 0x158, 0 }, { 0x176, 0 }, { 0x177, 0 },
    { 0x178, 0 }
};
extern const Piece world6Path19 = { PATH(19), world6Path19Tiles, COUNT(world6Path19Tiles) };

extern const Piece* const world6Pieces[] = {
    &world6Path12, &world6Path15, &world6Path17, &world6Path18, &world6Path19
};
extern const PieceList world6 = { world6Pieces, COUNT(world6Pieces) };

extern const Tile world7Path10Tiles[] = {
    { 0xA4, 0 }, { 0xA5, 0 }, { 0xC4, 0 }, { 0xC5, 0 }, { 0xE4, 0 }, { 0xE5, 0 }, { 0x104, 0 }, { 0x105, 0 }
};
extern const Piece world7Path10 = { PATH(10), world7Path10Tiles, COUNT(world7Path10Tiles) };

extern const Tile world7Path13Tiles[] = {
    { 0x107, 0 }, { 0x127, 0 }, { 0x12F, 0 }, { 0x130, 0 }, { 0x131, 0 }, { 0x147, 0 }, { 0x148, 0 },
    { 0x149, 0 }, { 0x14A, 0 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x14D, 0 }, { 0x14E, 0 }, { 0x14F, 0 },
    { 0x150, 0 }, { 0x167, 0 }, { 0x168, 0 }, { 0x169, 0 }, { 0x16A, 0 }, { 0x16B, 0 }, { 0x16C, 0 },
    { 0x16D, 0 }, { 0x16E, 0 }, { 0x16F, 0 }, { 0x170, 0 }
};
extern const Piece world7Path13 = { PATH(13), world7Path13Tiles, COUNT(world7Path13Tiles) };

extern const Tile world7Path11Tiles[] = {
    { 0xA9, 0 }, { 0xAA, 0 }, { 0xC9, 0 }, { 0xCA, 0 }, { 0xE9, 0 }, { 0xEA, 0 }, { 0x109, 0 }, { 0x10A, 0 }
};
extern const Piece world7Path11 = { PATH(11), world7Path11Tiles, COUNT(world7Path11Tiles) };

extern const Tile world7Path12Tiles[] = {
    { 0xAC, 0 }, { 0xAD, 0 }, { 0xCC, 0 }, { 0xCD, 0 }, { 0xEC, 0 }, { 0xED, 0 }, { 0x10C, 0 }, { 0x10D, 0 }
};
extern const Piece world7Path12 = { PATH(12), world7Path12Tiles, COUNT(world7Path12Tiles) };

extern const Tile world7Path7Tiles[] = {
    { 0x115, 0 }, { 0x116, 0 }, { 0x117, 0 }, { 0x118, 0xE1 }
};
extern const Piece world7Path7 = { PATH(7), world7Path7Tiles, COUNT(world7Path7Tiles) };

extern const Tile world7Path19Tiles[] = {
    { 0x155, 0 }, { 0x156, 0 }, { 0x157, 0 }, { 0x175, 0 }, { 0x176, 0 }, { 0x177, 0 }, { 0x158, 0xA1 },
    { 0x178, 0xC1 }
};
extern const Piece world7Path19 = { PATH(19), world7Path19Tiles, COUNT(world7Path19Tiles) };

extern const Tile world7Paths8_15_20Tiles[] = {
    { 0xB3, 0 }, { 0xB4, 0 }, { 0xB5, 0 }, { 0xB6, 0 }, { 0xB7, 0 }, { 0xB8, 0 }, { 0xB9, 0 }, { 0xBA, 0 },
    { 0xD3, 0 }, { 0xD4, 0 }, { 0xD5, 0 }, { 0xD6, 0 }, { 0xD7, 0 }, { 0xD8, 0 }, { 0xD9, 0 }, { 0xDA, 0 },
    { 0xF3, 0 }, { 0xFA, 0 }, { 0x113, 0 }, { 0x118, 0 }, { 0x119, 0 }, { 0x13A, 0 }, { 0x158, 0 },
    { 0x159, 0 }, { 0x15A, 0 }, { 0x178, 0 }, { 0x179, 0 }, { 0x17A, 0 }, { 0x11A, 0 }
};
extern const Piece world7Paths8_15_20 = { PATH(8) | PATH(15) | PATH(20), world7Paths8_15_20Tiles, COUNT(world7Paths8_15_20Tiles) };

extern const Tile world7Paths8_15Tiles[] = {
    { 0xB3, 0 }, { 0xB4, 0 }, { 0xB5, 0 }, { 0xB6, 0 }, { 0xB7, 0 }, { 0xB8, 0 }, { 0xB9, 0 }, { 0xBA, 0 },
    { 0xD3, 0 }, { 0xD4, 0 }, { 0xD5, 0 }, { 0xD6, 0 }, { 0xD7, 0 }, { 0xD8, 0 }, { 0xD9, 0 }, { 0xDA, 0 },
    { 0xF3, 0 }, { 0xFA, 0 }, { 0x113, 0 }, { 0x118, 0 }, { 0x119, 0 }, { 0x11A, 0x104 }
};
extern const Piece world7Paths8_15 = { PATH(8) | PATH(15), world7Paths8_15Tiles, COUNT(world7Paths8_15Tiles) };

extern const Tile world7Paths15_20Tiles[] = {
    { 0xB3, 0 }, { 0xB4, 0 }, { 0xB5, 0 }, { 0xB6, 0 }, { 0xB7, 0 }, { 0xB8, 0 }, { 0xB9, 0 }, { 0xBA, 0 },
    { 0xD3, 0 }, { 0xD4, 0 }, { 0xD5, 0 }, { 0xD6, 0 }, { 0xD7, 0 }, { 0xD8, 0 }, { 0xD9, 0 }, { 0xDA, 0 },
    { 0xF3, 0 }, { 0xFA, 0 }, { 0x113, 0 }, { 0x13A, 0 }, { 0x158, 0 }, { 0x159, 0 }, { 0x15A, 0 },
    { 0x178, 0 }, { 0x179, 0 }, { 0x17A, 0 }, { 0x11A, 0x106 }
};
extern const Piece world7Paths15_20 = { PATH(15) | PATH(20), world7Paths15_20Tiles, COUNT(world7Paths15_20Tiles) };

extern const Tile world7Paths8_20Tiles[] = {
    { 0x118, 0 }, { 0x119, 0 }, { 0x13A, 0 }, { 0x158, 0 }, { 0x159, 0 }, { 0x15A, 0 }, { 0x178, 0 },
    { 0x179, 0 }, { 0x17A, 0 }, { 0x11A, 0x105 }
};
extern const Piece world7Paths8_20 = { PATH(8) | PATH(20), world7Paths8_20Tiles, COUNT(world7Paths8_20Tiles) };

extern const Tile world7Path15Tiles[] = {
    { 0xB3, 0 }, { 0xB4, 0 }, { 0xB5, 0 }, { 0xB6, 0 }, { 0xB7, 0 }, { 0xB8, 0 }, { 0xB9, 0 }, { 0xBA, 0 },
    { 0xD3, 0 }, { 0xD4, 0 }, { 0xD5, 0 }, { 0xD6, 0 }, { 0xD7, 0 }, { 0xD8, 0 }, { 0xD9, 0 }, { 0xDA, 0 },
    { 0xF3, 0 }, { 0xFA, 0 }, { 0x113, 0 }, { 0x11A, 0x101 }
};
extern const Piece world7Path15 = { PATH(15), world7Path15Tiles, COUNT(world7Path15Tiles) };

extern const Tile world7Path8Tiles[] = {
    { 0x118, 0 }, { 0x119, 0 }, { 0x11A, 0x102 }
};
extern const Piece world7Path8 = { PATH(8), world7Path8Tiles, COUNT(world7Path8Tiles) };

extern const Tile world7Path20Tiles[] = {
    { 0x11A, 0x103 }, { 0x13A, 0 }, { 0x158, 0 }, { 0x159, 0 }, { 0x15A, 0 }, { 0x178, 0 }, { 0x179, 0 },
    { 0x17A, 0 }
};
extern const Piece world7Path20 = { PATH(20), world7Path20Tiles, COUNT(world7Path20Tiles) };

extern const Piece* const world7Pieces[] = {
    &world7Path10, &world7Path13, &world7Path11, &world7Path12, &world7Path7, &world7Path19,
    &world7Paths8_15_20, &world7Paths8_15, &world7Paths15_20, &world7Paths8_20, &world7Path15, &world7Path8,
    &world7Path20
};
extern const PieceList world7 = { world7Pieces, COUNT(world7Pieces) };

extern const Tile world8Path15Tiles[] = {
    { 0xAA, 0 }, { 0xAB, 0 }, { 0xAC, 0 }, { 0xCA, 0 }, { 0xCB, 0 }, { 0xCC, 0 }, { 0xEA, 0 }, { 0x10A, 0 }
};
extern const Piece world8Path15 = { PATH(15), world8Path15Tiles, COUNT(world8Path15Tiles) };

extern const Tile world8Path16Tiles[] = {
    { 0xB2, 0 }, { 0xB3, 0 }, { 0xD2, 0 }, { 0xD3, 0 }, { 0xF2, 0 }, { 0xF3, 0 }, { 0x112, 0 }, { 0x113, 0 }
};
extern const Piece world8Path16 = { PATH(16), world8Path16Tiles, COUNT(world8Path16Tiles) };

extern const Tile world8Path12Tiles[] = {
    { 0x117, 0 }, { 0x137, 0 }, { 0x155, 0 }, { 0x156, 0 }, { 0x157, 0 }, { 0x175, 0 }, { 0x176, 0 },
    { 0x177, 0 }
};
extern const Piece world8Path12 = { PATH(12), world8Path12Tiles, COUNT(world8Path12Tiles) };

extern const Piece* const world8Pieces[] = {
    &world8Path15, &world8Path16, &world8Path12
};
extern const PieceList world8 = { world8Pieces, COUNT(world8Pieces) };

extern const Tile world8AfterPath15Tiles[] = {
    { 0xA6, 0 }, { 0xA7, 0 }, { 0xA8, 0 }, { 0xC6, 0 }, { 0xC7, 0 }, { 0xC8, 0 }, { 0xE6, 0 }, { 0x106, 0 }
};
extern const Piece world8AfterPath15 = { PATH(15), world8AfterPath15Tiles, COUNT(world8AfterPath15Tiles) };

extern const Tile world8AfterPath16Tiles[] = {
    { 0xAA, 0 }, { 0xCA, 0 }, { 0xEA, 0 }, { 0x10A, 0 }
};
extern const Piece world8AfterPath16 = { PATH(16), world8AfterPath16Tiles, COUNT(world8AfterPath16Tiles) };

extern const Tile world8AfterPath12Tiles[] = {
    { 0x10C, 0 }, { 0x12C, 0 }, { 0x14B, 0 }, { 0x14C, 0 }, { 0x16B, 0 }, { 0x16C, 0 }
};
extern const Piece world8AfterPath12 = { PATH(12), world8AfterPath12Tiles, COUNT(world8AfterPath12Tiles) };

extern const Piece* const world8AfterPieces[] = {
    &world8AfterPath15, &world8AfterPath16, &world8AfterPath12
};
extern const PieceList world8After = { world8AfterPieces, COUNT(world8AfterPieces) };

}

using namespace OverviewTables;

const WorldOverview::NodePositions WorldOverview::nodePositions[SCREEN_COUNT] = {
    { world1Nodes, COUNT(world1Nodes) },
    { world2Nodes, COUNT(world2Nodes) },
    { world3Nodes, COUNT(world3Nodes) },
    { world4Nodes, COUNT(world4Nodes) },
    { world5Nodes, COUNT(world5Nodes) },
    { world6Nodes, COUNT(world6Nodes) },
    { world7Nodes, COUNT(world7Nodes) },
    { world8Nodes, COUNT(world8Nodes) },
    { world8AfterNodes, COUNT(world8AfterNodes) }
};

const PieceList* const WorldOverview::Paths::pieceLists[SCREEN_COUNT] = {
    &world1, &world2, &world3, &world4, &world5, &world6, &world7, &world8, &world8After
};
