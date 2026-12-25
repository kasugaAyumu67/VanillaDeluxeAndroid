#pragma once

#include "Entity/Base.hpp"

class Object;

// How to make each kind of entity.
struct ObjectProfile {
    Object* (*constructor)();
    u16 updatePriority;
    u16 renderPriority;
};
CHECK_SIZEOF(ObjectProfile, 8);

// The same for an actor of a stage, with what loads its files. Not derived, so that it can be initialized with a list.
struct ActorProfile {
    Object* (*constructor)();
    u16 updatePriority;
    u16 renderPriority;
    bool (*loadResources)();
};
CHECK_SIZEOF(ActorProfile, 0xC);

enum ProcessListType {
    LIST_NONE,
    LIST_CONNECT,
    LIST_CREATE,
    LIST_UPDATE,
    LIST_DELETE,
    LIST_RENDER
};

namespace Game {
extern ObjectProfile** currentProcessTable;     // by object id
extern ObjectProfile* mainProcessTable[];       // the game's; the minigames have their own
extern u32 currentExecutingProcessList;         // ProcessListType
extern ProcessNode* currentProcessNode;
extern SceneGraph actorTree;
extern ProcessSet executeProcess;
extern ProcessList deleteProcess;
extern ProcessSet renderProcess;
extern ProcessList createProcess;
extern LinkedList idLookupProcesses[8];
extern u32 nextFreeID;
extern const char* const processListNames[6];
}

namespace ProcessManager {

void updateProcessLists();          // a frame: deletes, creates, updates, renders and sorts

// The first one after an entity, or of all when there is none.
Base* getNextObjectByType(ObjectType type, const Base* object);
Base* getNextObjectByObjectID(u16 objectID, const Base* object);
SceneNode* getNextNodeByType(SceneGraph* scene, ObjectType type, const SceneNode* node);
SceneNode* getNextNodeByObjectID(SceneGraph* scene, u16 objectID, const SceneNode* node);

Base* getObjectByID(u32 guid);
u32 getIDIndex(const ProcessLink& link);
const char* getProcessListName(ProcessListType type);

}
