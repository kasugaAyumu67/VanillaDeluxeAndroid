#pragma once

#include "Entity/Object.hpp"
#include "Entity/Process.hpp"
#include "Math/Vec.hpp"

// The lower screen on the world map: the whole world with its paths, and where the player and the map's actors are.
class WorldOverview : public Object {
public:
    enum { OBJECT_ID = 321 };
    enum { SCREEN_COUNT = 9 };                  // world 8 has two, before and after its first castle

    // When the icons blink.
    class Blinker {
    public:
        enum Speed { ACTOR_STANDS, PLAYER_STANDS, PLAYER_WALKS, SPEED_COUNT };

        u16 timers[SPEED_COUNT];
        u8 shown[SPEED_COUNT];

        Blinker();
        ~Blinker();
        void create();
        void update();

    private:
        static const u16 times[SPEED_COUNT][2]; // hidden, shown
    };

    // A picture of the lower screen's layout file at a node.
    class Icon {
    public:
        enum State { STATE_HIDDEN, STATE_SHOWN, STATE_BLINK_HIDDEN, STATE_BLINK_SHOWN, STATE_COUNT };
        typedef bool (Icon::*BeginFunction)(s32 node, u32 speed);
        typedef void (Icon::*UpdateFunction)(const Blinker& blinker);

        UpdateFunction updateFunction;
        Vec2s position;
        u32 picture;                            // in the layout file
        bool visible;
        u32 blinkSpeed;                         // Blinker::Speed

        Icon();
        ~Icon();
        void create(s32 state, s32 node, u32 picture, u32 speed);
        void update(const Blinker& blinker);
        void render();
        void setState(s32 state, s32 node, u32 speed);  // node: -1 to stay

    private:
        struct StateFunctions {
            BeginFunction begin;
            UpdateFunction update;
        };

        bool beginHidden(s32 node, u32 speed);
        bool beginShown(s32 node, u32 speed);
        bool beginBlinkHidden(s32 node, u32 speed);
        void updateBlinkHidden(const Blinker& blinker);
        bool beginBlinkShown(s32 node, u32 speed);
        void updateBlinkShown(const Blinker& blinker);
        void findPosition(Vec2s& position, s32 node);

        static StateFunctions states[STATE_COUNT];
    };
    CHECK_SIZEOF(Icon, 0x18);

    // A Hammer Bro. or a flying block.
    class ActorIcon : public Icon {
    public:
        enum State { STATE_STAND, STATE_WALK, STATE_COUNT, STATE_NONE = STATE_COUNT };
        typedef bool (ActorIcon::*BeginFunction)(const Blinker& blinker);
        typedef void (ActorIcon::*UpdateFunction)(const Blinker& blinker);

        UpdateFunction stateFunction;
        s32 index;                              // of the map's actors
        u32 state;
        u8 node;                                // MainSave::WorldmapActor::NONE: it is gone

        ActorIcon();
        ~ActorIcon();
        void create(s32 index, const Blinker& blinker);
        void update(const Blinker& blinker);
        void setState(s32 state, const Blinker& blinker);
        void show();                            // without blinking, while the player is there too
        void blink(const Blinker& blinker);     // again

    private:
        struct StateFunctions {
            BeginFunction begin;
            UpdateFunction update;
        };

        bool beginStand(const Blinker& blinker);
        void updateStand(const Blinker& blinker);
        bool beginWalk(const Blinker& blinker);
        void updateWalk(const Blinker& blinker);

        static StateFunctions states[STATE_COUNT];
    };
    CHECK_SIZEOF(ActorIcon, 0x2C);

    class PlayerIcon : public Icon {
    public:
        enum State { STATE_STAND, STATE_WALK, STATE_MEET, STATE_COUNT };
        typedef bool (PlayerIcon::*BeginFunction)(ActorIcon* actors, const Blinker& blinker);
        typedef void (PlayerIcon::*UpdateFunction)(ActorIcon* actors, const Blinker& blinker);

        UpdateFunction stateFunction;
        ActorIcon* actor;                       // at the same node
        u8 node;

        PlayerIcon();
        ~PlayerIcon();
        void create(const Blinker& blinker);
        void update(ActorIcon* actors, const Blinker& blinker);
        void setState(s32 state, ActorIcon* actors, const Blinker& blinker);

    private:
        struct StateFunctions {
            BeginFunction begin;
            UpdateFunction update;
        };

        bool beginStand(ActorIcon* actors, const Blinker& blinker);
        void updateStand(ActorIcon* actors, const Blinker& blinker);
        bool beginWalk(ActorIcon* actors, const Blinker& blinker);
        void updateWalk(ActorIcon* actors, const Blinker& blinker);
        bool beginMeet(ActorIcon* actors, const Blinker& blinker);
        void updateMeet(ActorIcon* actors, const Blinker& blinker);
        ActorIcon* findActor(ActorIcon* actors);

        static StateFunctions states[STATE_COUNT];
        static const u32 pictures[2];           // by player
    };
    CHECK_SIZEOF(PlayerIcon, 0x28);

    // A background in front of the world's covers the paths that aren't open yet.
    class Paths {
    public:
        struct Tile {
            u16 place;                          // in the background
            u16 tile;                           // 0: nothing covers the world here anymore
        };

        struct Piece {
            u32 paths;                          // that have to be open: a bit for each
            const Tile* tiles;
            u8 tileCount;
        };

        struct PieceList {
            const Piece* const* pieces;
            u8 count;
        };

        u32 uncovered;                          // a bit for each path

        Paths();
        ~Paths();
        void create();
        void update();

    private:
        bool uncover(u32 paths);                // whether something changed
        void setTiles(const Tile* tiles, u8 count);
        static u32 getOpenPaths();
        static const PieceList* getPieces(u32 world);

        static const PieceList* const pieceLists[SCREEN_COUNT];
    };

    struct NodePositions {
        const Vec2s* positions;
        u8 count;
    };

    ActorIcon actors[2];
    PlayerIcon player;
    Paths paths;
    Blinker blinker;

    WorldOverview();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual ~WorldOverview();

    static Object* construct();
    static const ObjectProfile profile;
    static u32 getMaskFile(u32 world);          // the background that covers the paths
    static u32 getScreenFile(u32 world);        // the one with the world
    static u32 getScreen(u32 world);

private:
    static const u32 screenFiles[SCREEN_COUNT];
    static const u32 maskFiles[SCREEN_COUNT];
    static const NodePositions nodePositions[SCREEN_COUNT];
};
CHECK_SIZEOF(WorldOverview, 0xEC);
