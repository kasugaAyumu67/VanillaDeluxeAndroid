#pragma once

// The CPU's own registers: caches, its fast memories (ITCM and DTCM) and the unit that says what can be done where.
#include "Types.hpp"

// The register is given by the three numbers of the instruction.
#define CP15_WRITE(n, m, op, value) asm volatile("mcr p15, 0, %0, c" #n ", c" #m ", " #op : : "r"((u32)(value)) : "memory")
#define CP15_READ(n, m, op, value) asm volatile("mrc p15, 0, %0, c" #n ", c" #m ", " #op : "=r"(value))

#define CP15_CACHE_LINE_SIZE 32

// The data cache has 4 lines for each address. A set is one of the 4, in the top bits, and a line's place in it.
#define CP15_DATA_CACHE_SET_SIZE 0x400
#define CP15_DATA_CACHE_SET 0x40000000

inline void CP15_InvalidateInstructionCache() { CP15_WRITE(7, 5, 0, 0); }
inline void CP15_InvalidateInstructionLine(u32 address) { CP15_WRITE(7, 5, 1, address); }
inline void CP15_InvalidateDataCache() { CP15_WRITE(7, 6, 0, 0); }
inline void CP15_InvalidateDataLine(u32 address) { CP15_WRITE(7, 6, 1, address); }
inline void CP15_StoreDataLine(u32 address) { CP15_WRITE(7, 10, 1, address); }
inline void CP15_FlushDataLine(u32 address) { CP15_WRITE(7, 14, 1, address); }      // stores and invalidates
inline void CP15_WaitWriteBufferEmpty() { CP15_WRITE(7, 10, 4, 0); }

#define CP15_CONTROL_PROTECTION 1           // the protection unit is on
inline u32 CP15_GetControl() { u32 value; CP15_READ(1, 0, 0, value); return value; }
inline void CP15_SetControl(u32 value) { CP15_WRITE(1, 0, 0, value); }
inline void CP15_SetProtectionRegion1(u32 region) { CP15_WRITE(6, 1, 0, region); }
inline void CP15_SetProtectionRegion2(u32 region) { CP15_WRITE(6, 2, 0, region); }
#define CP15_DTCM_ADDRESS_MASK 0xFFFFF000   // the size in the lower bits
inline u32 CP15_GetDTCMRegion() { u32 value; CP15_READ(9, 1, 0, value); return value; }

inline void CP15_StoreDataSet(u32 set) { CP15_WRITE(7, 10, 2, set); }
inline void CP15_FlushDataSet(u32 set) { CP15_WRITE(7, 14, 2, set); }
