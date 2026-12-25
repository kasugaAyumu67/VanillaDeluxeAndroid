#include "Runtime/Exception.hpp"

// Arrays of objects with constructors or destructors. For the case that one of these throws, the library's functions have more
// that isn't written here, since nothing in the program throws:
//   - __cxa_vec_ctor and __cxa_vec_new destroy the objects that are already there (__cxa_vec_new also frees the memory), and
//     pass the exception on;
//   - __cxa_vec_dtor destroys the rest of the array and passes the exception on, or ends the program if there is a second one;
//   - __cxa_vec_cleanup and DestroyArrayRange end the program.

void __cxa_vec_delete(void* array, u32 elementSize, u32 headerSize, ElementFunc destructor)
{
    if (array == NULL)
        return;
    if (destructor != NULL)
        __cxa_vec_dtor(array, ((u32*)array)[-1], elementSize, destructor);
    operator delete[]((u8*)array - headerSize);
}

void __cxa_vec_cleanup(void* array, u32 count, u32 elementSize, ElementFunc destructor)
{
    if (destructor == NULL)
        return;
    u8* element = (u8*)array + count * elementSize;
    for (; count != 0; count--) {
        element -= elementSize;
        destructor(element);
    }
}

void __cxa_vec_dtor(void* array, u32 count, u32 elementSize, ElementFunc destructor)
{
    if (destructor == NULL)
        return;
    u8* element = (u8*)array + count * elementSize;
    for (; count != 0; count--) {
        element -= elementSize;
        destructor(element);
    }
}

// The destructor is only for an exception.
void __cxa_vec_ctor(void* array, u32 count, u32 elementSize, ElementFunc constructor, ElementFunc destructor)
{
    if (constructor == NULL)
        return;
    u8* element = (u8*)array;
    for (; count != 0; count--) {
        constructor(element);
        element += elementSize;
    }
}

// The header holds the count in its last word and the size of an element in the one before, if there is room.
void* __cxa_vec_new(u32 count, u32 elementSize, u32 headerSize, ElementFunc constructor, ElementFunc destructor)
{
    u8* block = (u8*)operator new[](count * elementSize + headerSize);
    if (block == NULL)
        return NULL;

    u8* array = block + headerSize;
    if (headerSize != 0) {
        ((u32*)array)[-1] = count;
        if (headerSize >= 8)
            ((u32*)array)[-2] = elementSize;
    }
    if (constructor != NULL) {
        u8* element = array;
        for (; count != 0; count--) {
            constructor(element);
            element += elementSize;
        }
    }
    return array;
}

void DestroyArrayRange(void* begin, void* end, u32 elementSize, ElementFunc destructor)
{
    u8* element = (u8*)end;
    while (element > (u8*)begin) {
        element -= elementSize;
        destructor(element);
    }
}
