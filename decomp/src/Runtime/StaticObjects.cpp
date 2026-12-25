#include "Runtime/Exception.hpp"
#include "Runtime/Stdlib.hpp"

void __destroy_global_chain()
{
    while (__global_destructor_chain != NULL) {
        DestructorChain* entry = __global_destructor_chain;
        __global_destructor_chain = entry->next;
        entry->destructor(entry->object, -1);
    }
}

void __call_static_initializers()
{
    for (const StaticInitializer* func = staticInitializers; func != NULL && *func != NULL; func++)
        (*func)();
}

void __register_global_object(void* object, DestructorFunc destructor, DestructorChain* entry)
{
    entry->next = __global_destructor_chain;
    entry->destructor = destructor;
    entry->object = object;
    __global_destructor_chain = entry;
}

void std::terminate()
{
    thandler();
}

void dthandler()
{
    abort();
}
