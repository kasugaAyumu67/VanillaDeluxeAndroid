#pragma once

#include "Math/Vec.hpp"
#include "Minigame/DataFile.hpp"
#include "Minigame/GameProfile.hpp"
#include "Minigame/Model.hpp"
#include "Minigame/SpriteAnimation.hpp"
#include "Minigame/SpritePool.hpp"
#include "Minigame/VersusGame.hpp"

namespace Minigame {

// ov129, SCENE_VS_SNOWBALL_SLAM: two teams of Yoshis throw snowballs at each other from the two screens. A hit is five points,
// one of the other team's snowmen one point; a broken snowman of one's own is new snowballs. With three or four players a
// roulette makes the teams.
//
// In the 3D picture (0, 0) is the middle between the two screens, y goes up; a pixel is FX32(1). Team 0 is on the lower screen,
// team 1 on the upper one, but each player sees their own team below: for the others the whole picture is turned around.
class SnowballSlam : public VersusGameDouble3D {
public:
    typedef void (SnowballSlam::*StateFunction)();

    enum Team { LOWER_TEAM, UPPER_TEAM, TEAM_COUNT };
    enum {
        PLAYER_COUNT = 4,
        SNOWBALL_COUNT = 32,
        SNOWMAN_COUNT = 6,
        POINTS_COUNT = 8,
        ARRANGEMENT_COUNT = 3               // how three or four players can be two teams
    };

    class Snowball;

    // What a snowball can hit: all of them are in a list.
    class Target {
    public:
        Target* next;

        virtual bool hit(Snowball* ball) = 0;       // true: that was the end of the ball

        void add();

        static Target* first;
    };
    CHECK_SIZEOF(Target, 8);

    class Yoshi : public Target {
    public:
        typedef void (Yoshi::*StateFunction)();

        StateFunction state;
        BlendModelAnm body;
        BlendModelAnm head;                         // stands where the body's joint for it is
        SpriteAnimation walkMark;                   // where this console's player sends the Yoshi,
        SpriteAnimation throwMark;                  // and where the snowball goes
        u8 unk218[0x30];
        u32 stepSound;
        s32 player;                                 // -1: not set up
        s32 ballsLeft;
        s32 invincibleTimer;                        // after a hit
        s32 noBallsTimer;                           // the number of balls blinks
        BOOL showsName;                             // until the player does something
        Vec3 position;
        Vec3 target;                                // to walk to
        Vec3 throwTarget;
        Vec3s rotation;
        Vec2s throwTouch;                           // on the screen
        Vec2s walkTouch;
        s16 direction;                              // to turn to

        Yoshi() { player = -1; }
        virtual ~Yoshi();
        virtual bool hit(Snowball* ball);

        void updateMatrix();
        void draw();
        void update();
        void reset();
        void setup(s32 player);
        bool areBallsVisible();

        // States.
        void updateLose();
        void startLose(s32 pose);
        void updateWin();
        void startWin();
        void updateHit();
        void startHit();
        void updateThrow();
        void startThrow();
        void updateWalk();
        void startWalk();
        void updateStand();
        void startStand();
        void updateEnter();                         // walks to the starting place
        void startEnter();
        void updateWait();                          // nothing can be done
        void startWait();

        // Of all.
        static void drawAll();
        static void updateAll();
        static void waitAll();
        static void standAll();
        static void enterAll();
        static void resetAll();
        static void init(Yoshi* yoshis, s32 count);

        // Callbacks of the 3D library.
        static void initBody(NNSG3dRS* state);
        void setPalette(NNSG3dRS* state);
        static void setPaletteCallback(NNSG3dRS* state);
        static void storeHeadMatrix(NNSG3dRS* state);

        static Yoshi* yoshis;
        static s32 count;
        static u32 paletteBase;                     // of the model's file

    private:
        void goOn();                                // after a hit or a throw
        bool isPressed() const;
    };
    CHECK_SIZEOF(Yoshi, 0x2A8);

    class Snowman : public Target {
    public:
        typedef void (Snowman::*StateFunction)();

        StateFunction state;
        SpriteAnimation sprite;
        SpriteAnimation arrow;                      // over the snowmen that are good for snowballs
        Vec2s screenPosition;
        Vec3 position;
        Vec2 scale;                                 // like drawPicture()'s: the larger, the smaller the snowman
        s32 unkA0;
        s32 timer;
        BOOL showsArrow;

        Snowman() { state = NULL; }
        ~Snowman() {}
        virtual bool hit(Snowball* ball);

        void draw();
        void update();
        void setup(const Vec2s& place);

        // States.
        void updateRevive();
        void startRevive();
        void updateGone();                          // somebody has taken the snow
        void startGone();
        void updateBroken();
        void startBroken();
        void updateStand();
        void startStand();
        void updateWait();
        void startWait();

        // Of all.
        static void meet(Yoshi* yoshi);             // stand in the way; broken ones are snowballs
        static void waitAll();
        static void standAll();
        static void hideArrows();                   // of this console's team
        static void showArrows();
        static void drawAll();
        static void updateAll();
        static void placeAll();
        static void init(Snowman* snowmen, s32 count);

        static Snowman* snowmen;
        static s32 count;
        static BOOL arrowsShown;                    // this console's player has no snowballs

    private:
        bool isOfPlayer(s32 player) const;
        bool isOfOwnTeam() const;
    };
    CHECK_SIZEOF(Snowman, 0xAC);

    class Snowball {
    public:
        ShapeModel model;
        Vec3 position;
        Vec3 velocity;
        Vec3 side;                                  // across the way it flies: how wide the trail is
        fx32 trailLength;                           // times the velocity
        BOOL used;
        s32 timer;                                  // frames until it is gone
        s32 player;                                 // who has thrown it

        Snowball() { used = false; }
        virtual ~Snowball();

        void draw();
        void update();
        bool checkTargets();
        void start(const Vec3& from, const Vec3& to, s32 player);
        void setup();

        static void drawAll();
        static void updateAll();
        static void removeAll();
        static void init(Snowball* snowballs, s32 count);
        static void throwOne(const Vec3& from, const Vec3& to, s32 player);

        static Snowball* snowballs;
        static s32 count;
    };
    CHECK_SIZEOF(Snowball, 0x50);

    // The names of a team and its score.
    class TeamScore {
    public:
        Vec2 position;                              // here in whole pixels
        s32 score;
        u32 players;                                // bits
        s16 arrowFrame;                             // around this console's team
        s16 arrowTimer;

        TeamScore() { score = 0; players = 0; }
        virtual ~TeamScore() {}

        void draw();
        void setup(const Vec2& position, u32 players);
    };
    CHECK_SIZEOF(TeamScore, 0x1C);

    // One in a SpritePool for some of a player's points.
    class PointsBase : public PooledSprite {
    public:
        struct Arguments {
            Vec2 position;
            s16 player;
            s16 points;
        };

        PointsBase() {}
        ~PointsBase() {}
        virtual void spawn(const void* arguments);
        virtual void setup(Vec2 position, s16 player, s16 points) = 0;

        static void spawnIn(SpritePool* pool, Vec2 position, s16 player, s16 points);
    };
    CHECK_SIZEOF(PointsBase, 0x20);

    // "+5", goes up.
    class Points : public PointsBase {
    public:
        s16 player;
        Vec2 target;
        s16 points;

        Points() {}
        ~Points() {}
        virtual void update();
        virtual void draw();
        virtual void setup(Vec2 position, s16 player, s16 points);
    };
    CHECK_SIZEOF(Points, 0x34);

    // Finds the teams.
    class Roulette {
    public:
        typedef void (Roulette::*StateFunction)();

        StateFunction state;                        // NULL: it is over or was never there
        Vec2 position;
        s32 timer;
        s32 steps;                                  // until it stops
        s32 arrangement;                            // where it stops

        Roulette() {}
        ~Roulette() {}

        bool draw();                                // false: there is none
        bool update();                              // true: it is over
        void start(s32 arrangement);

    private:
        void updateShow();                          // the teams go to their places
        void startShow();
        void updateSpin();
        void startSpin();
        void updateMoveIn();
        void startMoveIn();
        bool spin();                                // true: it has stopped
    };
    CHECK_SIZEOF(Roulette, 0x20);

    StateFunction state;
    s32 arrangement;
    s16 seconds;                                    // that are left
    s16 frames;                                     // of the second
    s16 countdown;
    s16 startShown;                                 // the banner "Start!"
    Roulette roulette;
    Yoshi yoshis[PLAYER_COUNT];
    Snowball snowballs[SNOWBALL_COUNT];
    Snowman snowmen[SNOWMAN_COUNT];
    TeamScore teamScores[TEAM_COUNT];
    Points points[POINTS_COUNT];
    SpritePool pointsPool;

    SnowballSlam() {}
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~SnowballSlam();
    virtual void restart(s32 step);
    virtual bool isEndingDone(s32 step);
    virtual bool commitFrame();

    static Object* create();
    void loadFiles();

    // States.
    void updateEnd();
    void startEnd();
    void updateTimeUp();
    void startTimeUp();
    void updatePlay();
    void startPlay();
    void updateCountdown();
    void startCountdown();
    void updateRoulette();
    void startGame();

    static s32 getTeam(s32 player);                 // Team
    static bool isOpponent(s32 player);             // of this console's player
    static void addScore(s32 player, s32 number);
    static void showPoints(const Vec2s* place, s16 player, s16 points);     // and adds them
    static void burst(const Vec3& position);        // of snow

    // Between places on a player's screens and in the 3D picture.
    static void worldToScreen(s32 player, const Vec3* position, Vec2s* out);
    static void screenToWorld(s32 player, const Vec2s* place, Vec3* out);
    static void worldToScreen(const Vec3* position, Vec2s* out);            // as LOWER_TEAM sees it
    static void screenToWorld(const Vec2s* place, Vec3* out);
    static void turnToPlayer(s32 player, Vec2s* place);     // these two turn it around for UPPER_TEAM
    static void turnFromPlayer(s32 player, Vec2s* place);
    static void turnFromOpponent(s32 player, Vec2s* place);     // from an opponent's screen to this console's

    static const s32* places;                       // where each player starts, 0 to 3. Bit 0 is the Team
    static const s32 placesOf2[PLAYER_COUNT];
    static const s32 placesOf3[ARRANGEMENT_COUNT][PLAYER_COUNT];
    static const s32 placesOf4[ARRANGEMENT_COUNT][PLAYER_COUNT];
};
CHECK_SIZEOF(SnowballSlam, 0x2AC4);

inline bool isSet(const SnowballSlam::Roulette::StateFunction& state) { return *(const u32*)&state != 0; }

inline SnowballSlam* getSnowballSlam() { return (SnowballSlam*)VersusGame::current; }

extern GameProfile snowballSlamProfile;

// Sprites, tiles of FILE_SNOWBALL_SLAM_TILES.
extern GXOamAttr* snowballTeamsPicture;             // the ring around the roulette's teams
extern GXOamAttr* snowballPicture;                  // for the number that are left
extern GXOamAttr* snowballNameArrows[4];            // of each player, above the name
extern const SpriteAnimation::Data snowmanAnimation;            // breaks
extern const SpriteAnimation::Data snowmanArrowAnimation;
extern const SpriteAnimation::Data snowballThrowAnimation;
extern const SpriteAnimation::Data snowballWalkAnimation;

}
