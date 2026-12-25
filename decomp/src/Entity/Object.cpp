#include "Entity/Object.hpp"

Object* Object::spawnScene(u16 objectID, u32 settings, ObjectType type)
{
    Base* object = Base::spawnParent(objectID, settings, type);
    return object->destroyFlag ? NULL : (Object*)object;
}

Object* Object::spawnObject(u16 objectID, Base* parent, u32 settings, ObjectType type)
{
    Base* object = Base::spawnChild(objectID, parent, settings, type);
    return object->destroyFlag ? NULL : (Object*)object;
}

void Object::postCreate(BaseReturnState state)
{
    if (state == STATE_FAILED)
        destroy();
    Base::postCreate(state);
}
