#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"

class TitleDemo;

// Five Toads who run out of the castle and around in front of it, object 310.
class TitleToads : public Actor {
public:
    class Toad {
    public:
        typedef void (Toad::*StateFunction)();

        enum State {
            STATE_HIDDEN,
            STATE_COMING_OUT,
            STATE_RUNNING_ABOUT,
            STATE_CALLING,
            STATE_COUNT
        };

        enum Move {
            MOVE_HOP,
            MOVE_HOP_ALONG,
            MOVE_RUN_AROUND,
            MOVE_RUN_ASIDE,
            MOVE_WAVE,              // leans to the left and right, towards the camera
            MOVE_GO_HOME            // back to the castle's door
        };

        struct Settings {
            u8 startX;
            s16 startY;
            u8 x;
            s16 y;
            s8 speed;               // on the way home, in 1/100 of a pixel
        };

        u8 state;                   // State
        u8 number;
        u16 waitFrames;
        s16 heading;                // around y
        s16 tilt;                   // around z
        s16 targetTilt;
        s16 homeHeading;
        u8 move;                    // Move
        s8 side;                    // 1 or -1
        s32 timer;
        s32 moveTimer;
        fx32 scale;
        fx32 hopVelocity;
        fx32 floorY;
        fx32 gravity;
        Vec3 position;              // y is where on the hill, further away is higher

        Toad();
        ~Toad();

        void init(s32 toadNumber);
        void update();

        static const Settings settings[];              // by number

    private:
        void keepOnHill();
        void keepInFront();
        void startOneOf(s32 move1, s32 move2, fx32 velocity, bool chooseSide);
        void start(s32 newMove, fx32 velocity);
        bool updateHop();           // true when it lands
        s16 getHeading(const Vec3& from, const Vec3& to);
        static void addSine(fx32& value, fx32 factor, s16 angle);
        static void addCosine(fx32& value, fx32 factor, s16 angle);

        void updateCalling();
        void updateRunningAbout();
        void updateComingOut();
        void updateHidden();

        static const StateFunction stateFunctions[STATE_COUNT];
    };
    CHECK_SIZEOF(Toad, 0x38);

    enum { TOAD_COUNT = 5 };

    ModelAnm model;
    TitleDemo* demo;
    Toad toads[TOAD_COUNT];

    TitleToads();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual bool onPrepareResources();
    virtual ~TitleToads();

    static bool loadResources();
    static Object* construct();
    static const ActorProfile profile;

    void reset();                   // back to the demo's beginning

private:
    static TitleToads* instance;
};
CHECK_SIZEOF(TitleToads, 0x2E4);

inline bool isSet(const TitleToads::Toad::StateFunction& function) { return *(const u32*)&function != 0; }
