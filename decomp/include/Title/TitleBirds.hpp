#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

class TitleDemo;

// Two birds, object 313: they fly in, and away when the thunder comes.
class TitleBirds : public Actor {
public:
    class Bird {
    public:
        typedef void (Bird::*StateFunction)();

        enum State {
            STATE_AWAY,
            STATE_FLYING_IN,
            STATE_FLYING,
            STATE_FLEEING,
            STATE_COUNT
        };

        struct Settings {
            u8 startX;              // pixels left of the picture
            s8 startY;
            s16 fleeDirection;
        };

        u8 state;                   // State
        u8 number;
        s16 flutterAngle;
        s16 direction;              // around y
        fx32 speed;
        fx32 flutterSpeed;          // up and down
        fx32 scale;
        Vec3 position;

        Bird();
        ~Bird();

        void init(s32 birdNumber);
        void update();

        static const Settings settings[];              // by number

    private:
        void updateFleeing();
        void updateFlying();
        void updateFlyingIn();
        void updateAway();

        static const StateFunction stateFunctions[STATE_COUNT];
    };
    CHECK_SIZEOF(Bird, 0x24);

    enum { BIRD_COUNT = 2 };

    ModelAnm model;
    TitleDemo* demo;
    Bird birds[BIRD_COUNT];

    TitleBirds();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TitleBirds();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    static TitleBirds* instance;
};
CHECK_SIZEOF(TitleBirds, 0x214);

inline bool isSet(const TitleBirds::Bird::StateFunction& function) { return *(const u32*)&function != 0; }
