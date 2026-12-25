#pragma once

// The compiler's C++ library: static objects, arrays of objects and exceptions. The only throws in the whole program are the
// ones in Array.cpp that pass on an exception, so that none ever happens.
#include "Types.hpp"

// flags: -1 for a whole object, 0 for one that is the base of another
typedef void (*DestructorFunc)(void* object, s32 flags);
// The same for arrays, whose code sets no flags.
typedef void (*ElementFunc)(void* element);

// Where a static object keeps how to destroy it.
struct DestructorChain {
    DestructorChain* next;
    DestructorFunc destructor;
    void* object;
};
CHECK_SIZEOF(DestructorChain, 0xC);

// What a catch block has on its stack about the exception it caught.
struct CatchInfo {
    void* thrown;
    const char* type;
    DestructorFunc destructor;
    void* object;                   // what the catch block sees of it: its base of the type that is caught, or pointer
    void* pointer;                  // to that base, if a pointer was thrown
    const u8* specification;        // the action of the function that shouldn't throw this
};
CHECK_SIZEOF(CatchInfo, 0x18);

typedef void (*TerminateHandler)();
typedef void (*StaticInitializer)();

namespace std {
void terminate();
}

extern "C" {
extern DestructorChain* __global_destructor_chain;      // the newest first
extern TerminateHandler thandler;
extern const StaticInitializer staticInitializers[];    // of the program without its overlays, up to a NULL

void __destroy_global_chain();
void __call_static_initializers();
void __register_global_object(void* object, DestructorFunc destructor, DestructorChain* entry);
void dthandler();

void __cxa_vec_delete(void* array, u32 elementSize, u32 headerSize, ElementFunc destructor);
void __cxa_vec_cleanup(void* array, u32 count, u32 elementSize, ElementFunc destructor);
void __cxa_vec_dtor(void* array, u32 count, u32 elementSize, ElementFunc destructor);
void __cxa_vec_ctor(void* array, u32 count, u32 elementSize, ElementFunc constructor, ElementFunc destructor);
void* __cxa_vec_new(u32 count, u32 elementSize, u32 headerSize, ElementFunc constructor, ElementFunc destructor);
void DestroyArrayRange(void* begin, void* end, u32 elementSize, ElementFunc destructor);

// Without a type: passes on the exception that is being caught.
void __throw(const char* type, void* object, DestructorFunc destructor);
void __end__catch(CatchInfo* info);
BOOL __throw_catch_compare(const char* thrownType, const char* caughtType, s32* baseOffset);
}
