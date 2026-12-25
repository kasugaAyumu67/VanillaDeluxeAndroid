#pragma once

#include "Minigame/Camera.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/Quaternion.hpp"

namespace Minigame {

#define FLOWER_YOSHI_PETALS 22

// One that falls down.
class FlowerPetal {
public:
    Vec3 position;
    Vec3 velocity;
    Vec3 acceleration;
    Vec3 normal;                        // of its flat side: the air holds it back that way
    Quaternion rotation;
    s32 active;
    Model model;
    s16 timer;

    FlowerPetal();
    ~FlowerPetal();

    void create(void* modelData);
    void start(const Vec3& position, const Vec3& velocity);
    void update();
    void draw();
    void updateMatrix();
};
CHECK_SIZEOF(FlowerPetal, 0xE8);

// ov127: the Yoshi on the upper screen of Loves Me...?, who picks a petal of his own flower whenever a player does. A member
// of the game like CasinoLuigi.
class FlowerYoshi {
public:
    typedef void (FlowerYoshi::*StateFunction)();

    StateFunction updateFunction;
    FlowerPetal petals[FLOWER_YOSHI_PETALS];
    ModelAnm model;
    ModelFile modelFile;
    ModelFile petalFile;
    DataFile waitFile;                  // animations
    DataFile pickFile;
    DataFile likeFile;
    DataFile hateFile;
    Vec3 position;                      // these two are never used
    Vec3s rotation;

    FlowerYoshi();
    ~FlowerYoshi();

    bool create();                      // always true
    void update();
    void draw();
    void reset();                       // for another game: no petals

    void wait();
    void pickPetal();                   // and throws it
    void like();                        // "Loves me!"; he stays like this until reset()
    void hate();

    static void setupCamera(Camera* camera);

    // States.
    void updateWait();
    void updatePick();
    void updateLike();
    void updateHate();
};
CHECK_SIZEOF(FlowerYoshi, 0x14F0);

}
