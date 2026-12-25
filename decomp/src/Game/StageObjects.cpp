// ov000
#include "Game/StageObjects.hpp"
#include "Game/Game.hpp"
#include "Graphics/Fader.hpp"
#include "Math/Math.hpp"
#include "Net/Net.hpp"
#include "Player/Player.hpp"

const ObjectBank Stage::objectBanks[326] = {
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 15, 3 },
    { 0, 0 },
    { 1, 1 },
    { 1, 1 },
    { 1, 1 },
    { 1, 1 },
    { 4, 1 },
    { 4, 1 },
    { 1, 9 },
    { 15, 8 },
    { 0, 4 },
    { 15, 1 },
    { 0, 0 },
    { 0, 0 },
    { 4, 2 },
    { 0, 3 },
    { 4, 1 },
    { 3, 6 },
    { 1, 9 },
    { 3, 1 },
    { 15, 2 },
    { 2, 2 },
    { 2, 2 },
    { 0, 0 },
    { 0, 0 },
    { 9, 6 },
    { 15, 6 },
    { 6, 2 },
    { 6, 2 },
    { 6, 2 },
    { 6, 2 },
    { 3, 3 },
    { 0, 3 },
    { 4, 7 },
    { 4, 1 },
    { 0, 3 },
    { 0, 0 },
    { 15, 2 },
    { 2, 1 },
    { 0, 0 },
    { 0, 0 },
    { 15, 2 },
    { 15, 2 },
    { 1, 3 },
    { 15, 7 },
    { 0, 0 },
    { 5, 3 },
    { 0, 0 },
    { 0, 0 },
    { 7, 5 },
    { 0, 0 },
    { 0, 0 },
    { 4, 7 },
    { 4, 7 },
    { 6, 4 },
    { 8, 1 },
    { 6, 4 },
    { 6, 3 },
    { 6, 1 },
    { 15, 9 },
    { 15, 9 },
    { 7, 5 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 7, 5 },
    { 0, 0 },
    { 0, 0 },
    { 1, 5 },
    { 1, 2 },
    { 15, 1 },
    { 5, 4 },
    { 15, 1 },
    { 0, 6 },
    { 0, 0 },
    { 0, 4 },
    { 7, 5 },
    { 0, 0 },
    { 7, 1 },
    { 0, 0 },
    { 0, 0 },
    { 9, 6 },
    { 4, 6 },
    { 6, 1 },
    { 6, 2 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 3, 3 },
    { 0, 0 },
    { 6, 2 },
    { 7, 5 },
    { 4, 5 },
    { 7, 6 },
    { 9, 6 },
    { 1, 4 },
    { 0, 0 },
    { 7, 6 },
    { 6, 3 },
    { 5, 6 },
    { 3, 5 },
    { 5, 6 },
    { 5, 6 },
    { 5, 6 },
    { 7, 4 },
    { 6, 3 },
    { 6, 3 },
    { 6, 4 },
    { 1, 9 },
    { 4, 9 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 7, 2 },
    { 0, 0 },
    { 0, 2 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 1, 9 },
    { 7, 2 },
    { 7, 3 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 7, 3 },
    { 7, 2 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 3, 6 },
    { 0, 0 },
    { 0, 0 },
    { 2, 1 },
    { 2, 1 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 6, 5 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 8, 2 },
    { 6, 5 },
    { 7, 4 },
    { 7, 1 },
    { 7, 1 },
    { 7, 1 },
    { 7, 1 },
    { 1, 3 },
    { 0, 0 },
    { 0, 0 },
    { 3, 1 },
    { 0, 0 },
    { 0, 4 },
    { 0, 0 },
    { 6, 3 },
    { 8, 7 },
    { 0, 0 },
    { 15, 1 },
    { 7, 3 },
    { 0, 0 },
    { 0, 3 },
    { 0, 3 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 4, 8 },
    { 8, 6 },
    { 0, 0 },
    { 6, 5 },
    { 0, 2 },
    { 3, 5 },
    { 6, 6 },
    { 3, 2 },
    { 0, 0 },
    { 2, 1 },
    { 15, 9 },
    { 0, 4 },
    { 0, 4 },
    { 0, 4 },
    { 1, 6 },
    { 1, 6 },
    { 1, 6 },
    { 0, 0 },
    { 0, 0 },
    { 3, 3 },
    { 0, 7 },
    { 1, 6 },
    { 0, 0 },
    { 7, 5 },
    { 7, 5 },
    { 0, 0 },
    { 5, 5 },
    { 5, 5 },
    { 0, 0 },
    { 15, 4 },
    { 0, 0 },
    { 0, 0 },
    { 7, 3 },
    { 7, 2 },
    { 0, 0 },
    { 0, 0 },
    { 7, 5 },
    { 8, 3 },
    { 6, 5 },
    { 6, 5 },
    { 0, 0 },
    { 4, 1 },
    { 6, 5 },
    { 4, 1 },
    { 6, 5 },
    { 2, 4 },
    { 7, 1 },
    { 5, 3 },
    { 3, 6 },
    { 6, 3 },
    { 1, 7 },
    { 5, 4 },
    { 4, 1 },
    { 0, 0 },
    { 0, 5 },
    { 0, 0 },
    { 9, 3 },
    { 0, 4 },
    { 2, 3 },
    { 0, 0 },
    { 9, 5 },
    { 9, 5 },
    { 9, 5 },
    { 9, 5 },
    { 0, 0 },
    { 3, 6 },
    { 3, 6 },
    { 6, 5 },
    { 8, 5 },
    { 9, 4 },
    { 0, 0 },
    { 1, 7 },
    { 9, 1 },
    { 5, 7 },
    { 9, 1 },
    { 3, 4 },
    { 0, 0 },
    { 9, 2 },
    { 9, 3 },
    { 9, 2 },
    { 0, 0 },
    { 5, 2 },
    { 7, 1 },
    { 2, 3 },
    { 3, 6 },
    { 5, 5 },
    { 0, 0 },
    { 0, 1 },
    { 0, 0 },
    { 8, 6 },
    { 0, 0 },
    { 0, 0 },
    { 9, 3 },
    { 0, 0 },
    { 0, 0 },
    { 15, 5 },
    { 0, 0 },
    { 0, 0 },
    { 15, 9 },
    { 8, 4 },
    { 9, 3 },
    { 9, 8 },
    { 9, 8 },
    { 7, 6 },
    { 9, 5 },
    { 0, 0 },
    { 0, 0 },
    { 9, 5 },
    { 9, 5 },
    { 9, 5 },
    { 0, 0 },
    { 0, 0 },
    { 4, 8 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 0, 0 },
    { 2, 5 },
    { 0, 0 },
    { 0, 0 }
};

const ObjectInfo Stage::objectInfos[326] = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 0, 0 },
    { 8, 16, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 8, 8, -4, -7, 0, -32, 1, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 1, 0 },
    { 16, 32, 2, 2, 0, 0, 0, -16, 21024, 0 },
    { 16, 0, 2, 2, 0, 0, 0, 16, 21024, 0 },
    { 0, 16, 2, 2, 0, 0, 16, 0, 21024, 0 },
    { 32, 16, 2, 2, 0, 0, -16, 0, 21024, 0 },
    { 8, 16, 1, 8, 0, -7, 0, -64, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 1, 0 },
    { 16, 16, 32, 0, -16, 0, 0, 0, 0, 0 },
    { 8, 16, 7, 7, -3, -6, 0, -48, 528, 0 },
    { 8, 16, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 4, 96, 0, -48, 0, -768, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 3, 3, -1, -2, 0, -24, 0, 0 },
    { 8, 16, 64, 64, -16, -16, 0, 0, 0, 0 },
    { 16, 32, 2, 16, 0, 0, 0, -16, 16416, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 37381, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 544, 0 },
    { 8, 16, 32, 0, -16, 0, 0, 0, 0, 0 },
    { 8, 16, 3, 3, -1, -1, 0, -8, 129, 0 },
    { 8, 16, 96, 1, -48, 0, 0, -8, 24576, 0 },
    { 0, 0, 2, 3, -1, -3, 0, -24, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 8, 0, 0, 0, 0, 0, 0, 8192, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 8192, 0 },
    { 8, 16, 3, 3, -1, -1, 0, -8, 8320, 0 },
    { 16, 0, 2, 8, 0, -6, 0, -32, 24576, 0 },
    { 16, 32, 2, 8, 0, 0, 0, 32, 24576, 0 },
    { 32, 16, 8, 2, 0, 0, 32, 0, 24576, 0 },
    { 0, 16, 8, 2, -6, 0, -32, 0, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 32769, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 16393, 0 },
    { 8, 16, 2, 2, 0, 0, 0, 0, 25120, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 8, 16, 31, 31, -15, -15, 0, -8, 25584, 0 },
    { 0, 0, 2, 2, 0, 0, 0, -8, 24576, 0 },
    { 8, 16, 8, 8, 0, 0, 0, -64, 0, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 1, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 0, 4 },
    { 0, 0, 2, 2, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 8, 8, 0, 0, 0, -64, 0, 0 },
    { 8, 16, 8, 8, 0, 0, 0, -64, 0, 0 },
    { 8, 16, 2, 2, 0, 0, 0, 0, 16384, 0 },
    { 0, 0, 32, 1, -16, 0, 0, 0, 8640, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 24576, 0 },
    { 8, 16, 8, 8, -4, -4, 0, -64, 0, 0 },
    { 0, 8, 8, 1, 0, 0, 64, 0, 8192, 0 },
    { 0, 8, 40, 64, -16, -32, 64, 0, 8192, 0 },
    { 8, 8, 9, 9, -4, -4, 0, 0, 8192, 0 },
    { 0, 0, 8, 8, 0, -4, 64, 0, 8192, 0 },
    { 0, 0, 40, 64, -16, -32, 64, 0, 8192, 0 },
    { 96, 0, 14, 23, -1, -16, 0, -72, 8192, 0 },
    { 32, 32, 6, 4, -1, 0, 0, -32, 8192, 0 },
    { 128, 0, 16, 16, 0, -8, 0, 0, 8192, 0 },
    { 0, 0, 19, 17, -2, -1, 120, 120, 8192, 0 },
    { 8, 8, 9, 1, -4, 0, 0, 0, 8192, 0 },
    { 0, 8, 16, 1, -8, 0, 0, 0, 8192, 0 },
    { 8, 8, 9, 7, -4, -3, 0, 0, 8192, 0 },
    { 0, 0, 4, 40, 0, -20, 32, 8, 8192, 0 },
    { 8, 0, 9, 4, -4, -2, 0, 0, 8192, 0 },
    { 8, 8, 5, 5, -2, -2, 0, 0, 8192, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 0 },
    { 0, 0, 16, 16, 0, 0, 128, 128, 8192, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 0 },
    { 8, 8, 5, 5, -2, -2, 0, 0, 8192, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 2, 2, 0, 0, 0, -16, 24576, 0 },
    { 8, 16, 2, 2, -1, 0, 0, -16, 544, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -16, 0, 1 },
    { 32, 16, 16, 15, -6, -7, 0, 0, 8192, 0 },
    { 16, 16, 2, 2, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 4, 8, -2, -4, 0, -64, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 0, 0 },
    { 8, 16, 4, 4, 0, 0, 24, -16, 24576, 0 },
    { 8, 20, 6, 8, -3, -7, 0, -64, 24576, 0 },
    { 32, 32, 4, 4, 0, 0, 0, 0, 8192, 0 },
    { 0, 16, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 8, 8, 7, 5, -3, -2, 0, 0, 8192, 0 },
    { 0, 16, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 16, 32, 2, 3, 0, 0, 0, -16, 17952, 0 },
    { 0, 0, 18, 18, -9, -9, 0, 0, 8192, 0 },
    { 8, 16, 17, 12, -8, -11, 0, -96, 8192, 0 },
    { 8, 16, 17, 20, -8, -19, 0, -160, 8192, 0 },
    { 8, 16, 0, 0, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 24576, 0 },
    { 8, 8, 3, 3, -1, -1, 0, 0, 1568, 0 },
    { 8, 16, 2, 2, 0, 0, 0, -16, 24576, 0 },
    { 0, 0, 18, 4, -9, -2, 0, 0, 8192, 0 },
    { 32, 16, 4, 1, 0, 0, 0, -8, 8192, 0 },
    { 8, 16, 4, 12, -1, 0, 0, 0, 0, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 18431, 0 },
    { 8, 16, 5, 6, -2, -4, 0, -36, 17952, 0 },
    { 8, 16, 3, 3, -1, -2, 0, -24, 0, 0 },
    { 8, 16, 3, 2, -1, -1, 0, -16, 24576, 0 },
    { 8, 8, 7, 7, -3, -3, 0, 0, 18431, 0 },
    { 0, 0, 32, 16, -16, 0, 0, 128, 8192, 0 },
    { 16, 32, 6, 6, -2, -2, 0, -16, 4640, 0 },
    { 8, 0, 5, 4, -2, -4, 0, -32, 0, 0 },
    { 8, 16, 12, 12, -5, -5, 0, -32, 4640, 0 },
    { 16, 32, 6, 6, -2, -2, 0, -16, 4640, 0 },
    { 8, 16, 12, 12, -5, -5, 0, -32, 4640, 0 },
    { 0, 0, 4, 8, -2, -8, 0, -64, 8192, 0 },
    { 0, 0, 24, 16, -12, -13, 0, -80, 8192, 0 },
    { 0, 0, 18, 16, -9, -8, 0, 0, 8192, 0 },
    { 8, 16, 3, 3, 0, 0, 0, -16, 24576, 0 },
    { 0, 0, 8, 0, 0, 0, 0, 0, 0, 4 },
    { 8, -16, 0, 0, 0, 0, 0, 0, 8448, 0 },
    { 0, 0, 1, 1, 0, 0, 8, 8, 0, 0 },
    { 0, 0, 1, 33, 0, -16, 8, 8, 0, 0 },
    { 0, 0, 12, 2, -6, -1, 0, 0, 8192, 0 },
    { 0, 0, 2, 4, -1, 0, 0, 32, 8192, 0 },
    { 16, 32, 2, 2, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 1, 8, 0, -7, 0, -64, 4096, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 0, 0, 32, 32, -16, -16, 0, 0, 8192, 0 },
    { 0, 0, 16, 16, 0, -8, 120, 0, 8192, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 16, 4, 2, 2, 0, -1, 0, 0, 8192, 0 },
    { 0, 4, 16, 2, -8, -1, 0, 0, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 5, 0 },
    { 8, 16, 1, 2, 0, -1, 0, -16, 32773, 0 },
    { 8, 16, 1, 2, 0, -1, 0, -16, 32773, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 32, 0, 4, 8, 0, 0, 0, 64, 4080, 0 },
    { 0, 0, 8, 8, 0, 0, 64, 64, 24576, 0 },
    { 32, 8, 4, 8, 0, 0, 0, 64, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 1, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 1, 0 },
    { 32, 64, 20, 4, -8, 0, 0, -32, 8192, 0 },
    { 32, 64, 20, 12, -8, -8, 0, -96, 8192, 0 },
    { 32, 64, 4, 12, 0, -8, 0, -96, 8192, 0 },
    { 16, 12, 32, 32, -15, -8, 0, -256, 8192, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24592, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 8, 16, 4, 4, 0, 0, 24, 16, 24576, 0 },
    { 8, 16, 4, 4, 0, 0, 24, 16, 24576, 0 },
    { 8, 16, 4, 4, 0, 0, 24, 16, 24576, 0 },
    { 8, 16, 4, 4, 0, 0, 24, 16, 24576, 0 },
    { 0, 0, 16, 16, -8, -8, 0, 0, 8192, 0 },
    { 16, 12, 32, 32, -15, -8, 0, -256, 8192, 0 },
    { 8, 16, 6, 4, -3, -4, 0, -32, 8192, 0 },
    { 0, 8, 3, 1, 0, 0, 24, 0, 16384, 0 },
    { 0, 8, 3, 1, 0, 0, 24, 0, 16384, 0 },
    { 8, 0, 1, 3, 0, 0, 0, 24, 16384, 0 },
    { 8, 0, 1, 3, 0, 0, 0, 24, 16384, 0 },
    { 8, 16, 1, 2, 0, 0, 0, -16, 2049, 0 },
    { 0, 0, 6, 8, -3, 0, 0, 64, 0, 0 },
    { 8, 8, 5, 5, -2, -4, 0, -40, 0, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 5, 0 },
    { 56, 8, 9, 3, -1, -1, 0, 0, 8192, 0 },
    { 0, 8, 16, 16, 0, 0, 128, 120, 8192, 0 },
    { 16, 16, 38, 38, -18, -20, 0, -32, 8192, 0 },
    { 8, 16, 2, 3, -1, -2, 0, 0, 0, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 0, 0, 1, 1, 0, 0, 8, 8, 24576, 0 },
    { 8, 16, 2, 2, 0, 0, 0, -12, 16393, 0 },
    { 32, 64, 4, 8, 0, 0, 0, -32, 16416, 0 },
    { 0, 16, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 0, 16, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 0, 0, 16, 16, 0, 0, 128, 128, 8192, 0 },
    { 0, 16, 24, 24, 0, -1, 192, 192, 8224, 8 },
    { 0, 16, 24, 24, 0, -1, 192, 192, 8224, 8 },
    { 0, 0, 26, 1, -9, 0, 64, 8, 8208, 0 },
    { 16, 16, 16, 8, -7, -7, 0, -64, 8192, 0 },
    { 16, 32, 2, 2, 0, 0, 0, -16, 24576, 2 },
    { 16, 12, 16, 16, -7, 0, 0, -128, 8192, 0 },
    { 8, 14, 7, 19, -3, -9, 0, -2, 544, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 0, 4 },
    { 0, 16, 16, 3, 0, -2, 128, -24, 8192, 0 },
    { 8, 16, 4, 4, 0, 0, 0, 0, 0, 0 },
    { 16, 32, 4, 4, 0, 0, 0, -16, 24576, 0 },
    { 8, 16, 3, 3, 0, 0, 0, -24, 1, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 16, 2 },
    { 8, 8, 2, 2, -1, -1, 0, 0, 544, 0 },
    { 8, 8, 7, 7, -3, -3, 0, 0, 544, 0 },
    { 8, 8, 7, 7, -3, -3, 0, 0, 544, 0 },
    { 16, 16, 2, 4, 0, -1, 0, 0, 8192, 0 },
    { 24, 16, 3, 4, 0, -1, 0, 0, 8192, 0 },
    { 32, 16, 4, 4, 0, -1, 0, 0, 8192, 0 },
    { 32, 32, 4, 4, 0, 0, 0, 0, 8192, 0 },
    { 0, 16, 16, 16, 0, -1, 128, 128, 26610, 0 },
    { 8, 16, 2, 2, 0, 0, 0, -8, 4640, 0 },
    { 8, 16, 2, 0, 0, 0, 0, 0, 128, 0 },
    { 16, 16, 2, 4, 0, -1, 0, 0, 8192, 0 },
    { 0, 8, 1, 1, 0, 0, 0, -4, 1, 0 },
    { 16, 16, 2, 2, 0, 0, 0, 0, 0, 0 },
    { 96, 32, 12, 4, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 3, 3, -1, -2, 0, -16, 0, 0 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 4, 4, -3, -4, 0, -32, 0, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 0, 16, 1, 1, 0, 0, 0, 0, 8384, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 0, 4 },
    { 8, 0, 3, 3, 0, 0, 0, 0, 26610, 4 },
    { 8, 8, 1, 1, 0, 0, 0, 0, 24576, 0 },
    { 0, 0, 32, 32, -15, -12, 0, 64, 8192, 0 },
    { 8, 0, 3, 3, 0, 0, 0, 0, 26610, 4 },
    { 0, 0, 4, 4, 0, 0, 0, -16, 24576, 0 },
    { 8, 8, 7, 7, -3, -3, 0, 0, 8192, 0 },
    { 8, 16, 2, 4, 0, 0, 0, -32, 0, 0 },
    { 16, 12, 16, 24, -7, -8, 0, -192, 8192, 0 },
    { 8, 32, 18, 27, -9, -9, 0, -216, 26608, 0 },
    { 0, 0, 16, 64, -8, 0, 0, 16, 0, 0 },
    { 8, 16, 1, 8, 0, -7, 0, -64, 0, 0 },
    { 8, 0, 16, 17, -8, -8, 0, -136, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 32768, 0 },
    { 8, 12, 9, 17, -4, -8, 0, -136, 8192, 0 },
    { 16, 16, 38, 33, -18, -16, 0, -8, 8192, 0 },
    { 8, 16, 16, 64, -8, 0, 0, 16, 0, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 11, 11, -6, -6, 0, 0, 544, 0 },
    { 8, 16, 7, 8, -3, 0, 0, 56, 8192, 0 },
    { 8, 8, 3, 3, -1, -1, 0, 0, 0, 0 },
    { 0, 32, 2, 2, 0, 0, 0, 0, 16384, 0 },
    { 8, 16, 4, 8, -2, -7, 0, -64, 24576, 0 },
    { 48, 8, 6, 6, 0, -3, 0, 0, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 1, 0 },
    { 8, 0, 3, 3, 0, 0, 0, 0, 26610, 4 },
    { 0, 8, 8, 0, -4, 0, 0, 0, 0, 0 },
    { 8, 16, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 16, 16, 2, 2, 0, 0, 0, 0, 548, 0 },
    { 8, 0, 3, 3, 0, 0, 0, 0, 26610, 4 },
    { 32, 16, 4, 28, -1, -16, 0, -224, 10224, 0 },
    { 32, 0, 4, 28, -1, -16, 0, 224, 10224, 0 },
    { 0, 32, 28, 4, -27, 0, 224, 0, 10224, 0 },
    { 16, 32, 28, 4, 0, 0, -224, 0, 10224, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 16, 16, 2, 2, 0, 0, 0, -16, 0, 0 },
    { 8, 8, 1, 1, 0, 0, 0, -8, 18416, 0 },
    { 8, 12, 10, 9, -5, 0, 0, -72, 8192, 0 },
    { 0, 0, 4, 4, -2, -2, 0, 0, 24576, 0 },
    { 0, 16, 108, 10, -107, -9, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 0, 4 },
    { 8, 8, 4, 0, -2, 0, 0, 0, 1008, 0 },
    { 16, 32, 3, 3, -1, -1, 0, -24, 0, 0 },
    { 128, 16, 18, 3, -1, 0, 0, 0, 8192, 0 },
    { 8, 16, 4, 8, -1, -7, 0, -64, 24576, 0 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 26610, 4 },
    { 16, 16, 3, 3, -2, -2, 8, 8, 0, 0 },
    { 0, 0, 16, 16, 0, 0, 128, 128, 8192, 0 },
    { 8, 8, 16, 16, -8, -8, 0, 0, 0, 0 },
    { 0, 0, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 0, 0, 32, 0, -16, 0, 0, 0, 8192, 0 },
    { 0, 0, 16, 16, -8, -8, 0, 0, 8192, 0 },
    { 8, 16, 1, 1, 0, 0, 0, 0, 0, 4 },
    { 8, 16, 1, 1, 0, 0, 0, -8, 1, 4 },
    { 0, 0, 1, 1, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 4 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 24576, 0 },
    { 8, 16, 4, 4, 0, 0, 0, 0, 8192, 0 },
    { 8, 16, 1, 4, 0, 0, 0, -32, 24576, 0 },
    { 8, 16, 3, 2, -1, -1, 0, -16, 24576, 0 },
    { 8, 16, 2, 2, 0, 0, 0, -16, 24576, 0 },
    { 16, 16, 2, 3, 0, -2, 0, -24, 26608, 0 },
    { 0, 16, 24, 24, 0, -1, 192, 192, 8224, 8 },
    { 0, 16, 24, 24, 0, -1, 192, 192, 8224, 8 },
    { 0, 8, 128, 128, 0, 0, 0, 64, 8320, 0 },
    { 0, 8, 48, 64, -16, -32, 128, 0, 8192, 0 },
    { 0, 0, 48, 64, -16, -32, 128, 0, 8192, 0 },
    { 0, 0, 30, 30, -7, -7, 128, 128, 10224, 0 },
    { 0, 0, 2, 1, 0, 0, 16, 8, 8192, 0 },
    { 0, 0, 8, 1, 0, 0, 0, 0, 8192, 0 },
    { 8, 16, 0, 0, 0, 0, 0, 0, 8192, 4 },
    { 0, 0, 1, 1, 0, 0, 0, -8, 8192, 0 },
    { 8, 8, 7, 7, -3, -3, 0, 0, 18416, 0 },
    { 32, 16, 4, 28, -1, -16, 0, -224, 10224, 0 },
    { 0, 8, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 0, 8, 16, 16, 0, -1, 128, 128, 8224, 8 },
    { 32, 0, 4, 28, -1, -16, 0, 224, 10224, 0 },
    { 0, 32, 28, 4, -27, 0, 224, 0, 10224, 0 },
    { 16, 32, 28, 4, 0, 0, -224, 0, 10224, 0 },
    { 8, 0, 4, 4, 0, 0, 128, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 32, 18, 27, -9, -9, 0, -216, 26608, 0 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 272, 16, 34, 2, 0, 0, 0, 0, 8192, 0 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 },
    { 8, 0, 4, 4, 0, 0, 64, 64, 26610, 4 }
};

const u16 Stage::startObjects[] = {
    100, 98, 198, 199, 195, 196, 218, 276, 280, 293, 294, 305, 306, 0xFFFF
};

s32 Stage::lastSpawnEdgeY[2];
s32 Stage::lastSpawnY[2];
s32 Stage::lastSpawnX[2];
s32 Stage::lastSpawnEdgeX[2];
u8* Stage::spawningFlags;
EventMask Stage::spawningEvents;

// How far around the screen objects are made, in pixels.
enum {
    MARGIN_LEFT = 32,
    MARGIN_RIGHT = 48,
    MARGIN_TOP = 16,
    MARGIN_BOTTOM = 32
};

// A box by its middle, in pixels, y downward.
struct SpawnArea {
    s32 x;
    s32 y;
    s32 halfWidth;
    s32 halfHeight;

    void setAroundCamera(u8 playerID)
    {
        s32 left = (Stage::cameraX[playerID] >> 12) - MARGIN_LEFT;
        s32 top = (Stage::cameraY[playerID] >> 12) - MARGIN_TOP;
        s32 right = (Stage::cameraX[playerID] >> 12) + (Stage::cameraWidth[playerID] >> 12) + MARGIN_RIGHT;
        s32 bottom = (Stage::cameraY[playerID] >> 12) + (Stage::cameraHeight[playerID] >> 12) + MARGIN_BOTTOM;
        halfWidth = (right - left) >> 1;
        halfHeight = (bottom - top) >> 1;
        x = left + halfWidth;
        y = top + halfHeight;
    }

    void setToObject(const StageObject& object, const ObjectInfo& info)
    {
        halfWidth = info.width * 16 >> 1;
        halfHeight = info.height * 16 >> 1;
        x = (object.x + info.boxX) * 16 + halfWidth;
        y = (object.y + info.boxY) * 16 + halfHeight;
    }

    // In a stage that goes around: moves it one round when it is nearer that way.
    void wrapTowards(s32 otherX)
    {
        s32 round = (Game::wrapX + 1) >> 12;
        s32 half = round >> 1;
        if (MATH_ABS(otherX - x) < half)
            return;
        if (otherX > half) {
            if (x < half)
                x += round;
        } else {
            if (x > half)
                x -= round;
        }
    }

    bool overlaps(const SpawnArea& other) const
    {
        return MATH_ABS(x - other.x) <= MATH_ABS(halfWidth + other.halfWidth)
            && MATH_ABS(y - other.y) <= MATH_ABS(halfHeight + other.halfHeight);
    }
};

// Not a stage of the width of one screen.
static inline bool wrapsWide()
{
    return Stage::hasSetting(STAGE_WRAP_AROUND) && Game::wrapX != FX32(256) - 1;
}

static inline bool isSpawnedAnywhere(const StageObject& object, const ObjectInfo& info)
{
    return (object.id == 298 && wrapsWide()) || (info.spawnSettings & StageEntity::ALWAYS_LOAD);
}

static inline void setObjectBox(StageView::Rect& box, const StageObject& object, const ObjectInfo& info)
{
    box.x = (object.x + info.boxX) * 16;
    box.y = (object.y + info.boxY) * 16;
    box.width = info.width * 16;
    box.height = info.height * 16;
}

void Stage::spawnObjects(u8 playerID, bool jumped)
{
    if (Game::flags & Game::FLAG_ALL_OBJECTS)
        spawnAllObjects(playerID);
    else if (jumped)
        spawnObjectsInCamera(playerID);
    else
        spawnFirstObjects(playerID);
}

void Stage::spawnObjectsInCamera(u8 playerID)
{
    u8 viewID = Game::getPlayer(playerID)->viewID;
    s32 count = viewObjectCounts[viewID];
    if (count == 0)
        return;
    SpawnArea area;
    area.setAroundCamera(playerID);
    const StageObject* object = viewObjects[viewID];
    u8* flags = &spawnFlags[viewObjectIndices[viewID]];
    u16* timer = &respawnTimers[viewObjectIndices[viewID]];
    u8 other = playerID ^ 1;

    for (s32 i = 0; i != count; i++, object++, flags++, timer++) {
        if (*flags & OBJECT_SPAWNED)
            continue;
        const ObjectInfo& info = objectInfos[object->id];
        bool spawn = object->id == 298 && wrapsWide();
        if (info.spawnSettings & StageEntity::ALWAYS_LOAD) {
            spawn = true;
        } else {
            SpawnArea box;
            box.setToObject(*object, info);
            if (area.overlaps(box))
                spawn = true;
            // It must not appear out of nowhere on the other player's screen.
            if (spawn && Game::getPlayerCount() == 2
                && !(Game::fader.fadingState[other] & (Fader::FADING_IN | Fader::FADING_OUT | Fader::FADED_OUT))
                && isObjectInCamera(*object, info, other))
                spawn = false;
        }
        if (spawn)
            spawnObject(*object, info, flags, timer, viewID, playerID);
    }
}

void Stage::spawnFirstObjects(u8 playerID)
{
    const StageObject* object = stageBlocks.objects;
    u8* flags = spawnFlags;
    u16* timer = respawnTimers;
    u8 playerViewID = Game::getPlayer(playerID)->viewID;
    SpawnArea area;
    area.setAroundCamera(playerID);
    u8 viewID = 0;                  // the game sets it only below: a start object gets the view of the one before

    for (; object->id != 0xFFFF; object++, flags++, timer++) {
        if (*flags & OBJECT_SPAWNED)
            continue;
        const ObjectInfo& info = objectInfos[object->id];
        u16 i = 0;
        while (startObjects[i] != 0xFFFF && startObjects[i] != object->id)
            i++;
        bool spawn = false;
        if (startObjects[i] != 0xFFFF) {
            spawn = true;
        } else {
            StageView::Rect rect;
            setObjectBox(rect, *object, info);
            viewID = StageView::getAt(rect);
            if (viewID == playerViewID) {
                if (isSpawnedAnywhere(*object, info)) {
                    spawn = true;
                } else {
                    SpawnArea box;
                    box.setToObject(*object, info);
                    if (hasSetting(STAGE_WRAP_AROUND) && Game::wrapType != Game::WRAP_STATIC)
                        box.wrapTowards(area.x);
                    spawn = area.overlaps(box);
                }
            }
        }
        if (spawn)
            spawnObject(*object, info, flags, timer, viewID, playerID);
    }
}

void Stage::spawnAllObjects(u8 playerID)
{
    const StageObject* object = stageBlocks.objects;
    u8* flags = spawnFlags;
    u16* timer = respawnTimers;
    for (; object->id != 0xFFFF; object++, flags++, timer++) {
        if (*flags & OBJECT_SPAWNED)
            continue;
        const ObjectInfo& info = objectInfos[object->id];
        StageView::Rect rect;
        setObjectBox(rect, *object, info);
        spawnObject(*object, info, flags, timer, StageView::getAt(rect), playerID);
    }
}

void Stage::updateObjects()
{
    if (spawningDisabled || Game::flags & Game::FLAG_NO_OBJECTS || Game::flags & Game::FLAG_ALL_OBJECTS)
        return;
    if (Game::getPlayerCount() == 1) {
        spawnObjectsAhead(Net::localAid);
        return;
    }
    updateRespawnTimers();
    spawnObjectsAhead(0);
    spawnObjectsAhead(1);
}

void Stage::spawnObjectsAhead(u8 playerID)
{
    s32 x = cameraX[playerID] >> 12;
    s32 y = cameraY[playerID] >> 12;
    s32 left = (x - MARGIN_LEFT) >> 4;
    s32 right = (x + (cameraWidth[playerID] >> 12) + MARGIN_RIGHT) >> 4;
    s32 top = (y - MARGIN_TOP) >> 4;
    s32 bottom = (y + (cameraHeight[playerID] >> 12) + MARGIN_BOTTOM) >> 4;
    if (wrapsWide()) {
        right &= Game::wrapX >> 16;
        left &= Game::wrapX >> 16;
    }

    SpawnEdge edge;
    edge.left = left;
    edge.right = right;
    edge.top = top;
    edge.bottom = bottom;
    if (cameraZoom[playerID] != lastCameraZoom[playerID]) {     // it may grow on all sides
        edge.x = left;
        edge.y = bottom;
        edge.sideX = SpawnEdge::SIDE_END;
        edge.sideY = SpawnEdge::SIDE_START;
        spawnObjectsAtEdge(edge, playerID, false);
        edge.x = right;
        edge.sideX = SpawnEdge::SIDE_START;
        spawnObjectsAtEdge(edge, playerID, false);
        edge.y = top;
        edge.sideY = SpawnEdge::SIDE_END;
        spawnObjectsAtEdge(edge, playerID, false);
    } else {
        s32 moveX = x - lastSpawnX[playerID];
        s32 moveY = y - lastSpawnY[playerID];
        edge.x = SpawnEdge::NOWHERE;        // the game leaves it undefined when the camera didn't move that way
        edge.y = SpawnEdge::NOWHERE;
        edge.sideX = SpawnEdge::SIDE_NONE;
        edge.sideY = SpawnEdge::SIDE_NONE;
        if (moveX > 0) {
            edge.x = right;
            edge.sideX = SpawnEdge::SIDE_START;
        } else if (moveX < 0) {
            edge.x = left;
            edge.sideX = SpawnEdge::SIDE_END;
        }
        if (moveY > 0) {
            edge.y = bottom;
            edge.sideY = SpawnEdge::SIDE_START;
        } else if (moveY < 0) {
            edge.y = top;
            edge.sideY = SpawnEdge::SIDE_END;
        }
        if (edge.x != lastSpawnEdgeX[playerID] || edge.y != lastSpawnEdgeY[playerID])
            spawnObjectsAtEdge(edge, playerID, true);
    }
    lastSpawnX[playerID] = x;
    lastSpawnY[playerID] = y;
    lastSpawnEdgeX[playerID] = edge.x;
    lastSpawnEdgeY[playerID] = edge.y;
}

void Stage::spawnObjectsAtEdge(const SpawnEdge& edge, u8 playerID, bool moved)
{
    u8 viewID = Game::getPlayer(playerID)->viewID;
    s32 count = viewObjectCounts[viewID];
    if (count == 0)
        return;
    const StageObject* object = viewObjects[viewID];
    u8* flags = &spawnFlags[viewObjectIndices[viewID]];
    u16* timer = &respawnTimers[viewObjectIndices[viewID]];
    u8 other = playerID ^ 1;

    for (s32 i = 0; i != count; i++, object++, flags++, timer++) {
        if (*flags & OBJECT_SPAWNED)
            continue;
        const ObjectInfo& info = objectInfos[object->id];
        s32 left = object->x + info.boxX;
        s32 top = object->y + info.boxY;
        s32 right = left + info.width;
        s32 bottom = top + info.height;
        if (wrapsWide()) {
            left &= Game::wrapX >> 16;
            right &= Game::wrapX >> 16;
        }
        s32 sideX = edge.sideX != SpawnEdge::SIDE_END ? left : right;
        s32 sideY = edge.sideY != SpawnEdge::SIDE_END ? top : bottom;
        bool inColumn = edge.right >= left && edge.left <= right;
        bool inRow = edge.bottom >= top && edge.top <= bottom;

        bool spawn = false;
        if (moved) {
            if (sideX == edge.x) {
                if (edge.sideX != SpawnEdge::SIDE_NONE)
                    spawn = (edge.sideX < 0 ? edge.right == left : edge.left == right) && inRow;
            } else if (sideY == edge.y) {
                if (edge.sideY != SpawnEdge::SIDE_NONE)
                    spawn = (edge.sideY < 0 ? edge.bottom == top : edge.top == bottom) && inColumn;
            }
        } else {
            spawn = (sideX == edge.x && inRow) || (sideY == edge.y && inColumn);
        }
        if (spawn && Game::getPlayerCount() == 2 && isObjectInCamera(*object, info, other))
            spawn = false;
        if (spawn)
            spawnObject(*object, info, flags, timer, viewID, playerID);
    }
}

bool Stage::isObjectInCamera(const StageObject& object, const ObjectInfo& info, u8 playerID)
{
    SpawnArea camera;
    camera.halfWidth = cameraWidth[playerID] >> 13;
    camera.halfHeight = cameraHeight[playerID] >> 13;
    camera.x = camera.halfWidth + (cameraX[playerID] >> 12);
    camera.y = camera.halfHeight + (cameraY[playerID] >> 12);
    SpawnArea box;
    box.setToObject(object, info);
    if (hasSetting(STAGE_WRAP_AROUND) && Game::wrapType != Game::WRAP_STATIC)
        box.wrapTowards(camera.x);
    return camera.overlaps(box);
}

StageEntity* Stage::spawnObject(const StageObject& object, const ObjectInfo& info, u8* flags, u16* respawnTimer,
                                u8 viewID, u8 playerID)
{
    if (objectIDTable[object.id] == OBJECT_NONE)
        return NULL;
    Vec3 position((object.x * 16 + info.x) << 12, -((object.y * 16 + info.y) << 12), FX32(128));
    spawningFlags = flags;
    eventData[0] = object.events[0];
    eventData[1] = object.events[1];
    spawningEvents = 0;
    if (eventData[0] != 0)
        spawningEvents |= 1ULL << (eventData[0] - 1);
    if (eventData[1] != 0)
        spawningEvents |= 1ULL << (eventData[1] - 1);

    Actor* actor = Actor::spawnActor(objectIDTable[object.id], object.settings, &position, NULL, NULL, NULL);
    if (actor == NULL)
        return NULL;
    StageEntity* entity = static_cast<StageEntity*>(actor);
    if (object.id >= FIRST_ENTITY_OBJECT) {
        entity->viewID = viewID;
        entity->objectSpawnFlags = flags;
        entity->objectRespawnTimer = respawnTimer;
        entity->events.first = eventData[0];
        entity->events.second = eventData[1];
        entity->eventMask = spawningEvents;
        setObjectInfo(*entity, info);
        entity->updateStateID = StageEntity::UPDATE_MAIN;
        entity->spawnPlayerID = playerID;
    }
    *flags |= OBJECT_SPAWNED;
    return entity;
}
