#include "Nitro/CardInternal.hpp"
#include "Nitro/MiInternal.hpp"

// The packed data: a byte with 8 flags, then for each either a byte (0), or two bytes with the length and the distance of
// something that was already written.
#define LZ_FLAG_COPY 0x80
#define LZ_LENGTH(first) (((first) >> 4) + 3)
#define LZ_DISTANCE(first, second) ((((first) & 0xF) << 8 | (second)) + 1)

extern "C" {
u32 MI_SwapWord(u32 value, volatile u32* word);
void MI_SetWramBank(s32 banks);
void MI_Init();
}

// Nothing can come between the reading and the writing.
u32 MI_SwapWord(u32 value, volatile u32* word)
{
#ifdef NSMB_PC
    u32 before = *word;
    *word = value;
    return before;
#else
    asm volatile("swp %0, %0, [%1]" : "+&r"(value) : "r"(word) : "memory");
    return value;
#endif
}

void MI_UncompressLZ8(const void* from, void* to)
{
    const u8* source = (const u8*)from + sizeof(u32);
    u8* byte = (u8*)to;
    s32 remaining = MI_GetUncompressedSize(from);
    while (remaining > 0) {
        u32 flags = *source++;
        for (s32 i = 0; i < 8 && remaining > 0; i++, flags <<= 1) {
            if (!(flags & LZ_FLAG_COPY)) {
                *byte++ = *source++;
                remaining--;
                continue;
            }
            s32 length = LZ_LENGTH(source[0]);
            s32 distance = LZ_DISTANCE(source[0], source[1]);
            source += 2;
            remaining -= length;
            for (; length > 0; length--, byte++)
                *byte = byte[-distance];
        }
    }
}

// Here nothing may be copied from the byte right before: it can be one that waits for the other of its pair.
#ifdef NSMB_PC
static void uncompressLZ16(const void* from, void* to)
#else
void MI_UncompressLZ16(const void* from, void* to)
#endif
{
    const u8* source = (const u8*)from + sizeof(u32);
    u16* output = (u16*)to;
    s32 remaining = MI_GetUncompressedSize(from);
    u32 pair = 0;
    u32 shift = 0;                      // 8 for the second byte of a pair
    while (remaining > 0) {
        u32 flags = *source++;
        for (s32 i = 0; i < 8 && remaining > 0; i++, flags <<= 1) {
            s32 length = 1;
            s32 distance = 0;
            if (flags & LZ_FLAG_COPY) {
                length = LZ_LENGTH(source[0]);
                distance = LZ_DISTANCE(source[0], source[1]);
                source += 2;
            }
            remaining -= length;
            for (; length > 0; length--) {
                u32 value;
                if (distance != 0) {
                    u32 address = (u32)output + shift / 8 - distance;
                    u16 other = *(const u16*)(address & ~1);
                    value = address & 1 ? other >> 8 : other & 0xFF;
                } else {
                    value = *source++;
                }
                pair |= value << shift;
                shift ^= 8;
                if (shift == 0) {
                    *output++ = pair;
                    pair = 0;
                }
            }
        }
    }
}

#ifdef NSMB_PC          // there the video memory isn't plain memory
extern "C" u8 PC_scratch[0x80000];

void MI_UncompressLZ16(const void* from, void* to)
{
    u32 size = (MI_GetUncompressedSize(from) + 1) & ~1;
    if ((u32)to - 0x05000000 >= 0x03000000 || size > sizeof(PC_scratch)) {
        uncompressLZ16(from, to);
        return;
    }
    uncompressLZ16(from, PC_scratch);
    MIi_CpuCopy16(PC_scratch, to, size);
}
#endif

// A copy for each page that the card has ready.
void MIi_CardDmaCopy32(u32 channel, const void* from, void* to, u32 size)
{
    MIi_CheckAnotherAutoDMA(channel, 0xFFFFFFFF);
    MIi_CheckDma0SourceAddress(channel, from, size, MI_DMA_FROM_FIXED);
    if (size == 0)
        return;
    while (REG_DMA_CONTROL(channel) & MI_DMA_ENABLE) {
    }
    MIi_DmaSetParams(channel, from, to, MI_DMA_ENABLE | MI_DMA_TIMING_CARD | MI_DMA_32BIT | MI_DMA_REPEAT
                     | MI_DMA_FROM_FIXED | 1);
}

s32 MI_ReadUncompLZ8(MIUncompContextLZ* context, const void* from, u32 size)
{
    if (context->remaining <= 0)
        return context->remaining;
    const u8* source = (const u8*)from;
    u8* to = context->to;
    s32 remaining = context->remaining;
    u8 flags = context->flags;
    u8 flagsLeft = context->flagsLeft;
    u8 length = context->length;
    bool hasLength = context->hasLength;

    while (size != 0) {
        if (flagsLeft == 0) {
            flags = *source++;
            flagsLeft = 8;
            size--;
            if (remaining <= 0)
                break;
            continue;
        }
        if (!(flags & LZ_FLAG_COPY)) {
            *to++ = *source++;
            remaining--;
            size--;
        } else {
            if (!hasLength) {
                length = *source++;
                hasLength = true;
                size--;
            }
            if (size == 0)
                break;
            s32 distance = LZ_DISTANCE(length, *source++);
            hasLength = false;
            size--;
            for (length = LZ_LENGTH(length); length > 0; length--, to++) {
                *to = to[-distance];
                remaining--;
            }
        }
        if (remaining == 0)
            break;
        flags <<= 1;
        flagsLeft--;
    }

    context->to = to;
    context->remaining = remaining;
    context->flags = flags;
    context->flagsLeft = flagsLeft;
    context->length = length;
    context->hasLength = hasLength;
    return remaining;
}

void MI_InitUncompContextLZ(MIUncompContextLZ* context, void* to, const u32* header)
{
    context->to = (u8*)to;
    context->remaining = MI_GetUncompressedSize(header);
    context->flags = 0;
    context->flagsLeft = 0;
    context->length = 0;
    context->hasLength = false;
    context->unk8 = 0;
    context->unkA = 0;
}

void MI_Init()
{
    MI_SetWramBank(3);
    MI_StopDma(0);
}
