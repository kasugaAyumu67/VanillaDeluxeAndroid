#pragma once

#include "Entity/Base.hpp"

// What scenes and actors have in common: one that fails to be created goes away.
class Object : public Base {
public:
    Object() {}
    virtual void postCreate(BaseReturnState state);
    virtual ~Object() {}

    // NULL when it is gone already.
    static Object* spawnScene(u16 objectID, u32 settings, ObjectType type);
    static Object* spawnObject(u16 objectID, Base* parent, u32 settings, ObjectType type);
};
CHECK_SIZEOF(Object, 0x5C);
