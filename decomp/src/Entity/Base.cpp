#include "Entity/Process.hpp"
#include "Nitro/Mi.hpp"

u8 Base::debugProfileStep;
u8 Base::spawnObjectType;
u16 Base::debugObjectID;
u16 Base::spawnObjectID;
SceneNode* Base::spawnParentNode;
OverlayLoadFunction Base::loadOverlay;
OverlayUnloadFunction Base::unloadOverlay;
u32 Base::spawnSettings;

Base* Base::spawnParent(u16 objectID, u32 settings, ObjectType type)
{
    return spawn(objectID, NULL, settings, type);
}

Base* Base::spawnChild(u16 objectID, Base* parent, u32 settings, ObjectType type)
{
    if (parent == NULL)
        return NULL;
    return spawn(objectID, &parent->link.linkConnect, settings, type);
}

void Base::unloadSceneOverlay(u16 objectID)
{
    if (unloadOverlay != NULL)
        unloadOverlay(objectID);
}

u32 Base::loadSceneOverlay(u16 objectID)
{
    if (loadOverlay == NULL)
        return 2;
    return loadOverlay(objectID);
}

Base* Base::spawn(u16 objectID, SceneNode* parent, u32 settings, ObjectType type)
{
    debugObjectID = objectID;
    debugProfileStep = PROFILE_LOAD_OVERLAY;
    if (loadSceneOverlay(objectID) == OVERLAY_LOAD_FAILED)
        return NULL;
    debugProfileStep = PROFILE_SET_PARAMS;
    setSpawnParams(objectID, parent, settings, type);
    debugProfileStep = PROFILE_CONSTRUCT;
    Base* object = (Base*)Game::currentProcessTable[objectID]->constructor();
    if (object != NULL) {
        debugProfileStep = PROFILE_CREATE;
        object->create();
    }
    debugProfileStep = PROFILE_NONE;
    debugObjectID = NO_OBJECT_ID;
    return object;
}

void Base::setSpawnParams(u16 objectID, SceneNode* parent, u32 settings, ObjectType type)
{
    spawnSettings = settings;
    spawnObjectID = objectID;
    spawnObjectType = type;
    spawnParentNode = parent;
}

bool Base::hasChildNotCreated()
{
    SceneNode* end = link.linkConnect.getParentNext();
    for (SceneNode* node = link.linkConnect.firstChild; node != NULL && node != end; node = node->getNext())
        if (node->object->state == OBJECT_NOT_CREATED)
            return true;
    return false;
}

s32 Base::processDestroy()
{
    u16 objectID = id;
    s32 result = process(&Base::onDestroy, &Base::preDestroy, &Base::postDestroy);
    if (result == 1)
        unloadSceneOverlay(objectID);
    return result;
}

s32 Base::processCreate()
{
    return process(&Base::onCreate, &Base::preCreate, &Base::postCreate);
}

void Base::create()
{
    processCreate();
    if (destroyFlag || pendingUpdateFlag || state != OBJECT_NOT_CREATED)
        return;
    if (Game::currentExecutingProcessList == LIST_CREATE)
        pendingCreateFlag = true;
    else
        Game::createProcess.append(&link.linkExecute);
}

void Base::operator delete(void* block)
{
    Memory::gameHeapPtr->deallocate(block);
}

void* Base::operator new(__SIZE_TYPE__ size) throw()
{
    void* block = Memory::gameHeapPtr->allocate(size, -4);
    if (block == NULL)
        return NULL;
    MI_CpuFill8(block, 0, size);
    return block;
}

bool Base::onPrepareResources()
{
    return true;
}

// The blocks of a resource file must be 32 bytes apart: a heap that starts halfway is filled up first, one that
// doesn't gets the same 16 bytes at its end, so that both take as much.
static bool prepareIn(Base* self, Heap* heap)
{
    bool halfway = (u32)heap->heapStart & 0x10;
    if (halfway)
        heap->allocate(0x10, 0x10);
    Heap* old = Heap::setCurrent(heap);
    bool done = self->onPrepareResources();
    Heap::setCurrent(old);
    if (!halfway && heap->allocate(0x10, 0x10) == NULL)
        done = false;
    return done;
}

bool Base::prepareResourcesFast(u32 size, Heap* parent)
{
    if (resourcesHeap != NULL)
        return true;
    if (size != 0) {
        FrameHeap* heap = FrameHeap::create(size, parent, 32);
        if (heap != NULL) {
            bool done = prepareIn(this, heap);
            heap->maxAllocationUnitSize();
            if (done) {
                resourcesHeap = heap;
                return true;
            }
            heap->destroy();
        }
    }
    destroy();
    return false;
}

bool Base::prepareResourcesSafe(u32 size, Heap* parent)
{
    FrameHeap* heap = NULL;
    u32 used;
    if (resourcesHeap != NULL)
        return true;
    if (size != 0) {
        heap = FrameHeap::create(size, parent, 32);
        if (heap != NULL) {
            if (!prepareIn(this, heap)) {
                heap->destroy();
                heap = NULL;
            } else {
                used = heap->heapSize;
                used = (used - heap->maxAllocationUnitSize() + 31) & ~31;
                if (size == used) {
                    heap->resizeToFit();
                    resourcesHeap = heap;
                    return true;
                }
            }
        }
    }
    if (heap == NULL) {                                 // see what it takes in all the memory there is
        heap = FrameHeap::create(Heap::ALL, parent, 32);
        if (!prepareIn(this, heap)) {
            heap->destroy();
            destroy();
            return false;
        }
        used = heap->heapSize;
        used = (used - heap->maxAllocationUnitSize() + 31) & ~31;
    }
    if (heap != NULL) {
        FrameHeap* better = NULL;
        u32 whole = heap->heapSize;
        whole -= heap->maxAllocationUnitSize();
        if (((whole + 15) & ~15) + 0x30 < parent->maxAllocationUnitSize())
            better = FrameHeap::create(used, parent, 32);
        if (better != NULL) {
            if (better < heap) {                        // a gap further down: load again there
                heap->destroy();
                heap = NULL;
                Heap* old = Heap::setCurrent(better);
                bool done = onPrepareResources();
                Heap::setCurrent(old);
                if (!done) {
                    better->destroy();
                    better = NULL;
                }
            } else {
                better->destroy();
                better = NULL;
            }
        }
        if (better != NULL) {
            better->resizeToFit();
            resourcesHeap = better;
            return true;
        }
        if (heap != NULL) {
            heap->resizeToFit();
            resourcesHeap = heap;
            return true;
        }
    }
    destroy();
    return false;
}

Base* Base::getParent()
{
    SceneNode* parent = link.linkConnect.parent;
    return parent != NULL ? parent->object : NULL;
}

void Base::destroy()
{
    if (destroyFlag || state == OBJECT_DEAD)
        return;
    destroyFlag = true;
    onCleanupResources();
}

void Base::onCleanupResources()
{
}

void Base::postDestroy(BaseReturnState result)
{
    if (result != STATE_SUCCESS)
        return;
    Game::actorTree.removeChild(&link.linkConnect);
    Game::idLookupProcesses[ProcessManager::getIDIndex(link)].remove(&link.linkIdLookup);
    Game::deleteProcess.remove(&link.linkExecute);
    if (resourcesHeap != NULL)
        resourcesHeap->dispose();
    if (loader != NULL)
        loader->undoAll();
    this->~Base();
    Memory::deallocate(this, Memory::gameHeapPtr);
}

bool Base::preDestroy()
{
    if (loader != NULL && !loader->update())
        return false;
    return link.linkConnect.firstChild == NULL;
}

s32 Base::onDestroy()
{
    return 1;
}

void Base::postCreate(BaseReturnState result)
{
    if (result != STATE_SUCCESS)
        return;
    Game::createProcess.remove(&link.linkExecute);
    if (Game::currentExecutingProcessList == LIST_UPDATE) {
        pendingUpdateFlag = true;
        return;
    }
    Game::executeProcess.add(&link.linkExecute);
    Game::renderProcess.add(&link.linkDraw);
    state = OBJECT_ACTIVE;
}

bool Base::preCreate()
{
    return true;
}

s32 Base::onCreate()
{
    return 1;
}

Base::~Base()
{
    link.linkIdLookup.unlink();
    link.linkDraw.unlink();
    link.linkExecute.unlink();
}

inline ProcessLink::ProcessLink(Base* base)
{
    linkConnect.object = base;
    linkExecute.previous = NULL;
    linkExecute.next = NULL;
    linkExecute.base = base;
    linkExecute.currentPriority = 0;
    linkExecute.sortPriority = 0;
    linkDraw.previous = NULL;
    linkDraw.next = NULL;
    linkDraw.base = base;
    linkDraw.currentPriority = 0;
    linkDraw.sortPriority = 0;
    linkIdLookup.previous = NULL;
    linkIdLookup.next = NULL;
    linkIdLookup.base = base;
}

Base::Base() : link(this)
{
    guid = Game::nextFreeID;
    Game::nextFreeID++;
    settings = spawnSettings;
    id = spawnObjectID;
    type = spawnObjectType;
    Game::actorTree.addChild(&link.linkConnect, spawnParentNode);
    Game::idLookupProcesses[ProcessManager::getIDIndex(link)].prepend(&link.linkIdLookup);
    const ObjectProfile* profile = Game::currentProcessTable[id];
    link.linkExecute.currentPriority = profile->updatePriority;
    link.linkExecute.sortPriority = profile->updatePriority;
    link.linkDraw.currentPriority = profile->renderPriority;
    link.linkDraw.sortPriority = profile->renderPriority;
    Base* parent = getParent();
    if (parent != NULL) {
        if (parent->skipFlags & SKIP_UPDATE || parent->skipFlags & SKIP_UPDATE_INHERITED)
            skipFlags |= SKIP_UPDATE_INHERITED;
        if (parent->skipFlags & SKIP_RENDER || parent->skipFlags & SKIP_RENDER_INHERITED)
            skipFlags |= SKIP_RENDER_INHERITED;
    }
}
