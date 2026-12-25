#pragma once

#include "Types.hpp"

class Base;

typedef s32 (Base::*ProcessFunction)();

// Whether one is set. The game's compiler only looks at its first word, others at both.
inline bool isSet(const ProcessFunction& function) { return *(const u32*)&function != 0; }

// An entity's place in one of the process manager's lists.
struct ProcessNode {
    ProcessNode* previous;
    ProcessNode* next;
    Base* base;

    void unlink();                  // when it is the one being run, there is no current one any more
};
CHECK_SIZEOF(ProcessNode, 0xC);

struct PriorityNode : ProcessNode {
    u16 currentPriority;
    u16 sortPriority;               // what it should become: ProcessManager::sort() moves the node

    void unlink();
};
CHECK_SIZEOF(PriorityNode, 0x10);

struct LinkedList {
    ProcessNode* first;
    ProcessNode* last;

    LinkedList() : first(NULL), last(NULL) {}

    // All return false when there is no node.
    bool prepend(ProcessNode* node);
    bool append(ProcessNode* node);
    bool insert(ProcessNode* node, ProcessNode* previous);      // first when there is no previous
    bool remove(ProcessNode* node);

    ProcessNode* getNodeByID(u32 guid);
};
CHECK_SIZEOF(LinkedList, 8);

// Entities to call a function of.
struct ProcessList : LinkedList {
    ProcessFunction executor;

    ProcessList(ProcessFunction executor_) : executor(executor_) {}

    bool execute();
};
CHECK_SIZEOF(ProcessList, 0x10);

// The same, in the order of their priorities (low ones first).
struct ProcessSet : ProcessList {
    ProcessSet(ProcessFunction executor_) : ProcessList(executor_) {}

    bool add(PriorityNode* node);
};
CHECK_SIZEOF(ProcessSet, 0x10);

// An entity's place in the tree of entities.
struct SceneNode {
    SceneNode* parent;
    SceneNode* firstChild;
    SceneNode* previous;
    SceneNode* next;
    Base* object;

    SceneNode();
    void reset();
    SceneNode* getNext();           // depth first: the first child, else getParentNext()
    SceneNode* getParentNext();     // the next sibling, else the closest parent's
};
CHECK_SIZEOF(SceneNode, 0x14);

struct SceneGraph {
    SceneNode* root;
    ProcessFunction executor;

    SceneGraph(ProcessFunction executor_) : root(NULL), executor(executor_) {}

    bool addChild(SceneNode* node, SceneNode* parent);      // as the last child; without a parent, as the root
    bool removeChild(SceneNode* node);                      // only one without children
    bool execute();
};
CHECK_SIZEOF(SceneGraph, 0xC);
