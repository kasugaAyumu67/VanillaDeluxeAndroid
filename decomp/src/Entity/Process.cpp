#include "Entity/Process.hpp"

const char* const Game::processListNames[6] = { "NULL", "CONNECT", "CREATE", "EXECUTE", "DELETE", "DRAW" };
u32 Game::nextFreeID = 1;
u32 Game::currentExecutingProcessList = 1;
ProcessNode* Game::currentProcessNode;
SceneGraph Game::actorTree(&Base::sort);
ProcessSet Game::executeProcess((ProcessFunction)&Base::processUpdate);
ProcessList Game::deleteProcess((ProcessFunction)&Base::processDestroy);
ProcessSet Game::renderProcess((ProcessFunction)&Base::processRender);
ProcessList Game::createProcess((ProcessFunction)&Base::processCreate);
LinkedList Game::idLookupProcesses[8];
ObjectProfile** Game::currentProcessTable;

ProcessNode* LinkedList::getNodeByID(u32 guid)
{
    for (ProcessNode* node = first; node != NULL; node = node->next)
        if (node->base->guid == guid)
            return node;
    return NULL;
}

bool ProcessList::execute()
{
    if (!isSet(executor))
        return true;
    ProcessNode* node = first;
    while (node != NULL) {
        Game::currentProcessNode = node;
        Base* base = node->base;
        node = node->next;
        (base->*executor)();
    }
    Game::currentProcessNode = node;
    return true;
}

bool ProcessSet::add(PriorityNode* node)
{
    PriorityNode* at = (PriorityNode*)first;
    if (node == NULL)
        return false;
    if (at == NULL)
        return append(node);
    if (at->currentPriority > node->currentPriority)
        return insert(node, NULL);
    while (at->next != NULL && ((PriorityNode*)at->next)->currentPriority <= node->currentPriority)
        at = (PriorityNode*)at->next;
    return insert(node, at);
}

void PriorityNode::unlink()
{
    if (Game::currentProcessNode == this)
        Game::currentProcessNode = NULL;
}

void ProcessNode::unlink()
{
    if (Game::currentProcessNode == this)
        Game::currentProcessNode = NULL;
}

namespace ProcessManager {

void updateProcessLists()
{
    Game::currentExecutingProcessList = LIST_DELETE;
    Game::deleteProcess.execute();
    Game::currentExecutingProcessList = LIST_CREATE;
    Game::createProcess.execute();
    Game::currentExecutingProcessList = LIST_UPDATE;
    Game::executeProcess.execute();
    Game::currentExecutingProcessList = LIST_RENDER;
    Game::renderProcess.execute();
    Game::currentExecutingProcessList = LIST_CONNECT;
    Game::actorTree.execute();
    Game::currentExecutingProcessList = LIST_NONE;
}

Base* getNextObjectByType(ObjectType type, const Base* object)
{
    SceneNode* node = getNextNodeByType(&Game::actorTree, type, object != NULL ? &object->link.linkConnect : NULL);
    return node != NULL ? node->object : NULL;
}

Base* getNextObjectByObjectID(u16 objectID, const Base* object)
{
    SceneNode* node = getNextNodeByObjectID(&Game::actorTree, objectID, object != NULL ? &object->link.linkConnect : NULL);
    return node != NULL ? node->object : NULL;
}

Base* getObjectByID(u32 guid)
{
    ProcessNode* node = Game::idLookupProcesses[guid & 7].getNodeByID(guid);
    return node != NULL ? node->base : NULL;
}

u32 getIDIndex(const ProcessLink& link)
{
    return link.linkIdLookup.base->guid & 7;
}

const char* getProcessListName(ProcessListType type)
{
    return Game::processListNames[type];
}

SceneNode* getNextNodeByType(SceneGraph* scene, ObjectType type, const SceneNode* from)
{
    SceneNode* node = from == NULL ? scene->root : ((SceneNode*)from)->getNext();
    for (; node != NULL; node = node->getNext())
        if (node->object->type == type)
            return node;
    return NULL;
}

SceneNode* getNextNodeByObjectID(SceneGraph* scene, u16 objectID, const SceneNode* from)
{
    SceneNode* node = from == NULL ? scene->root : ((SceneNode*)from)->getNext();
    for (; node != NULL; node = node->getNext())
        if (node->object->id == objectID)
            return node;
    return NULL;
}

}

bool SceneGraph::execute()
{
    if (!isSet(executor))
        return true;
    SceneNode* node = root;
    while (node != NULL) {
        Base* object = node->object;
        node = node->getNext();
        (object->*executor)();
    }
    return true;
}

bool StepLoader::update()
{
    if (state == LOADING)
        state = advance(false);
    return state != LOADING;
}

s16 StepLoader::advance(bool all)
{
    if (steps == NULL || state == DONE)
        return DONE;
    while (steps[step] != NULL) {
        state = run(steps[step]);
        if (state != DONE)
            break;
        step++;
        counter = 0;
        if (!all)
            break;
    }
    return state;
}

void StepLoader::undoAll()
{
    if (steps == NULL || state == IDLE)
        return;
    for (step--; step >= 0; step--)
        undo(steps[step]);
}
