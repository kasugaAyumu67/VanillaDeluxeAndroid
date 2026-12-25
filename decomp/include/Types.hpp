#pragma once

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed long s32;
typedef unsigned long u32;
typedef signed long long s64;
typedef unsigned long long u64;

typedef s16 fx16;   // 4.12 fixed point
typedef s32 fx32;   // 20.12 fixed point
typedef s64 fx64;

typedef int BOOL;    // the SDK's four bytes

#ifndef NULL
#define NULL 0
#endif

#define CHECK_SIZEOF(type, size) typedef char type##_size[sizeof(type) == (size) ? 1 : -1]
