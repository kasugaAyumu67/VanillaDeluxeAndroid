#pragma once

#include "Graphics/Particle.hpp"
#include "Graphics/WindowCtrl.hpp"
#include "Nitro/Gx.hpp"

class Actor;
class Object;

// The actors of the demo.
class TitleBirds;
class TitleBowserJr;
class TitleCloud;
class TitleFlower;
class TitleLogoModel;               // the sides of the logo's letters
class TitlePeach;
class TitlePlayer;
class TitleShell;
class TitleToads;

// Shakes the camera up and down, less and less.
class TitleShake {
public:
    enum Strength { NONE, STRONGEST, STRONG, LIGHT, LIGHTEST };

    s32 request;                    // Strength; waits until the last one is over
    fx32 offset;
    fx32 amplitude;
    fx32 amplitudeStep;
    s32 angle;
    s32 angleStep;

    void startLightest();
    void startLight();
    void startStrong();
    void startStrongest();
    void update();
    void reset();
};
CHECK_SIZEOF(TitleShake, 0x18);

// Which backgrounds are in front of the actors.
class TitlePlanes {
public:
    enum Order {
        ACTORS_IN_FRONT,
        ACTORS_BEHIND               // the castle: they run over the hill far away
    };

    s32 order;                      // Order

    void setActorsBehind();
    void setActorsInFront();
};

// Darkens the screens between the demo's parts. Of several requests in a frame the highest number wins.
class TitleFader {
public:
    enum Request { NONE, DEMO_IN, DEMO_OUT, LOGO_IN, LOGO_OUT };

    s32 request;                    // Request
    BOOL subScreen;                 // the lower screen as well
    s32 lastRequest;

    TitleFader();
    ~TitleFader();
    bool create();
    void start(s32 request, BOOL subScreen);        // Request
    void update();
    void enableBothScreens();       // for the next scene
};
CHECK_SIZEOF(TitleFader, 0xC);

// The logo at the end of the demo: "New", "Super" and "Mario Bros." fall down one by one.
class TitleLogo {
public:
    class Piece {
    public:
        typedef void (Piece::*StateFunction)();

        enum State {                // each piece has some of its own
            NEW_WAITS,
            NEW_FALLS,
            NEW_LIES,               // never begins
            SUPER_WAITS,
            SUPER_FALLS,
            SUPER_BOUNCES,
            SUPER_HANGS,            // tilted, until Mario hits it from below
            SUPER_IS_HIT,
            MARIO_BROS_WAITS,
            MARIO_BROS_FALLS,
            MARIO_BROS_STOPS,
            MARIO_BROS_STANDS,      // for a moment, then one of its ends falls
            MARIO_BROS_TIPS,
            MARIO_BROS_HANGS,
            MARIO_BROS_IS_HIT,
            RESTS,
            STATE_COUNT
        };

        s32 state;                  // State
        StateFunction updateFunction;
        s32 timer;                  // frames in this state
        fx32 y;                     // from its place, up is negative
        fx32 speed;
        fx32 acceleration;
        u16 angle;
        s16 angleSpeed;
        s16 angleAcceleration;
        s16 unk22;                  // set to 0 and never read
        BOOL tilted;                // drawn with the picture that is tilted already

        void updateRest();
        void updateMarioBrosHit();
        void updateMarioBrosHanging();
        void updateMarioBrosTipping();
        void updateMarioBrosStanding();
        void updateMarioBrosStopping();
        void updateMarioBrosFalling();
        void updateMarioBrosWaiting();
        void updateSuperHit();
        void updateSuperHanging();
        void updateSuperBouncing();
        void updateSuperFalling();
        void updateSuperWaiting();
        void updateNewLying();
        void updateNewFalling();
        void updateNewWaiting();

        void setInPlace();
        void switchState(s32 newState);     // State
        void update();
        void render(s32 pieceID);           // PieceID
        void reset(s32 pieceID);

        struct Start {
            fx32 y;
            s32 state;              // State
        };

        struct Picture {
            s32 object;             // of the layout
            GXOamAttr* oamAttrs;
            u8 palette;
            s8 x;
            s8 y;
        };

        static StateFunction updateFunctions[STATE_COUNT];
        static const Start starts[];        // by PieceID
        static const Picture pictures[][2]; // by PieceID and tilted
    };
    CHECK_SIZEOF(Piece, 0x28);

    enum PieceID { PIECE_NEW, PIECE_SUPER, PIECE_MARIO_BROS, PIECE_COUNT };

    Piece pieces[PIECE_COUNT];
    BOOL complete;                  // drawn as one picture, with the sides of its letters

    void loadLayout();
    void render();
    void setInPlace();
    void update();
    void reset();
};
CHECK_SIZEOF(TitleLogo, 0x7C);

// The clouds, which move at three speeds, and the water before the castle.
class TitleSky {
public:
    enum { FRAME_COUNT = 4, FRAME_SIZE = 0x800 };

    s32 current;                    // 1 or 2, which of the tables below the screen shows now: lines[1] or lines[0]; 0: none
    u16* lines[2];                  // for each line of the screen how far the background is to the left
    u8* waterTiles;                 // the frames, each 0x800 bytes
    fx32 nearX;                     // the clouds' own way
    fx32 farX;
    s32 frameTimer;
    s32 frame;

    void onVBlank();
    void updateLines();
    void destroy();
    void reset();
    void update();
    void create();
};
CHECK_SIZEOF(TitleSky, 0x20);

// The upper screen of the title and, when a new game begins, both the opening: Mario and Peach go for a walk, Bowser Jr.
// takes her away, and on the title screen the logo comes down.
class TitleDemo {
public:
    typedef void (TitleDemo::*StateFunction)();

    // The actors wait for these, and many of them begin when an actor is done.
    enum State {
        FADE_IN,
        WALK,                       // Mario and Peach walk to the right
        STOP,                       // the picture comes to a halt
        CLOUD_APPEARS,              // they notice it
        CLOUD_COMES,
        LIGHTNING,                  // over the castle; Mario runs there
        BOWSER_JR_COMES,            // to Peach, who is alone now
        KIDNAPPING,                 // Mario runs back
        MARIO_GONE,                 // after them, to the left
        CHASE,                      // from the left to the right
        CHASE_OVER,
        CHASE_OVER_LUIGI,           // the same when Luigi comes
        LUIGI_COMES,
        MARIO_RETURNS,              // to the middle, where they stop
        SHELL_COMES,
        LOGO_FALLS,                 // from the bang the shell ended with
        MARIO_JUMPS,                // against the logo
        LOGO_HIT,
        UNUSED_18,
        LOGO_SET,                   // all of it is there
        LUIGI_STAYS,
        LUIGI_LEAVES,
        LOGO_SHOWN,
        HILL_CHASE,                 // all of them run over the hill far behind
        HILL_CHASE_ENDS,
        RESTART,                    // when the screen is dark
        SKIP,                       // somebody pressed a button: to the logo when the screen is dark
        LOGO_ONLY,                  // until nobody has touched anything for some time
        LOGO_ONLY_ENDS,
        LEAVE,                      // to the world map
        STATE_COUNT
    };

    s32 state;                      // State
    StateFunction updateFunction;
    TitlePlayer* player;
    TitlePlayer* luigi;             // NULL when a game with Luigi begins
    TitleBowserJr* bowserJr;
    TitlePeach* peach;
    TitleShell* shell;
    TitleCloud* cloud;
    TitleToads* toads;
    TitleLogoModel* logoModel;
    TitleFlower* leftFlower;
    TitleFlower* rightFlower;
    TitleBirds* birds;
    s32 timer;                      // frames in this state
    fx32 scrollSpeed;
    fx32 scrollX;
    TitleLogo logo;
    TitleShake shake;
    TitleFader fader;
    WindowCtrl windows;
    TitlePlanes planes;
    TitleSky sky;
    Particle::Handler particles;
    u8 character;                   // Character
    bool luigiComes;                // this time; one time in four
    bool paused;                    // the actors stand still
    bool hidden;                    // the actors aren't drawn

    TitleDemo();
    virtual ~TitleDemo();

    void brushFlowers(Actor* actor);                // when it runs past them
    void skip();
    void updateScroll();
    void updateState();
    void switchState(s32 newState);                 // State

    void updateNothing();
    void updateLogoOnly();
    void updateSkip();
    void updateRestart();
    void updateHillChaseEnd();
    void updateLogoShown();
    void updateLuigiStay();
    void updateLogoFall();
    void updateLuigiChaseOver();
    void updateChaseOver();
    void updateMarioGone();
    void updateLightning();
    void updateCloudComing();
    void updateCloudAppearing();
    void updateStop();
    void updateWalk();
    void updateFadeIn();

    void update();
    void render();
    void enableFading();
    void destroy();
    void restart();
    void showLogo();
    void spawnActors();
    void loadFiles();
    void loadSprites();
    void loadBackgrounds();
    void create(Object* scene);

    static StateFunction updateFunctions[STATE_COUNT];
    static TitleDemo* instance;     // both the same
    static TitleDemo* current;
    static Object* scene;           // the one it belongs to; settings other than 0: the opening of a new game
    static BOOL first;              // the logo has not made way for the demo yet
    static u16 backdropColor;       // black
};
CHECK_SIZEOF(TitleDemo, 0x908);
