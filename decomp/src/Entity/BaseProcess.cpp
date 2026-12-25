// itcm
#include "Entity/Process.hpp"
#ifdef NSMB_PC
#include "PC/View.hpp"
#endif

s32 Base::processRender()
{
#ifdef NSMB_PC
    PC_setOwner(guid);
    s32 result = process(&Base::onRender, &Base::preRender, &Base::postRender);
    PC_setOwner(0);
    return result;
#else
    return process(&Base::onRender, &Base::preRender, &Base::postRender);
#endif
}

s32 Base::processUpdate()
{
    return process(&Base::onUpdate, &Base::preUpdate, &Base::postUpdate);
}

// Once a frame: moves the entity to the lists it now belongs in, and takes over what its parent skips.
s32 Base::sort()
{
    if (destroyFlag) {
        destroyFlag = false;
        if (state == OBJECT_ACTIVE) {
            Game::executeProcess.remove(&link.linkExecute);
            Game::renderProcess.remove(&link.linkDraw);
        } else
            Game::createProcess.remove(&link.linkExecute);
        Game::deleteProcess.prepend(&link.linkExecute);
        state = OBJECT_DEAD;
        for (SceneNode* child = link.linkConnect.firstChild; child != NULL; child = child->next)
            child->object->destroy();
        return 1;
    }
    Base* parent = getParent();
    if (parent != NULL) {
        if (parent->skipFlags & SKIP_UPDATE || parent->skipFlags & SKIP_UPDATE_INHERITED)
            skipFlags |= SKIP_UPDATE_INHERITED;
        else if (skipFlags & SKIP_UPDATE_INHERITED)
            skipFlags &= ~SKIP_UPDATE_INHERITED;
        if (parent->skipFlags & SKIP_RENDER || parent->skipFlags & SKIP_RENDER_INHERITED)
            skipFlags |= SKIP_RENDER_INHERITED;
        else if (skipFlags & SKIP_RENDER_INHERITED)
            skipFlags &= ~SKIP_RENDER_INHERITED;
    }
    if (state == OBJECT_ACTIVE) {
        if (link.linkExecute.sortPriority != link.linkExecute.currentPriority) {
            Game::executeProcess.remove(&link.linkExecute);
            link.linkExecute.currentPriority = link.linkExecute.sortPriority;
            Game::executeProcess.add(&link.linkExecute);
        }
        if (link.linkDraw.sortPriority != link.linkDraw.currentPriority) {
            Game::renderProcess.remove(&link.linkDraw);
            link.linkDraw.currentPriority = link.linkDraw.sortPriority;
            Game::renderProcess.add(&link.linkDraw);
        }
    } else if (state != OBJECT_DEAD) {
        if (pendingCreateFlag) {
            pendingCreateFlag = false;
            Game::createProcess.append(&link.linkExecute);
        } else if (pendingUpdateFlag) {
            pendingUpdateFlag = false;
            Game::executeProcess.add(&link.linkExecute);
            Game::renderProcess.add(&link.linkDraw);
            state = OBJECT_ACTIVE;
        }
    }
    return 1;
}

void Base::postRender(BaseReturnState result)
{
}

bool Base::preRender()
{
    return !destroyFlag && !(skipFlags & SKIP_RENDER_INHERITED);
}

s32 Base::onRender()
{
    return 1;
}

void Base::postUpdate(BaseReturnState result)
{
}

bool Base::preUpdate()
{
    return !destroyFlag && !(skipFlags & SKIP_UPDATE_INHERITED);
}

s32 Base::onUpdate()
{
    return 1;
}

// Returns what the on function did, or 0 when it didn't run.
s32 Base::process(BaseOnFunction on, BasePreFunction pre, BasePostFunction post)
{
    s32 result = (this->*pre)();
    BaseReturnState returnState;
    if (result != 0) {
        result = (this->*on)();
        if (result == -1)
            returnState = STATE_WAITING;
        else if (result == 1)
            returnState = STATE_SUCCESS;
        else
            returnState = STATE_FAILED;
    } else
        returnState = STATE_PRE_FAILED;
    (this->*post)(returnState);
    return result;
}
