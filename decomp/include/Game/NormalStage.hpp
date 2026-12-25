#pragma once

#include "Types.hpp"

class StageScene;

// What a stage of the normal game needs: the counterpart of VSStage. StageIntroScene loads the first area, before the
// stage's scene is there.
namespace NormalStage {

void loadFiles();                       // before each stage
void unloadFiles();                     // when the stage doesn't begin after all

void openStage(u32 settings);           // loads the area and finds out where the players come in
void openArea(StageScene* scene);       // makes what is always there; loads the area too when it isn't the stage's first
void closeArea();

// From one of these to the next.
extern fx32 openingZoom;
extern fx32 entranceZoom;               // what the opening's zoom goes to
extern u8 entrances[2];                 // the players'

}
