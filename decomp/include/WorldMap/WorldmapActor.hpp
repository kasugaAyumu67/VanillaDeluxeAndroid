#pragma once

#include "Entity/Actor.hpp"
#include "Entity/Process.hpp"
#include "Graphics/Animation.hpp"
#include "WorldMap/WorldMap.hpp"
#include "WorldMap/WorldmapEntityModel.hpp"
#include "WorldMap/WorldmapPlayerModel.hpp"

// The world map itself: its models, the player who walks on it, the Hammer Bros. and flying blocks, and all that
// happens there after a stage. WorldMap::mapActor.
class WorldmapActor : public Actor {
public:
    enum { OBJECT_ID = 319 };

    enum State {
        STATE_STAND,                    // the player chooses where to go
        STATE_GO_TO_STAGE,
        STATE_WALK,
        STATE_WALK_BACK,                // to where he came from: he left the stage
        STATE_LEAVE_BUILDING,           // a tower or castle, then along his way
        STATE_ENTER_BUILDING,
        STATE_ENTER_STAGE,
        STATE_ACTORS_WALK,
        STATE_ACTOR_BEATEN,
        STATE_UNLOCK_PATHS,
        STATE_HOUSES_GO,
        STATE_HOUSE_COMES,              // to the arrow where the world begins
        STATE_LOOK_AROUND,              // with L and R
        STATE_LOOK_BACK,
        STATE_BOWSER_JR,
        STATE_NEXT_WORLD,
        STATE_OPEN_SIGN,
        STATE_SIGN_DIALOG,
        STATE_BRIDGE_RISES,             // to the last castle
        STATE_ALL_COINS_SPENT,
        STATE_COUNT
    };

    enum DiscState {                    // of a node
        DISC_DONE,
        DISC_CLOSED,
        DISC_ARROW,
        DISC_OPEN,
        DISC_HIDDEN,
        DISC_MODELS = DISC_HIDDEN
    };

    enum HouseFlag {
        HOUSE_SHOWN = 1,
        HOUSE_BASE = 2,
        HOUSE_CHANGES = 4,              // it has houseScale
        HOUSE_LEAVES = 8,               // its base too
        HOUSE_AT_ARROW = 0x10,
        HOUSE_BLUE = 0x20
    };

    enum HouseModel {
        MODEL_RED_HOUSE,
        MODEL_GREEN_HOUSE,
        MODEL_YELLOW_HOUSE,
        MODEL_HOUSE_BASE,
        MODEL_BLUE_HOUSE,
        HOUSE_MODELS
    };

    enum Tower { TOWER_1, TOWER_2, CASTLE, FINAL_CASTLE };
    enum TowerFlag {
        TOWER_SHOWN = 1,
        TOWER_FALLS = 2,
        TOWER_FALLEN = 4,
        TOWER_OPENED = 8,               // by the player
        TOWER_OPENED_BY_JR = 0x10,
        TOWER_MAKES_SOUND = 0x20,       // it still has to
        TOWER_IS_RUIN = 0x40,
        TOWER_MOVES = TOWER_FALLS | TOWER_FALLEN | TOWER_OPENED | TOWER_OPENED_BY_JR
    };
    enum TowerAnimation { TOWER_ANIM_FALLS, TOWER_ANIM_RUIN, TOWER_ANIM_OPENS, TOWER_ANIM_RUIN_OPENS };

    enum BridgeFlag { BRIDGE_EXISTS = 1, BRIDGE_SHOWN = 2, BRIDGE_RISES = 4, BRIDGE_READY = 8 };
    enum PlayerFlag { PLAYER_IN_PIPE = 1, PLAYER_FROZEN = 2 };  // both stop his animation
    enum SaveReason { SAVE_BOWSER_JR = 1, SAVE_TOWER_DONE = 2, SAVE_OFFERED = 4, SAVE_SIGN = 8, SAVE_TOWER_FELL = 0x10 };
    enum WalkEffects { WALK_JUMPS = 1, WALK_LANDS = 2 };
    enum Arrow { ARROW_LEFT = 1, ARROW_RIGHT = 2 };
    enum Route { ROUTE_START, ROUTE_TOWER, ROUTE_CASTLE, ROUTE_TOWER_2, ROUTE_FINAL_CASTLE };   // in WorldMap::routes
    enum { PATH_ALPHA_CLOSED = 8, PATH_ALPHA_OPEN = 30 };
    enum { DIRECTION_OF_WAY = 0xFF };   // as playerDirection: the player looks where the way goes

    enum { DISC_COUNT = 25, PATH_COUNT = 30, WALK_STEPS = 2, WALK_CHOICES = 12 };
    enum { STAYS = 0xFF };              // in actorWalks and as a node: none

    typedef void (WorldmapActor::*StateFunction)();

    WorldmapPlayerModel playerModels[2];
    WorldmapEntityModel actorModels[WORLDMAP_ACTORS];
    Model map;
    Model* pathModel;                   // the one with the paths and arrows: map
    AnimationCtrl mapJoints;
    AnimationCtrl mapTextures;
    AnimationCtrl mapPatterns;
    Model trees;                        // they dance to the music
    AnimationCtrl treesAnimation;
    AnimationCtrl treesPatterns;
    ModelAnm towers[WORLDMAP_TOWERS];   // by Tower
    ModelAnm bridge;
    Model discs[DISC_MODELS];           // by DiscState
    AnimationCtrl discPatterns[DISC_MODELS];
    Model signs[WORLDMAP_SIGNS];
    AnimationCtrl signAnimations[WORLDMAP_SIGNS];
    AnimationCtrl signPatterns[WORLDMAP_SIGNS];
    Model houses[HOUSE_MODELS];         // by HouseModel
    Model textWindow;
    ModelAnm playerWay;                 // its joint goes the way from one node to the next
    ModelAnm actorWays[WORLDMAP_ACTORS];
    const WorldmapStep* step;           // of the player's way out of a building
    Vec3 playerPosition;
    Vec3 actorPositions[WORLDMAP_ACTORS];
    Vec3 actorOffsets[WORLDMAP_ACTORS]; // from their nodes
    Vec3 actorWanders[WORLDMAP_ACTORS]; // the same, while they walk to and fro there
    Vec3 playerScale;
    Vec3s unk1E9C;
    Vec3 unk1EA8;
    Vec3s unk1EB8;
    Vec3 scroll;                        // x: the slowest, and by hand; y: factor; z: the fastest
    Vec3 cameraMove;                    // x: factor; y: the fastest; z: the slowest
    Vec3 towerPositions[WORLDMAP_TOWERS];
    Vec3 signPositions[WORLDMAP_SIGNS];
    Vec3s signRotations[WORLDMAP_SIGNS];
    Vec3 housePositions[WORLDMAP_HOUSES];
    Vec3 houseScale;                    // of those that change
    Vec3 bridgePosition;
    Vec3 textWindowScale;               // z: its alpha, 28.4
    Vec2 arrowOffset;                   // of the arrows at the screen's edges, in pixels
    const WorldmapLink* link;           // the player goes there
    StateFunction updateFunction;
    s32 state;                          // State
    BOOL stateChanged;
    s32 actorBackwards[WORLDMAP_ACTORS];        // -1: the actor isn't there
    s32 unk2088[2];
    fx32 actorFrames[WORLDMAP_ACTORS];  // where they are on their ways
    fx32 actorSpeeds[WORLDMAP_ACTORS];
    fx32 actorTargetFrames[WORLDMAP_ACTORS];
    fx32 wanderSpeeds[WORLDMAP_ACTORS];
    BOOL playerBackwards;
    s32 unk20B4;
    fx32 playerFrame;
    fx32 playerTargetFrame;
    fx32 playerAnimationSpeed;
    fx32 pipeScale;
    u32 playerFlags;                    // PlayerFlag
    fx32 buildingScale;                 // the player gets smaller on his way into a building
    s32 openPathID;                     // polygon IDs, by how a path looks
    s32 closedPathID;
    s32 changingPathID;
    s32 mapID;
    s32 unk20E0;
    fx32 cameraZ;
    fx32 cameraTargetX;
    fx32 cameraTargetZ;
    fx32 cameraTargetZoom;
    fx32 shake;                         // of the camera while the bridge rises; how high the sign stood
    fx32 lastY[WORLDMAP_ACTORS];        // of what walks: the actors, or the player as the first
    s32 actorTypes[WORLDMAP_ACTORS];    // MainSave::WorldmapActor::Type
    s32 pathNodes[PATH_COUNT];          // in pathModel, -1: none
    s32 pathAlphas[PATH_COUNT];
    s32 arrowMaterials[2];              // in pathModel, -1: none
    s32 unk2200;
    s32 keyDelay;                       // until a held direction counts
    s32 timer;
    s32 counter;                        // of what a state goes through; the answer to the sign's question
    s32 unk2210;
    s32 sign;                           // in WorldMap::signs
    s32 signPath;
    s32 phase;                          // of the state
    s32 phaseTimer;
    s32 unk2224;
    s32 worldParticles[2];              // -1: none
    u32 worldEmitters[2];
    u32 torchEmitters[2][3];
    u32 dustEmitters[WORLDMAP_ACTORS];  // where something walks, see lastY
    u32 sparkleEmitters[2][2];          // at nodes that open; only the first of each is used
    s32 signCost;                       // star coins
    s32 route;                          // Route
    s32 mapJointsFile;                  // file IDs; 0: the world has none
    s32 mapTexturesFile;
    s32 mapPatternsFile;
    s32 treesFile;
    s32 treesAnimationFile;
    s32 treesPatternsFile;
    s32 towerFile;
    s32 castleFile;
    s16 actorYaws[WORLDMAP_ACTORS];
    s16 actorYawDelays[WORLDMAP_ACTORS];
    s16 actorYawSpeeds[WORLDMAP_ACTORS];        // of a flying block: where on its circle it is
    u16 arrowAngle;
    u32 towerFlags[WORLDMAP_TOWERS];    // TowerFlag
    u8 discStates[DISC_COUNT];          // DiscState, by node
    u8 signShown[WORLDMAP_SIGNS];
    u8 houseFlags[WORLDMAP_HOUSES];     // HouseFlag
    u8 actorJumps[WORLDMAP_ACTORS];     // on their ways, from one height to another
    u8 actorWalks[WORLDMAP_ACTORS][WALK_STEPS];         // where they go: numbers of the nodes' links, or STAYS
    u8 actorSteps[WORLDMAP_ACTORS];     // the next in actorWalks
    u8 actorWalking[WORLDMAP_ACTORS];
    bool pathsUnlock;                   // these are due, one after the other
    bool housesGo;
    bool newStageDone;
    u8 saveReasons;                     // SaveReason
    u8 unk22E4;
    u8 bridgeFlags;                     // BridgeFlag
    u8 node;                            // where the player is or goes
    u8 fadeStep;                        // of the paths that appear
    u8 playerID;                        // Character
    u8 playerMini;                      // bool
    u8 playerJumps;                     // bool
    bool towerFalls;
    u8 unk22EC[2];
    bool signAffordable;
    u8 stateValue;                      // of the state: whether the player is in a pipe, how loud the bridge is
    bool houseComes;
    u8 arrowHouse;                      // the number of the house at the arrow
    u8 unlockedNode;                    // where the new path goes
    u8 playerDirection;                 // WorldmapDirection, or DIRECTION_OF_WAY
    bool startsMusic;
    bool treesDance;
    bool treesWait;
    u8 unk22F7;
    bool leavesBuilding;
    u8 unk22F9;
    bool towerIsDown;                   // nothing has to wait for it
    u8 arrows;                          // Arrow

    WorldmapPlayerModel& playerModel() { return playerModels[playerID]; }

    WorldmapActor();
    virtual s32 onCreate();
    virtual s32 onDestroy();
    virtual s32 onUpdate();
    virtual s32 onRender();
    virtual void onCleanupResources();
    virtual bool onPrepareResources();
    virtual ~WorldmapActor();

    void renderTextWindow(fx32 scale);

    void updateState();
    void setState(s32 state);

    static Object* construct();
    static const ActorProfile profile;
    static bool loadFiles();
    static u32 chooseRespawnNode();     // for a map actor in Save::mainSave.actorRespawnWorld; 0xFF: none

private:
    // The parts of onCreate, in this order.
    void initScene(u32 world);
    void initLeavesBuilding();
    void initMap();
    void initPlayer();
    void respawnActors();
    void initActors(u32 world);
    void openFirstPaths(u32 world);
    void initHouses(u32 world);
    void initToadHouse(u32 world, s32 house);
    void initArrowHouse(u32 world, s32 house);
    void initTowers(u32 world);
    s32 getTower(u8 nodeType) const;    // -1: none
    void initBridge();
    void noteNewStage(u32 world);
    void openPaths(u32 world);
    void initPaths(u32 world);
    void initArrows();
    void initSigns(u32 world);
    void chooseFirstState();

    // The parts of onUpdate and onRender.
    void updateTrees();
    void updateTowers();
    void fallTower(s32 tower);
    void updateActors();
    void wander(s32 actor);
    void turn(s32 actor);
    static void restart(AnimationCtrl& animation);
    bool isCameraFree() const;          // it isn't where the player is
    void renderPlayer(const MtxFx43& playerPlace);
    void renderActor(s32 actor, const MtxFx43& mapMatrix, const Vec3& size);
    void renderHouse(s32 house, u32 world, Vec3& size);
    void renderAt(Model& model, const Vec3& place);

    static void pathCallback(NNSG3dRS_* rs);
    void setPathAlpha(NNSG3dRS_* rs);
    void createTowerParticle(s32 tower);
    void setCurrentNodeType(s32 node);
    static u8 getStageDisc(s32 node);   // open when a path to it is
    static void showNodeOpens(s32 node);
    void emitSparkles();                // at the nodes that open now
    void updateDiscs(BOOL effects);

    // What comes next: these go into its state and return true.
    bool tryEnterStage();
    bool tryAllCoinsSpent();
    bool tryLeaveBuilding();
    bool tryActorsWalk();
    bool trySaveDialog();               // it needs no state: false
    bool tryHouseComes();
    bool tryHousesGo();
    bool tryUnlockPaths(fx32 cameraX);  // 0: from the player's node
    bool tryBowserJr();                 // or the way to the next world
    static bool noteNew(u16& worldFlags, u16 nodeFlag, u16 seen, u16 done);
    static void findActorAtPlayer();

    // The states, from the last to the first.
    void updateAllCoinsSpent();
    void beginAllCoinsSpent();
    void updateBridgeRises();
    void beginBridgeRises();
    void updateSignDialog();
    void beginSignDialog();
    void updateOpenSign();
    void beginOpenSign();
    void updateNextWorld();
    void beginNextWorld();
    void updateBowserJr();
    void beginBowserJr();
    void updateLookBack();
    void beginLookBack();
    void updateLookAround();
    void beginLookAround();
    void updateHouseComes();
    void beginHouseComes();
    void updateHousesGo();
    void beginHousesGo();
    void updateUnlockPaths();
    void beginUnlockPaths();
    void updateActorBeaten();
    void beginActorBeaten();
    void updateActorsWalk();
    void beginActorsWalk();
    void updateEnterStage();
    void beginEnterStage();
    void updateEnterBuilding();
    void beginEnterBuilding();
    void updateLeaveBuilding();
    void beginLeaveBuilding();
    void updateWalk();
    void beginWalk();
    void updateGoToStage();
    void beginGoToStage();
    void updateStand();
    void beginStand();

    bool fadePathsIn();                 // true when they are there
    void aimCamera(s32 node);           // between it and the player's
    bool moveCamera(fx32 x, fx32 zoom, fx32 z);         // true when it is there
    bool moveCameraToTarget();
    bool moveCameraBack();
    bool scrollCamera(fx32 x);

    // What happens when paths open; the last two are true at their end.
    void beginSparkles();
    bool updateSparkles();
    bool waitForPaths();
    fx32 getPipeEnd() const;            // the frame at which the player comes to the other pipe
    void initWay(u8 path);
    void startStep();
    void stopPlayer();
    bool walkPlayer(u32 effects);       // true at the end of the way
    void scalePlayer(fx32 scale);
    void updateBuildingScale();
    void openTower(s32 tower, u32 flag);
    void emitJump();
    void askForStarCoins(bool affordable, u8 direction);
    fx32 getActorSpeed(s32 actor, u8 target);   // faster far away from the player
    bool moveActor(s32 actor);          // true when it is there
    void stopActor(s32 actor);
    void startActor(s32 actor, const WorldmapLink* link);

    // Where the map actors go: over one or two links to a stage where the other isn't.
    void chooseActorWalks();
    static void chooseWalk(u8* walk, s32 actor, const u8* walks, u8* ends, s32* nodes, BOOL avoidOther);
    static void takeWalk(u8* walk, s32 actor, s32 choice, const u8* walks, const u8* ends, s32* nodes, BOOL avoidOther);
    static s32 getWalkIndex(s32 actor, s32 choice, s32 step);
    static bool isOtherActorAt(s32 node, s32 actor, const s32* nodes);
    static bool canActorUse(const WorldmapLink* link);
    static bool canActorStay(const WorldmapLink* link);

    static bool isActorAt(u32 world, u32 node);
    static u32 findRespawnNode();
    static bool canRespawn(u32 world, u32 respawnWorld, u32 node);
    static bool isWayOpen(u32 world, const WorldmapLink* link);
    static bool isEndFree(u32 world, const WorldmapLink* link);

    static StateFunction beginFunctions[STATE_COUNT];
    static StateFunction updateFunctions[STATE_COUNT];

    static const u32 dustParticles[2];          // by playerMini
    static const u32 jumpParticles[2];
    static const u32 torchParticles[3];
    static const u32 towerParticles[WORLDMAP_TOWERS];
    static const u32 houseFiles[4];             // WorldMap::ModelFile
    static const u32 directionKeys[4];          // by WorldmapDirection
    static const fx32 playerScales[7];          // by PowerupState
    static const s32 weatherParticles[8];       // by world, -1: none
    static const u32 bridgeParticles[8];
    static const u32 stepSounds[8];             // by world
    static const u32 houseParticles[3][3];
    static const fx32 houseShrink[11];          // houseScale in each frame; -1 ends
    static const s32 emitterParticles[8][2];    // by world, -1: none
    static const fx32 playerRotations[4][9];    // by WorldmapDirection
    static const fx32 houseGrowth[36];          // like houseShrink: x and z
    static const fx32 houseHeights[36];
    static const char pathNodeFormat[];
    static const char leftArrowName[];
    static const char leftArrowNameA[];
    static const char rightArrowName[];
    static const char rightArrowNameB[];
    static const char* const arrowNames[2][2];  // materials
    static const u8 bridgeNodes[5];             // beyond the bridge
    static const u8 pathAlphaSteps[13];         // 0 ends
    static Vec3 torchPositions[2];
};
CHECK_SIZEOF(WorldmapActor, 0x22FC);
