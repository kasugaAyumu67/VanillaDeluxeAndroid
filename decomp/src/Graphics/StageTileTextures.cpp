// ov010
#include "Graphics/TileGrid.hpp"

enum { FILE_PIPES = 0xC70406F9 };

// The colors of the pipes, one palette behind the other: in units of 16 bytes.
enum { PIPES_GREEN = 0, PIPES_RED = 32, PIPES_YELLOW = 64 };

const StageTileRenderer::TextureSource StageTileRenderer::textureSources[TEXTURE_COUNT - 1] = {
    { FILE_PIPES, 4, PIPES_GREEN }, { FILE_PIPES, 5, PIPES_GREEN }, { FILE_PIPES, 10, PIPES_GREEN },
    { FILE_PIPES, 11, PIPES_GREEN }, { FILE_PIPES, 12, PIPES_GREEN }, { FILE_PIPES, 13, PIPES_GREEN },
    { FILE_PIPES, 14, PIPES_GREEN }, { FILE_PIPES, 15, PIPES_GREEN }, { FILE_PIPES, 16, PIPES_GREEN },
    { FILE_PIPES, 17, PIPES_GREEN }, { FILE_PIPES, 18, PIPES_GREEN }, { FILE_PIPES, 19, PIPES_GREEN },
    { FILE_PIPES, 20, PIPES_GREEN }, { FILE_PIPES, 21, PIPES_GREEN }, { FILE_PIPES, 22, PIPES_GREEN },
    { FILE_PIPES, 23, PIPES_GREEN }, { FILE_PIPES, 24, PIPES_GREEN }, { FILE_PIPES, 25, PIPES_GREEN },
    { FILE_PIPES, 26, PIPES_GREEN }, { FILE_PIPES, 27, PIPES_GREEN }, { FILE_PIPES, 0, PIPES_GREEN },
    { FILE_PIPES, 2, PIPES_GREEN }, { FILE_PIPES, 1, PIPES_GREEN }, { FILE_PIPES, 3, PIPES_GREEN },
    { FILE_PIPES, 6, PIPES_GREEN }, { FILE_PIPES, 7, PIPES_GREEN }, { FILE_PIPES, 8, PIPES_GREEN },
    { FILE_PIPES, 9, PIPES_GREEN },
    { FILE_PIPES, 4, PIPES_RED }, { FILE_PIPES, 5, PIPES_RED }, { FILE_PIPES, 18, PIPES_RED },
    { FILE_PIPES, 19, PIPES_RED }, { FILE_PIPES, 20, PIPES_RED }, { FILE_PIPES, 21, PIPES_RED },
    { FILE_PIPES, 22, PIPES_RED }, { FILE_PIPES, 23, PIPES_RED }, { FILE_PIPES, 24, PIPES_RED },
    { FILE_PIPES, 25, PIPES_RED }, { FILE_PIPES, 26, PIPES_RED }, { FILE_PIPES, 27, PIPES_RED },
    { FILE_PIPES, 0, PIPES_RED }, { FILE_PIPES, 2, PIPES_RED }, { FILE_PIPES, 1, PIPES_RED },
    { FILE_PIPES, 3, PIPES_RED }, { FILE_PIPES, 6, PIPES_RED }, { FILE_PIPES, 7, PIPES_RED },
    { FILE_PIPES, 8, PIPES_RED }, { FILE_PIPES, 9, PIPES_RED },
    { FILE_PIPES, 4, PIPES_YELLOW }, { FILE_PIPES, 5, PIPES_YELLOW }, { FILE_PIPES, 18, PIPES_YELLOW },
    { FILE_PIPES, 19, PIPES_YELLOW }, { FILE_PIPES, 20, PIPES_YELLOW }, { FILE_PIPES, 21, PIPES_YELLOW },
    { FILE_PIPES, 22, PIPES_YELLOW }, { FILE_PIPES, 23, PIPES_YELLOW }, { FILE_PIPES, 24, PIPES_YELLOW },
    { FILE_PIPES, 25, PIPES_YELLOW }, { FILE_PIPES, 26, PIPES_YELLOW }, { FILE_PIPES, 27, PIPES_YELLOW },
    { FILE_PIPES, 0, PIPES_YELLOW }, { FILE_PIPES, 2, PIPES_YELLOW }, { FILE_PIPES, 1, PIPES_YELLOW },
    { FILE_PIPES, 3, PIPES_YELLOW }, { FILE_PIPES, 6, PIPES_YELLOW }, { FILE_PIPES, 7, PIPES_YELLOW },
    { FILE_PIPES, 8, PIPES_YELLOW }, { FILE_PIPES, 9, PIPES_YELLOW },

    { 0x726, 0, 0 }, { 0x72F, 0, 0 }, { 0x730, 0, 0 }, { 0x731, 0, 0 }, { 0x732, 0, 0 }, { 0x733, 0, 0 },
    { 0x734, 0, 0 }, { 0x735, 0, 0 }, { 0x736, 0, 0 }, { 0x727, 0, 0 }, { 0x728, 0, 0 }, { 0x729, 0, 0 },
    { 0x72A, 0, 0 }, { 0x72B, 0, 0 }, { 0x72C, 0, 0 }, { 0x72D, 0, 0 }, { 0x72E, 0, 0 }, { 0x6F5, 0, 0 },
    { 0x6F6, 0, 0 }, { 0x6F7, 0, 0 }, { 0x6F8, 0, 0 }, { 0x707, 0, 0 }, { 0x708, 0, 0 }, { 0x709, 0, 0 },
    { 0x70A, 0, 0 }, { 0x70B, 0, 0 }, { 0x70C, 0, 0 }, { 0x70D, 0, 0 }, { 0x70E, 0, 0 }, { 0x700, 0, 0 },
    { 0x6FD, 0, 0 }, { 0x703, 0, 0 }, { 0x6FE, 0, 0 }, { 0x6FB, 0, 0 }, { 0x701, 0, 0 }, { 0x6FF, 0, 0 },
    { 0x6FC, 0, 0 }, { 0x702, 0, 0 }, { 0x704, 0, 0 }, { 0x704, 1, 0 }, { 0x704, 2, 0 }, { 0x704, 3, 0 },
    { 0x704, 4, 0 }, { 0x704, 5, 0 }, { 0x704, 6, 0 }, { 0x704, 7, 0 }, { 0x704, 8, 0 }, { 0x704, 9, 0 },
    { 0x704, 10, 0 }, { 0x704, 11, 0 }, { 0x705, 0, 0 }, { 0x706, 1, 0 }, { 0x706, 0, 0 }, { 0x70F, 0, 0 },
    { 0x710, 0, 0 }, { 0x71D, 0, 0 }, { 0x71E, 0, 0 }, { 0x71F, 0, 0 }, { 0x720, 0, 0 }, { 0x721, 0, 0 },
    { 0x722, 0, 0 }, { 0x723, 0, 0 }, { 0x711, 0, 0 }, { 0x715, 0, 0 }, { 0x716, 0, 0 }, { 0x717, 0, 0 },
    { 0x718, 0, 0 }, { 0x719, 0, 0 }, { 0x71A, 0, 0 }, { 0x71B, 0, 0 }, { 0x71C, 0, 0 }, { 0x712, 0, 0 },
    { 0x713, 0, 0 }, { 0x714, 0, 0 }
};
