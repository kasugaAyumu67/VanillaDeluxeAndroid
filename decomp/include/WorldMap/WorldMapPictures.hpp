#pragma once

#include "Nitro/Gx.hpp"

// What the sprites on the world map's main screen look like. They are in ov054.
namespace WorldMapPictures {

extern GXOamAttr world[];               // the letter and the dash, on a stroke of color
extern GXOamAttr one[];                 // worlds and levels
extern GXOamAttr two[];
extern GXOamAttr three[];
extern GXOamAttr four[];
extern GXOamAttr five[];
extern GXOamAttr six[];
extern GXOamAttr seven[];
extern GXOamAttr eight[];
extern GXOamAttr letterA[];
extern GXOamAttr letterB[];
extern GXOamAttr letterC[];
extern GXOamAttr ghostHouse[];
extern GXOamAttr tower[];
extern GXOamAttr tower2[];
extern GXOamAttr castle[];
extern GXOamAttr finalCastle[];
extern GXOamAttr pipe[];
extern GXOamAttr cannon[];
extern GXOamAttr toadHouse[];
extern GXOamAttr fork[];                // no stage
extern GXOamAttr arrow[];               // where the world begins

extern GXOamAttr starCoinFound[];       // three, for the level's
extern GXOamAttr starCoinMissing[];
extern GXOamAttr starCoin[];            // next to the counter: it swings
extern GXOamAttr starCoins2[];          // the counter with two digits
extern GXOamAttr starCoins3[];          // three
extern GXOamAttr starCoinsSpent[];      // instead of the counter

extern GXOamAttr* all[47];              // as the file has them: first the digits
inline GXOamAttr** digits() { return all; }

extern GXOamAttr itemFrame[];           // around the item
extern GXOamAttr superMushroom[];
extern GXOamAttr fireFlower[];
extern GXOamAttr blueShell[];
extern GXOamAttr miniMushroom[];
extern GXOamAttr megaMushroom[];

extern GXOamAttr challengeMode[];       // of a secret challenge course: only this way
extern GXOamAttr leftArrow[];           // the map can be moved that way
extern GXOamAttr rightArrow[];

}
