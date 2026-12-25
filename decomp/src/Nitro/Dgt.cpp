#include "Nitro/Dgt.hpp"
#include "Nitro/Mi.hpp"

// SHA-1, and with a key (HMAC).

#define BLOCK_SIZE 64
#define BLOCK_WORDS (BLOCK_SIZE / 4)
#define BIT_COUNT_WORD 14                   // the last two words of the last block have the number of bits

typedef void (*DGTProcessFunction)(DGTHash2Context* context, const void* blocks, s32 size);

extern "C" {
void DGTi_Hash2ProcessBlocks(DGTHash2Context* context, const void* blocks, s32 size);
void DGTi_Hash2ProcessMessageBlock(DGTHash2Context* context, const void* blocks, s32 size);

DGTProcessFunction DGTi_ProcessFunction = DGTi_Hash2ProcessBlocks;
BOOL DGTi_OverlayTableMode;
}

void DGT_Hash2CalcHmac(void* digest, const void* data, u32 size, const void* key, s32 keySize)
{
    if (digest == NULL || data == NULL || size == 0 || key == NULL || keySize == 0)
        return;
    DGTHash2Context context;
    u8 keyDigest[DGT_HASH2_DIGEST_SIZE];
    const u8* bytes = (const u8*)key;
    if (keySize > BLOCK_SIZE) {
        DGT_Hash2Reset(&context);
        DGT_Hash2SetSource(&context, key, keySize);
        DGT_Hash2GetDigest(&context, keyDigest);
        bytes = keyDigest;
        keySize = DGT_HASH2_DIGEST_SIZE;
    }
    u8 inner[BLOCK_SIZE];
    u8 outer[BLOCK_SIZE];
    for (s32 i = 0; i < BLOCK_SIZE; i++) {
        u8 value = i < keySize ? bytes[i] : 0;
        inner[i] = value ^ 0x36;
        outer[i] = value ^ 0x5C;
    }

    u8 innerDigest[DGT_HASH2_DIGEST_SIZE];
    DGT_Hash2Reset(&context);
    DGT_Hash2SetSource(&context, inner, sizeof(inner));
    DGT_Hash2SetSource(&context, data, size);
    DGT_Hash2GetDigest(&context, innerDigest);
    DGT_Hash2Reset(&context);
    DGT_Hash2SetSource(&context, outer, sizeof(outer));
    DGT_Hash2SetSource(&context, innerDigest, sizeof(innerDigest));
    DGT_Hash2GetDigest(&context, digest);
}

// For a table of overlays: the file number, in each of a block's two entries, counts as 0.
void DGTi_Hash2ProcessMessageBlock(DGTHash2Context* context, const void* blocks, s32 size)
{
    u32* block = (u32*)blocks;
    for (s32 i = 0; i < size / BLOCK_SIZE; i++, block += BLOCK_WORDS) {
        u32 fileID1 = block[6];
        u32 fileID2 = block[14];
        block[6] = 0;
        block[14] = 0;
        DGTi_Hash2ProcessBlocks(context, block, BLOCK_SIZE);
        block[6] = fileID1;
        block[14] = fileID2;
    }
}

static inline void writeBigEndian(u8* to, u32 value)
{
    to[0] = value >> 24;
    to[1] = value >> 16;
    to[2] = value >> 8;
    to[3] = value;
}

void DGT_Hash2GetDigest(DGTHash2Context* context, void* digest)
{
    u32* words = (u32*)context->buffer;
    s32 size = context->bufferedSize;
    s32 word = size >> 2;
    context->buffer[size++] = 0x80;
    while (size & 3)
        context->buffer[size++] = 0;
    word++;
    if ((s32)context->bufferedSize >= BIT_COUNT_WORD * 4) {
        while (word < BLOCK_WORDS)
            words[word++] = 0;
        DGTi_ProcessFunction(context, words, BLOCK_SIZE);
        word = 0;
    }
    while (word < BIT_COUNT_WORD)
        words[word++] = 0;
    writeBigEndian(&context->buffer[BLOCK_SIZE - 4], context->bitCountLow);
    writeBigEndian(&context->buffer[BLOCK_SIZE - 8], context->bitCountHigh);
    DGTi_ProcessFunction(context, words, BLOCK_SIZE);

    for (s32 i = 0; i < 5; i++)
        writeBigEndian((u8*)digest + i * 4, context->state[i]);
    context->bufferedSize = 0;
    MI_CpuClear32(&context, sizeof(context));       // only the pointer to it, by mistake
}

void DGT_Hash2SetSource(DGTHash2Context* context, const void* data, u32 size)
{
    const u8* source = (const u8*)data;
    if (size == 0)
        return;
    u32 bits = context->bitCountLow + (size << 3);
    if (bits < context->bitCountLow)
        context->bitCountHigh++;
    context->bitCountHigh += size >> 29;
    context->bitCountLow = bits;

    u32 buffered = context->bufferedSize;
    if (buffered != 0) {
        if (size + buffered < BLOCK_SIZE) {
            MI_CpuCopy8(source, context->buffer + buffered, size);
            context->bufferedSize += size;
            return;
        }
        u32 rest = BLOCK_SIZE - buffered;
        MI_CpuCopy8(source, context->buffer + buffered, rest);
        size -= rest;
        source += rest;
        DGTi_ProcessFunction(context, context->buffer, BLOCK_SIZE);
        context->bufferedSize = 0;
    }
    if (size >= BLOCK_SIZE) {
        s32 whole = size & ~(BLOCK_SIZE - 1);
        size -= whole;
        if (((u32)source & 3) == 0) {
            DGTi_ProcessFunction(context, source, whole);
            source += whole;
        } else {
            do {
                MI_CpuCopy8(source, context->buffer, BLOCK_SIZE);
                source += BLOCK_SIZE;
                DGTi_ProcessFunction(context, context->buffer, BLOCK_SIZE);
                whole -= BLOCK_SIZE;
            } while (whole > 0);
        }
    }
    context->bufferedSize = size;
    if (size != 0)
        MI_CpuCopy8(source, context->buffer, size);
}

void DGT_Hash2Reset(DGTHash2Context* context)
{
    context->state[0] = 0x67452301;
    context->state[1] = 0xEFCDAB89;
    context->state[2] = 0x98BADCFE;
    context->state[3] = 0x10325476;
    context->state[4] = 0xC3D2E1F0;
    context->bitCountLow = 0;
    context->bitCountHigh = 0;
    context->bufferedSize = 0;
}

BOOL DGT_SetOverlayTableMode(BOOL on)
{
    BOOL before = DGTi_OverlayTableMode;
    DGTi_OverlayTableMode = on;
    DGTi_ProcessFunction = on ? DGTi_Hash2ProcessMessageBlock : DGTi_Hash2ProcessBlocks;
    return before;
}

static inline u32 rotateLeft(u32 value, u32 bits)
{
    return value << bits | value >> (32 - bits);
}

static inline u32 swapBytes(u32 value)
{
    return value >> 24 | (value >> 8 & 0xFF00) | (value & 0xFF00) << 8 | value << 24;
}

// At least one block.
void DGTi_Hash2ProcessBlocks(DGTHash2Context* context, const void* blocks, s32 size)
{
    const u32* source = (const u32*)blocks;
    while (true) {
        u32 schedule[BLOCK_WORDS];
        u32 a = context->state[0];
        u32 b = context->state[1];
        u32 c = context->state[2];
        u32 d = context->state[3];
        u32 e = context->state[4];
        for (s32 i = 0; i < 80; i++) {
            u32& word = schedule[i % BLOCK_WORDS];
            if (i < BLOCK_WORDS)
                word = swapBytes(*source++);
            else
                word = rotateLeft(word ^ schedule[(i + 2) % BLOCK_WORDS] ^ schedule[(i + 8) % BLOCK_WORDS]
                                  ^ schedule[(i + 13) % BLOCK_WORDS], 1);
            u32 mix;
            if (i < 20)
                mix = (d ^ (b & (c ^ d))) + 0x5A827999;
            else if (i < 40)
                mix = (b ^ c ^ d) + 0x6ED9EBA1;
            else if (i < 60)
                mix = ((b & c) | (d & (b | c))) + 0x8F1BBCDC;
            else
                mix = (b ^ c ^ d) + 0xCA62C1D6;
            u32 next = rotateLeft(a, 5) + mix + e + word;
            e = d;
            d = c;
            c = rotateLeft(b, 30);
            b = a;
            a = next;
        }
        context->state[0] += a;
        context->state[1] += b;
        context->state[2] += c;
        context->state[3] += d;
        context->state[4] += e;
        if (size <= BLOCK_SIZE)
            return;
        size -= BLOCK_SIZE;
    }
}
