#pragma once

#include "Entity/List.hpp"
#include "System/Heap.hpp"

enum BaseReturnState {
    STATE_PRE_FAILED,               // the pre function said no
    STATE_FAILED,
    STATE_SUCCESS,
    STATE_WAITING                   // -1 from the on function: again in the next frame
};

enum ObjectState {
    OBJECT_NOT_CREATED,
    OBJECT_ACTIVE,
    OBJECT_DEAD
};

enum ObjectType {
    OBJECT_OTHER,
    OBJECT_SCENE,
    OBJECT_ACTOR
};

enum ProfileStep {                  // what spawn() is doing, for crash screens
    PROFILE_NONE,
    PROFILE_LOAD_OVERLAY,
    PROFILE_SET_PARAMS,
    PROFILE_CONSTRUCT,
    PROFILE_CREATE
};

enum SkipFlag {
    SKIP_UPDATE = 1,
    SKIP_UPDATE_INHERITED = 2,      // because the parent skips it
    SKIP_RENDER = 4,
    SKIP_RENDER_INHERITED = 8
};

struct ProcessLink {
    SceneNode linkConnect;
    PriorityNode linkExecute;       // in the create, update or delete list
    PriorityNode linkDraw;          // in the render list
    ProcessNode linkIdLookup;

    ProcessLink(Base* base);
};
CHECK_SIZEOF(ProcessLink, 0x40);

typedef bool (Base::*BasePreFunction)();
typedef s32 (Base::*BaseOnFunction)();
typedef void (Base::*BasePostFunction)(BaseReturnState);
typedef u32 (*OverlayLoadFunction)(u16 objectID);
typedef void (*OverlayUnloadFunction)(u16 objectID);

// A list of steps to load something in, run one a frame.
class StepLoader {
public:
    enum State { IDLE, LOADING, DONE };

    s16 state;
    s16 step;
    void** steps;                   // ends with NULL
    u16 unused[3];
    u16 counter;                    // of the current step

    virtual ~StepLoader();
    virtual s32 run(void* step);    // the new state
    virtual void undo(void* step);

    bool update();                  // false while loading
    s16 advance(bool all);
    void undoAll();
};

// Everything the process manager runs: scenes and actors. Each of the on functions runs between its pre function,
// which can keep it from running, and its post function, which hears how it went.
class Base {
public:
    u32 guid;
    u32 settings;
    u16 id;                         // which class it is: an index in the process table
    u8 state;                       // ObjectState
    bool destroyFlag;
    bool pendingUpdateFlag;
    bool pendingCreateFlag;
    u8 type;                        // ObjectType
    u8 skipFlags;
    ProcessLink link;
    StepLoader* loader;             // never set
    FrameHeap* resourcesHeap;

    Base();
    virtual s32 onCreate();         // 0 to try again in the next frame
    virtual bool preCreate();
    virtual void postCreate(BaseReturnState state);
    virtual s32 onDestroy();
    virtual bool preDestroy();
    virtual void postDestroy(BaseReturnState state);
    virtual s32 onUpdate();
    virtual bool preUpdate();
    virtual void postUpdate(BaseReturnState state);
    virtual s32 onRender();
    virtual bool preRender();
    virtual void postRender(BaseReturnState state);
    virtual void onCleanupResources();
    // Call onPrepareResources() with a heap of its own; the entity goes when that fails.
    virtual bool prepareResourcesSafe(u32 size, Heap* parent);      // makes the heap larger when the size isn't right
    virtual bool prepareResourcesFast(u32 size, Heap* parent);
    virtual bool onPrepareResources();
    virtual ~Base();

    void* operator new(__SIZE_TYPE__ size) throw();         // from the game heap, cleared
    void operator delete(void* block);

    void create();
    void destroy();                 // at the end of the frame
    s32 processCreate();
    s32 processUpdate();
    s32 processRender();
    s32 processDestroy();
    s32 process(BaseOnFunction on, BasePreFunction pre, BasePostFunction post);
    s32 sort();
    bool hasChildNotCreated();
    Base* getParent();

    static Base* spawn(u16 objectID, SceneNode* parent, u32 settings, ObjectType type);
    static Base* spawnChild(u16 objectID, Base* parent, u32 settings, ObjectType type);
    static Base* spawnParent(u16 objectID, u32 settings, ObjectType type);
    static void setSpawnParams(u16 objectID, SceneNode* parent, u32 settings, ObjectType type);
    static u32 loadSceneOverlay(u16 objectID);
    static void unloadSceneOverlay(u16 objectID);

    static u8 debugProfileStep;     // ProfileStep
    static u8 spawnObjectType;
    static u16 debugObjectID;
    static u16 spawnObjectID;
    static SceneNode* spawnParentNode;
    static OverlayLoadFunction loadOverlay;
    static OverlayUnloadFunction unloadOverlay;
    static u32 spawnSettings;
};
CHECK_SIZEOF(Base, 0x5C);

#define NO_OBJECT_ID 0xFFFF
#define OVERLAY_LOAD_FAILED 3
