// Runs one ARM9 function (the game's or ours) on a made-up memory and reports everything it did.
//
// The made-up world needs no types. Every word that no module holds has a value worked out from its address and the
// run's seed, so both versions see the same world however they walk it. When the game's version uses a word as a
// pointer (or as an index, or calls it) and the made-up value can't be one, the word it came from gets a value that
// can, and the run starts over: the world learns its shape from the game's own code.
//
// Chance rarely meets a test like `mode == 0x181`. So steer() also remembers where each compared value came from, gives
// that word the value the test looks for, and keeps the worlds that reach something new.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

enum { OK, BUDGET, BAD_ADDRESS, BAD_INSTRUCTION, BAD_CALL, UNSET_STACK, DEPTH };
enum : u32 {
    PAGE = 0x1000,
    HEAP = 0x10000000, HEAP_SIZE = 0x01000000,   // where made-up pointers lead
    STUBS = 0x0C000000, STUBS_SIZE = 0x01000000, // where made-up function pointers lead
    STACK = 0x0E000000, STACK_SIZE = 0x40000,
    SP0 = STACK + STACK_SIZE - 0x1000,
    STOP = 0x0F000000,
    NONE = 0xFFFFFFFF, JUNK = 0xFFFFFFFE,        // from nowhere; what a register holds that nobody set
    FROM_CALL = 0xE0000000, FROM_ARG = 0xD0000000
};

struct Page { u8* data; u8* written; bool image; };
struct Call { u32 target, args[4], lr; };
struct Io { u32 addr, size, value; };
struct Write { u32 addr, value, old; };
struct Passed { u32 at; u32 key; bool guess; };      // guess: what was called, and so how much it fills, isn't known

static u8* gImage[1 << 20];
// Behind a page's bytes: a bit for each of its words that a module's file covers. The variables behind that are made up.
static bool inImage(u32 a) { const u8* p = gImage[a >> 12]; return p && p[PAGE + (a & 0xFFF) / 32] >> ((a & 0xFFF) / 4 & 7) & 1; }
static Page gPage[1 << 20];
static std::vector<u32> gTouched;
static std::vector<Call> gCalls;
static std::vector<Io> gIo;
static std::vector<Write> gWrites;
static std::vector<Passed> gPassed;
static std::vector<u8> gGave;                     // per call of the game's run: which registers held addresses in the stack
static std::unordered_map<u32, u32> gFix; // word address (or FROM_...) -> value
static u8 gStackSet[STACK_SIZE];                 // per byte: 1 written, 2 made up
static bool gSaved[STACK_SIZE / 4];              // per word: a register that a function saved at its start
static u32 gStackLow = STACK;                   // the lowest one used since the last reset
static bool gUnset;                             // the run read stack, or worked with a register, that nothing had set
static bool gUnsetResult;                       // the same for the result
static std::unordered_map<u32, u8> gWords;      // how many words of arguments functions take
static u32 gStackFrom[STACK_SIZE / 4];
static std::unordered_set<u32> gReturnsThis;    // constructors and destructors: the ABI has them return their object
static std::unordered_map<u32, u8> gKind;       // functions whose result is narrower than a word: 1 bool, 2 u8, 3 s8, 4 u16, 5 s16
static std::unordered_set<u32> gStarts;         // where functions start: made-up pointers can only lead there
struct Outputs { u8 from[8], to[8]; };
static std::unordered_map<u32, Outputs> gOutputs;  // which bytes behind its arguments a function writes
static u8 gStubKind;                            // the same as gKind, for calls through made-up pointers
static bool gStubCalled;
static u32 gArg[8], gArgs;                // the made-up pointers among the arguments
static u32 gSeed, gStatus, gBadAddr, gBadPc, gFixAt, gFixValue;
static bool gLearning, gMock;
static u32 gLo, gHi, gSelfLo, gSelfHi;
struct Guard { u32 lo, hi, word; };
static std::vector<Guard> gGuards;              // code that fills a function's own static table at the first call, and the word that tells
static bool gQuiet;                             // it is running: what it writes isn't recorded with the other writes
static std::vector<Write> gQuietWrites;
static u32 gEnd;                                // a function that never returns: a run is over when it gets there
static bool gEnded;                             // it got there
static std::vector<std::pair<u32, u32>> gSetUps;  // what the game's code called meanwhile, and for which object
static u32 gQuietEnd;                           // where ours goes on after such a call
static std::unordered_map<u32, u32> gIoReads;  // how often each of the hardware's registers was read
static u32 gSkipped;                            // a function that does nothing when it is called
struct Back { u32 lr, sp; };
static std::vector<Back> gBools;                // running functions that return a bool
static bool gOdd;                               // one returned something else than 0 and 1
struct OnStack { u32 word[8]; };
static std::vector<OnStack> gOnStack;           // the arguments of each call that go by the stack; 0x5AFE0004 is none
static u8* gCover;
static u32 gDivisions[2];                       // the functions that divide
static bool gVariables;                         // in every fourth group of worlds, variables have other values than at the start
static std::unordered_set<u32> gWritable;       // words of the modules' data that the game changes
static bool gTrack;
static std::vector<u8> gFeat;                   // per instruction of the function: 1 when it ran, 2 when its condition kept it from running
static u32 gNew;                                // how much of that the last run added
static u32 gObjects;                            // the arguments that are objects, by bit: never NULL; 16 bits further: the ones to leave alone
static u32 gCompared;                           // the constant of the last comparison: how many cases a switch has
static u32 gStride;                             // when set, objects this far apart are alike: lists whose items are all in one state
static u64 gDivNum, gDivDen, gSqrtIn;
static u16 gDivCnt, gSqrtCnt;

static u32 mix(u32 a, u32 b)
{
    u64 h = (u64(a) * 0x9E3779B97F4A7C15ull) ^ (u64(b) * 0xC2B2AE3D27D4EB4Full);
    h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32;
    return u32(h);
}

// A made-up value: often small, sometimes a pointer, a fixed-point number, two halfwords or anything.
static u32 madeUp(u32 key)
{
    u32 h = mix(key, gSeed), v = mix(key ^ 0x5A5A5A5A, gSeed);
    if (gSeed / 2 % 4 == 3 && h % 8 < 7)
        return h >> 8 & 1;              // every fourth world has little variety, so that things are equal
    switch (h % 16) {
    case 0: case 1: return 0;
    case 2: case 3: return 1;
    case 4: case 5: return v % 9;
    case 6: return u32(-s32(v % 9));
    case 9: if (gArgs) return gArg[v % gArgs];   // objects that know each other
        [[fallthrough]];
    case 7: case 8: return HEAP + (v & (HEAP_SIZE - 1) & ~15u);
    case 10: case 11: return u32(s32(v) >> 11);              // about +-256.0 as fx32
    case 12: return (v & 0x0007001F) | (v & 0x80000000) >> 8;
    case 13: return (v % 5) | (v >> 8) % 5 << 8 | (v >> 16) % 5 << 16 | (v >> 24) % 5 << 24;
    case 14: return u32(s32(v) >> (v & 31));
    default: return v;
    }
}

// The address that stands for all that are alike.
static u32 alike(u32 a) { return gStride && a >= HEAP && a < HEAP + HEAP_SIZE + 0x100000 ? HEAP + (a - HEAP) % gStride : a; }

static bool valid(u32 a)
{
    return (a >= 0x01FF8000 && a < 0x02800000) || (a >= 0x04000000 && a < 0x04002000) || (a >= 0x04100000 && a < 0x04100020) ||
           (a >= 0x05000000 && a < 0x07000800) || (a >= 0x08000000 && a < 0x0A010000) || (a >= HEAP && a < HEAP + HEAP_SIZE + 0x100000) ||
           (a >= STACK && a < STACK + STACK_SIZE);
}

static bool guards(u32 a)
{
    for (auto& g : gGuards) if (g.word == a) return true;
    return false;
}

#define MAX_PAGES 0x10000                       // 256 MB: a run that goes through all of memory doesn't end
static void stop(u32 status, u32 addr);
static Page& page(u32 a)
{
    u32 n = a >> 12;
    Page& p = gPage[n];
    if (p.data)
        return p;
    p.data = (u8*)malloc(PAGE);
    p.written = (u8*)calloc(PAGE / 4, 1);
    gTouched.push_back(n);
    if (gTouched.size() > MAX_PAGES) stop(BUDGET, a);
    u32 base = n << 12;
    for (u32 i = 0; i < PAGE; i += 4) {
        u32 v;
        if (inImage(base + i)) {
            memcpy(p.data + i, gImage[n] + i, 4);
            bool other = gVariables && gSeed / 8 % 4 == 1 && !guards(base + i);
            if ((gFix.empty() && !other) || !gWritable.count(base + i)) continue;
            auto f = gFix.find(base + i);
            u32 v = f != gFix.end() ? f->second : madeUp(base + i);
            if (f != gFix.end() || other) memcpy(p.data + i, &v, 4);
            continue;
        }
        if (base >= STACK && base < STACK + STACK_SIZE)
            v = 0;
        else if (guards(base + i))
            v = 0;              // not set up yet: the game looks at bit 0, clang at the whole byte
        else {
            u32 key = alike(base + i);
            auto f = gFix.empty() ? gFix.end() : gFix.find(key);
            v = f != gFix.end() ? f->second : madeUp(key);
        }
        memcpy(p.data + i, &v, 4);
    }
    return p;
}

struct Cpu {
    u32 r[16];
    u32 from[16];          // where a register's value was loaded from, to know what to correct
    bool n, z, c, v, q, t;
    u32 depth;
};
static Cpu C;

static void stop(u32 status, u32 addr)
{
    if (!gStatus) { gStatus = status; gBadAddr = addr; gBadPc = C.r[15]; }
}

static void wantPointer(int rn, int rm)
{
    // Correct the base if it isn't a pointer, else the index.
    int reg = rn;
    bool index = false;
    if (rm >= 0 && valid(C.r[rn]) && C.r[rn] >= 0x01FF8000) { reg = rm; index = true; }
    else if (rm >= 0 && C.from[rn] >= JUNK && C.from[rm] < JUNK) reg = rm;          // the index comes first
    u32 at = C.from[reg];
    if (!gLearning || at >= JUNK)
        return;
    gFixAt = at;
    gFixValue = index ? mix(at, gSeed) % 4 : HEAP + (mix(at ^ 0x1234, gSeed) & (HEAP_SIZE - 1) & ~15u);
}

// A made-up base that isn't aligned for the access: nobody passes such pointers.
static bool crooked(int rn, u32 size)
{
    if (!gLearning || rn < 0 || !(C.r[rn] & (size - 1)) || C.r[rn] < 0x01000000 || C.from[rn] >= JUNK || gFix.count(C.from[rn])) return false;
    gFixAt = C.from[rn];
    gFixValue = HEAP + (mix(gFixAt ^ 0x1234, gSeed) & (HEAP_SIZE - 1) & ~15u);
    return true;
}

static bool isIo(u32 a) { return (a >= 0x04000000 && a < 0x04002000) || (a >= 0x04100000 && a < 0x04100020); }

static u32 ioRead(u32 a)
{
    a &= ~3u;
    s64 num = s64(gDivNum), den = s64(gDivDen);
    int mode = gDivCnt & 3;
    if (mode == 0) num = s32(num);
    if (mode != 2) den = s32(den);
    s64 quot, rem;
    if (den == 0) { quot = num < 0 ? 1 : -1; rem = num; }
    else if (den == -1) { quot = s64(-u64(num)); rem = 0; }
    else { quot = num / den; rem = num % den; }
    switch (a) {
    case 0x04000280: return gDivCnt | (gDivDen == 0 ? 0x4000 : 0);
    case 0x04000290: return u32(gDivNum);
    case 0x04000294: return u32(gDivNum >> 32);
    case 0x04000298: return u32(gDivDen);
    case 0x0400029C: return u32(gDivDen >> 32);
    case 0x040002A0: return u32(quot);
    case 0x040002A4: return u32(u64(quot) >> 32);
    case 0x040002A8: return u32(rem);
    case 0x040002AC: return u32(u64(rem) >> 32);
    case 0x040002B0: return gSqrtCnt;
    case 0x040002B4: {
        u64 x = gSqrtCnt & 1 ? gSqrtIn : u32(gSqrtIn), res = 0;
        for (int b = 31; b >= 0; b--) {
            u64 t = res | u64(1) << b;
            if (t * t <= x) res = t;
        }
        return u32(res);
    }
    case 0x040002B8: return u32(gSqrtIn);
    case 0x040002BC: return u32(gSqrtIn >> 32);
    }
    auto f = gFix.empty() ? gFix.end() : gFix.find(a);
    // The code may wait for a change: from some time on every read gives something else.
    u32 n = ++gIoReads[a];
    u32 reg = a & ~0x1000u;
    bool still = reg < 0x04000070 && reg != 0x04000004;         // the display's settings, but not its status
    if (n > 64 && !still) return madeUp(a + (n - 64) * 0x10001);
    return f != gFix.end() ? f->second : madeUp(a);
}

static void put(u64& reg, u32 a, u32 size, u32 v)
{
    u32 sh = (a & 7) * 8;
    u64 mask = (size == 4 ? 0xFFFFFFFFull : (1ull << size * 8) - 1) << sh;
    reg = (reg & ~mask) | (u64(v) << sh & mask);
}

static void ioWrite(u32 a, u32 size, u32 v)
{
    gIo.push_back({ a, size, v });
    if (a >= 0x04000280 && a < 0x04000284 && a == 0x04000280) gDivCnt = u16(v);
    else if (a >= 0x04000290 && a < 0x04000298) put(gDivNum, a, size, v);
    else if (a >= 0x04000298 && a < 0x040002A0) put(gDivDen, a, size, v);
    else if (a == 0x040002B0) gSqrtCnt = u16(v);
    else if (a >= 0x040002B8 && a < 0x040002C0) put(gSqrtIn, a, size, v);
}

// A made-up pointer that happens to lead to the hardware's registers.
static bool lostIo(int rn, int rm)
{
    if (rn < 0 || !gLearning || C.from[rn] >= JUNK || gFix.count(C.from[rn])) return false;
    wantPointer(rn, rm);
    return true;
}

static bool isStack(u32 a) { return a >= STACK && a < STACK + STACK_SIZE; }

// An index that leads out of a table on the stack: the game never has such a number.
static void indexed(u32 a, int rn, int rm)
{
    if (gLearning && rn >= 0 && rm >= 0 && isStack(C.r[rn]) && (!isStack(a) || a >= SP0 || gSaved[(a - STACK) / 4])) gOdd = true;
}

static u32 read(u32 a, u32 size, int rn = -1, int rm = -1)
{
    indexed(a, rn, rm);
    if (crooked(rn, size)) { stop(BAD_ADDRESS, a); return 0; }
    if (gLearning && a & (size - 1)) gOdd = true;                   // the game's own pointers are never misaligned
    a &= ~(size - 1);
    if (!valid(a)) {
        if (rn >= 0) wantPointer(rn, rm);
        stop(BAD_ADDRESS, a);
        return 0;
    }
    if (isIo(a) && lostIo(rn, rm)) { stop(BAD_ADDRESS, a); return 0; }
    if (isIo(a)) {
        u32 w = ioRead(a) >> (a & 3) * 8;
        return size == 4 ? w : w & ((1u << size * 8) - 1);
    }
    Page& p = page(a);
    if (isStack(a)) {
        if (a < gStackLow) gStackLow = a & ~3u;
        for (u32 b = a; b < a + size; b++) {
            if (gStackSet[b - STACK]) continue;
            // Never written: a callee that only got logged may have been meant to fill it.
            const Passed* best = nullptr;
            for (auto& q : gPassed)
                if (q.at <= b && b - q.at < 0x100 && (!best || q.at >= best->at)) best = &q;
            if (best) {
                gUnset |= best->guess && b - best->at >= 4;
                u32 o = b - best->at, key = best->key ^ (o & ~3u) * 0x10001;
                auto f = gFix.empty() ? gFix.end() : gFix.find(key);
                p.data[b & 0xFFF] = u8((f != gFix.end() ? f->second : madeUp(key)) >> (o & 3) * 8);
                gStackSet[b - STACK] = 2;
                gStackFrom[(b - STACK) / 4] = best->at & 3 || key >= JUNK ? NONE : key;     // it may be meant as a pointer
            } else {
                gUnset = true;
                if (gMock && gLearning) stop(UNSET_STACK, a);       // clang may load what it won't use: in ours it's no mistake yet
                break;
            }
        }
    }
    u32 v = 0;
    memcpy(&v, p.data + (a & 0xFFF), size);
    return v;
}

static void write(u32 a, u32 size, u32 v, int rn = -1, int rm = -1, u32 from = NONE)
{
    indexed(a, rn, rm);
    if (crooked(rn, size)) { stop(BAD_ADDRESS, a); return; }
    if (gLearning && a & (size - 1)) gOdd = true;
    a &= ~(size - 1);
    if (!valid(a)) {
        if (rn >= 0) wantPointer(rn, rm);
        stop(BAD_ADDRESS, a);
        return;
    }
    if (isIo(a) && lostIo(rn, rm)) { stop(BAD_ADDRESS, a); return; }
    if (isIo(a)) { ioWrite(a, size, size == 4 ? v : v & ((1u << size * 8) - 1)); return; }
    Page& p = page(a);
    if (isStack(a)) {
        if (a < gStackLow) gStackLow = a & ~3u;
        memset(gStackSet + (a - STACK), 1, size);
        gSaved[(a - STACK) / 4] = false;
        gStackFrom[(a - STACK) / 4] = size == 4 ? from : NONE;
    } else if (p.written[(a & 0xFFF) / 4] != 1 && !(gQuiet && p.written[(a & 0xFFF) / 4])) {
        p.written[(a & 0xFFF) / 4] = gQuiet ? 2 : 1;
        u32 old;
        memcpy(&old, p.data + (a & 0xFFC), 4);
        (gQuiet ? gQuietWrites : gWrites).push_back({ a & ~3u, 0, old });
    }
    memcpy(p.data + (a & 0xFFF), &v, size);
}

static u32 ror(u32 v, u32 n) { n &= 31; return n ? v >> n | v << (32 - n) : v; }

static u32 loadWord(u32 a, int rn, int rm) { return ror(read(a, 4, rn, rm), (a & 3) * 8); }

static u32 sourceOf(u32 a)      // what a word loaded from this address came from
{
    a &= ~3u;
    if (isStack(a)) return gStackFrom[(a - STACK) / 4];
    if (isIo(a) || inImage(a)) return NONE;
    if (valid(a) && (page(a).written[(a & 0xFFF) / 4] || guards(a))) return NONE;
    return alike(a);
}

static void setNZ(u32 v) { C.n = v >> 31; C.z = v == 0; }

static u32 addc(u32 a, u32 b, u32 c, bool s)
{
    u64 r = u64(a) + b + c;
    if (s) { setNZ(u32(r)); C.c = r >> 32; C.v = (~(a ^ b) & (a ^ u32(r))) >> 31; }
    return u32(r);
}

static bool cond(u32 c)
{
    switch (c) {
    case 0: return C.z; case 1: return !C.z; case 2: return C.c; case 3: return !C.c;
    case 4: return C.n; case 5: return !C.n; case 6: return C.v; case 7: return !C.v;
    case 8: return C.c && !C.z; case 9: return !C.c || C.z; case 10: return C.n == C.v; case 11: return C.n != C.v;
    case 12: return !C.z && C.n == C.v; case 13: return C.z || C.n != C.v;
    }
    return true;
}

static u32 shift(u32 type, u32 v, u32 n, bool imm, bool& co)
{
    if (imm && n == 0) {
        if (type == 0) return v;
        if (type == 3) { u32 r = v >> 1 | u32(co) << 31; co = v & 1; return r; }
        n = 32;
    }
    if (n == 0) return v;
    switch (type) {
    case 0: co = n <= 32 ? v >> (32 - n) & 1 : 0; return n < 32 ? v << n : 0;
    case 1: co = n <= 32 ? v >> (n - 1) & 1 : 0; return n < 32 ? v >> n : 0;
    case 2: if (n >= 32) { co = v >> 31; return u32(s32(v) >> 31); } co = v >> (n - 1) & 1; return u32(s32(v) >> n);
    default: v = ror(v, n); co = v >> 31; return v;
    }
}

// Go to an address: inside code, back to the caller, or a call that is only logged.
struct Behind { u32 word[4], set; };            // what an argument that points to the stack points to, and which bytes the code set
static std::vector<Behind> gBehind;             // eight for each call: r0 to r3 and the first four on the stack

static Behind behind(u32 at)
{
    Behind b = {};
    if (!isStack(at) || !isStack(at + 15)) return b;
    for (u32 i = 0; i < 16; i++) {
        ((u8*)b.word)[i] = page(at + i).data[at + i & 0xFFF];
        b.set |= u32(gStackSet[at + i - STACK] == 1) << i;
    }
    return b;
}

static void answer(u32 target, u32 lr)
{
    u32 k = u32(gCalls.size());
    u32 junk = 0;
    for (int i = 0; i < 4; i++) junk |= u32(C.from[i] == JUNK) << i;
    gCalls.push_back({ target, { C.r[0], C.r[1], C.r[2], C.r[3] }, junk });
    auto words = gWords.find(target & ~1u);
    OnStack more;
    for (u32 i = 0; i < 8; i++) {
        u32 a = C.r[13] + 4 * i;
        bool there = words != gWords.end() && i + 4 < words->second && isStack(a + 3) && gStackSet[a - STACK];
        more.word[i] = there ? *(u32*)(page(a).data + (a & 0xFFF)) : 0x5AFE0004;
    }
    gOnStack.push_back(more);
    for (int i = 0; i < 4; i++) gBehind.push_back(behind(C.r[i]));
    for (int i = 0; i < 4; i++) gBehind.push_back(behind(more.word[i]));
    auto outputs = gOutputs.find(target & ~1u);
    u8 gave = 0;
    for (int i = 0; i < 4; i++) gave |= (isStack(C.r[i]) && C.from[i] != JUNK) << i;
    if (gLearning) {
        gGave.resize(k + 1);
        gGave[k] = gave;
    }
    // Nobody knows how many arguments the function takes: what only ours has in a register is left over.
    u8 left = words == gWords.end() && !gLearning && k < gGave.size() ? gave & ~gGave[k] : 0;
    for (int i = 0; i < 8; i++) {
        u32 at = i < 4 ? C.r[i] : more.word[i - 4];
        if (i < 4 && left >> i & 1) continue;
        if (outputs != gOutputs.end() && outputs->second.from[i] == 255) continue;      // it only reads there
        if (isStack(at) && (i >= 4 || C.from[i] != JUNK) && (words == gWords.end() || i < words->second)) {
            // What an earlier call had put there may be something else now, and so is what the function is known to write.
            u32 end = std::min(at + 0x100, STACK + STACK_SIZE), from = 1, to = 0;
            if (outputs != gOutputs.end()) from = at + outputs->second.from[i], to = at + outputs->second.to[i];
            for (auto& q : gPassed)
                if (q.at > at) end = std::min(end, q.at);
            for (u32 b = at; b < end; b++)
                if (gStackSet[b - STACK] == 2) gStackSet[b - STACK] = 0;
            for (u32 b = from; b < to && b < STACK + STACK_SIZE; b++) gStackSet[b - STACK] = 0;
            if (from < to)
                gPassed.erase(std::remove_if(gPassed.begin(), gPassed.end(), [&](const Passed& q) { return q.at > at && q.at < to; }), gPassed.end());
            gPassed.push_back({ at, mix(k * 8 + i, 0x77777777), !gMock });
        }
    }
    for (int i = gReturnsThis.count(target & ~1u); i < 2; i++) {
        u32 key = FROM_CALL | k * 2 + i;
        auto f = gFix.find(key);
        C.r[i] = f != gFix.end() ? f->second : madeUp(key);
        C.from[i] = key;
    }
    bool stub = target >= STUBS && target < STUBS + STUBS_SIZE;
    gStubCalled |= stub;
    auto kind = gKind.find(target & ~1u);
    u32 what = stub ? gStubKind : kind != gKind.end() ? kind->second : 0;
    if (what != 6 && !gReturnsThis.count(target & ~1u)) C.from[1] = JUNK;       // no second word of a result
    switch (what) {
    case 1: C.r[0] = C.r[0] >> 4 ? C.r[0] >> 4 & 1 : C.r[0] & 1; break;
    case 2: C.r[0] = u8(C.r[0]); break;
    case 3: C.r[0] = u32(s8(C.r[0])); break;
    case 4: C.r[0] = u16(C.r[0]); break;
    case 5: C.r[0] = u32(s16(C.r[0])); break;
    }
    // What a call may destroy holds made-up values: code that relies on them would differ.
    for (int i = 2; i < 4; i++) { C.r[i] = mix(k, 0xDEAD0000 + i) | 1; C.from[i] = JUNK; }
    C.r[12] = mix(k, 0xDEAD000C) | 1; C.from[12] = JUNK;
    if (lr >= STUBS && lr < STUBS + STUBS_SIZE) { C.r[15] = STOP; gEnded = true; return; }      // it left for another program
    C.r[15] = lr & ~1u;
    C.t = lr & 1;
}

// The compiler's own helpers (division, floats) always run: clang calls them at other times.
static bool isHelper(u32 a) { return a >= 0x0207D508 && a < 0x0207E528; }

static std::vector<std::pair<u32, u32>> gOpen;       // helpers that run even when calls are only logged: what they call gets logged

static bool isOpen(u32 a)
{
    for (auto& r : gOpen)
        if (a == r.first || (a > r.first && a < r.second && C.r[15] >= r.first && C.r[15] < r.second + 8)) return true;
    return false;
}

static bool isCode(u32 a) { return a >= 0x01FF8000 && a < 0x02800000; }

static void jump(u32 a, bool call, int reg)   // C.r[14] is set already for calls
{
    if ((a & ~1u) == STOP) { C.r[15] = STOP; return; }
    u32 at = a & ~1u;
    if (call && gSkipped && at == gSkipped) { C.r[15] = C.r[14] & ~1u; C.t = C.r[14] & 1; return; }
    if (at == gEnd && at) { answer(at, STOP); C.r[0] = 0x5AFE0004; gEnded = true; return; }
    if (call && gQuiet && gLearning && C.r[14] > gLo && C.r[14] <= gHi) gSetUps.push_back({ at, C.r[0] });
    if (call && !gLearning && !gQuiet)
        for (auto& s : gSetUps)
            if (s.first == at && s.second == C.r[0]) { gQuiet = true; gQuietEnd = C.r[14] & ~1u; }
    bool inside = gQuiet || isOpen(at) || isHelper(at) || isHelper(C.r[15]) || (at >= gLo && at < gHi) || (at >= gSelfLo && at < gSelfHi);
    if (at >= STUBS && at < STUBS + STUBS_SIZE) { answer(at, C.r[14]); return; }
    bool lost = reg >= 0 && reg < 14 && gLearning && C.from[reg] < JUNK;      // a made-up pointer
    if (lost || !isCode(at) || !inImage(at)) {
        if (reg >= 0 && gLearning && C.from[reg] < JUNK) {
            gFixAt = C.from[reg];
            gFixValue = STUBS + (C.from[reg] & 0xFFC) + (mix(C.from[reg] & ~0xFFFu, gSeed) & 0xFF) * 0x1000;
        }
        else if (gMock && isCode(at) && (call || reg != 14)) { answer(at | (a & 1), C.r[14]); return; }     // an overlay that isn't loaded
        stop(BAD_CALL, a);
        return;
    }
    if (gMock && !inside) {
        // A call, or a jump to another function at the end of this one.
        bool ret = !call && reg == 14;
        if (!ret) { answer(at | (a & 1), C.r[14]); return; }
    }
    if (call && gLearning && C.r[14] > gLo && C.r[14] <= gHi) {
        auto words = gWords.find(at);
        for (u32 i = 0; words != gWords.end() && i < words->second && i < 4; i++) gUnset |= C.from[i] == JUNK;
    }
    if (call && gLearning && !C.r[1] && (at == gDivisions[0] || at == gDivisions[1])) gOdd = true;     // the game never divides by 0
    if (call && gBools.size() < 100) {
        auto kind = gKind.find(at);
        if (kind != gKind.end() && kind->second == 1) gBools.push_back({ C.r[14] & ~1u, C.r[13] });
    }
    C.t = a & 1;
    C.r[15] = at;
}

static void arm(u32 op)
{
    u32 pc = C.r[15];
    C.r[15] = pc + 8;
    u32 cc = op >> 28;
    #define NEXT() do { if (C.r[15] == pc + 8) C.r[15] = pc + 4; } while (0)
    if (cc == 15) {
        if ((op & 0xFE000000) == 0xFA000000) {
            u32 t = pc + 8 + (s32(op << 8) >> 6) + (op >> 23 & 2);
            C.r[14] = pc + 4;
            jump(t | 1, true, -1);
            return;
        }
        if ((op & 0xFD70F000) == 0xF550F000) { C.r[15] = pc + 4; return; }
        stop(BAD_INSTRUCTION, op);
        return;
    }
    if (cc != 14 && !cond(cc)) { C.r[15] = pc + 4; return; }
    u32 k = op >> 25 & 7, rn = op >> 16 & 15, rd = op >> 12 & 15, rs = op >> 8 & 15, rm = op & 15;
    if (k == 5) {
        u32 t = pc + 8 + (s32(op << 8) >> 6);
        if (op & 1 << 24) { C.r[14] = pc + 4; jump(t, true, -1); }
        else jump(t, false, -1);
        return;
    }
    if (k == 0 && (op & 0x0FFFFFD0) == 0x012FFF10) {
        u32 t = C.r[rm];
        if (op & 0x20) C.r[14] = pc + 4;
        jump(t, op & 0x20 || (rm != 14 && C.r[14] == pc + 4), rm);
        return;
    }
    if (k == 0 && (op & 0x90) == 0x90) {
        if (!(op & 0x60)) {
            if (op & 1 << 24) {                         // SWP
                u32 a = C.r[rn], size = op & 1 << 22 ? 1 : 4;
                u32 v = size == 4 ? loadWord(a, rn, -1) : read(a, 1, rn);
                write(a, size, C.r[rm], rn);
                C.r[rd] = v; C.from[rd] = NONE;
            } else {
                u32 a = C.r[rm], b = C.r[rs];
                if (op & 1 << 23) {
                    u64 r = op & 1 << 22 ? u64(s64(s32(a)) * s32(b)) : u64(a) * b;
                    if (op & 1 << 21) r += u64(C.r[rn]) << 32 | C.r[rd];
                    C.r[rd] = u32(r); C.r[rn] = u32(r >> 32);
                    C.from[rd] = C.from[rn] = NONE;
                    if (op & 1 << 20) { C.n = r >> 63; C.z = r == 0; }
                } else {
                    u32 r = a * b + (op & 1 << 21 ? C.r[rd] : 0);
                    C.r[rn] = r; C.from[rn] = NONE;
                    if (op & 1 << 20) setNZ(r);
                }
            }
            NEXT();
            return;
        }
        u32 off = op & 1 << 22 ? (op >> 4 & 0xF0) | (op & 15) : C.r[rm];
        int ri = op & 1 << 22 ? -1 : int(rm);
        u32 base = C.r[rn], end = op & 1 << 23 ? base + off : base - off, a = op & 1 << 24 ? end : base;
        u32 sh = op >> 5 & 3;
        if (op & 1 << 20) {
            u32 v = sh == 1 ? read(a, 2, rn, ri) : sh == 2 ? u32(s32(s8(read(a, 1, rn, ri)))) : u32(s32(s16(read(a, 2, rn, ri))));
            if (!(op & 1 << 24) || op & 1 << 21) C.r[rn] = end;
            C.r[rd] = v;
            C.from[rd] = sh == 1 || sh == 3 ? NONE : NONE;
        } else if (sh == 1) {
            write(a, 2, C.r[rd], rn, ri);
            if (!(op & 1 << 24) || op & 1 << 21) C.r[rn] = end;
        } else if (sh == 2) {                           // LDRD
            u32 lo = read(a, 4, rn, ri), hi = read(a + 4, 4, rn, ri);
            u32 fl = sourceOf(a), fh = sourceOf(a + 4);
            if (!(op & 1 << 24) || op & 1 << 21) C.r[rn] = end;
            C.r[rd] = lo; C.r[rd + 1] = hi; C.from[rd] = fl; C.from[rd + 1] = fh;
        } else {
            write(a, 4, C.r[rd], rn, ri, C.from[rd]); write(a + 4, 4, C.r[rd + 1], rn, ri, C.from[rd + 1]);
            if (!(op & 1 << 24) || op & 1 << 21) C.r[rn] = end;
        }
        NEXT();
        return;
    }
    if (k == 0 && (op & 0x01900000) == 0x01000000) {    // MRS, MSR, CLZ, saturating and halfword multiplies
        u32 o = op >> 21 & 3;
        s32 a = s32(C.r[rm]), b = s32(C.r[rs]);
        if ((op & 0xF0) == 0) {
            if (o & 1) { u32 v = C.r[rm]; if (op & 1 << 16) gIo.push_back({ 0xC8000000, 4, v & 0xFF }); if (op & 1 << 19) { C.n = v >> 31; C.z = v >> 30 & 1; C.c = v >> 29 & 1; C.v = v >> 28 & 1; C.q = v >> 27 & 1; } }
            else { C.r[rd] = u32(C.n) << 31 | u32(C.z) << 30 | u32(C.c) << 29 | u32(C.v) << 28 | u32(C.q) << 27 | (madeUp(0xC8000000) & 0xC0) | 0x1F; C.from[rd] = NONE; }
        } else if ((op & 0xF0) == 0x10 && o == 3) {
            C.r[rd] = a ? __builtin_clz(u32(a)) : 32; C.from[rd] = NONE;
        } else if ((op & 0xF0) == 0x50) {
            auto sat = [](s64 v) { if (v > 0x7FFFFFFF) { C.q = true; return s64(0x7FFFFFFF); } if (v < -0x80000000ll) { C.q = true; return -0x80000000ll; } return v; };
            s64 y = s32(C.r[rn]);
            if (o & 2) y = sat(y * 2);
            C.r[rd] = u32(sat(o & 1 ? a - y : a + y)); C.from[rd] = NONE;
        } else if ((op & 0x90) == 0x80) {
            s32 y = op & 0x40 ? b >> 16 : s16(b);
            s32 x = op & 0x20 ? a >> 16 : s16(a);
            if (o == 1) {
                u32 r = u32(s64(a) * y >> 16);
                if (!(op & 0x20)) r += C.r[rd];
                C.r[rn] = r;
            } else if (o == 2) {
                u64 r = (u64(C.r[rn]) << 32 | C.r[rd]) + u64(s64(x) * y);
                C.r[rd] = u32(r); C.r[rn] = u32(r >> 32); C.from[rd] = NONE;
            } else
                C.r[rn] = u32(x * y) + (o == 0 ? C.r[rd] : 0);
            C.from[rn] = NONE;
        } else
            stop(BAD_INSTRUCTION, op);
        NEXT();
        return;
    }
    if (k == 1 && (op & 0x01B00000) == 0x01200000) {     // MSR immediate
        if (op & 1 << 16) gIo.push_back({ 0xC8000000, 4, op & 0xFF });
        NEXT();
        return;
    }
    if (k <= 1) {
        bool co = C.c;
        u32 b;
        int only = -1;                                  // the register the result is a plain copy or offset of
        if (k == 1) {
            u32 rot = (op >> 8 & 15) * 2;
            b = ror(op & 0xFF, rot);
            if (rot) co = b >> 31;
        } else if (op & 0x10) {
            u32 v = rm == 15 ? pc + 12 : C.r[rm];
            b = shift(op >> 5 & 3, v, C.r[rs] & 0xFF, false, co);
        } else {
            b = shift(op >> 5 & 3, C.r[rm], op >> 7 & 31, true, co);
        }
        u32 a = rn == 15 && k == 0 && op & 0x10 ? pc + 12 : C.r[rn], o = op >> 21 & 15, r = 0;
        bool s = op >> 20 & 1, logic = false;
        switch (o) {
        case 0: case 8: r = a & b; logic = true; break;
        case 1: case 9: r = a ^ b; logic = true; break;
        case 2: case 10: r = addc(a, ~b, 1, s); break;
        case 3: r = addc(b, ~a, 1, s); break;
        case 4: case 11: r = addc(a, b, 0, s); break;
        case 5: r = addc(a, b, C.c, s); break;
        case 6: r = addc(a, ~b, C.c, s); break;
        case 7: r = addc(b, ~a, C.c, s); break;
        case 12: r = a | b; logic = true; break;
        case 13: r = b; logic = true; break;
        case 14: r = a & ~b; logic = true; break;
        case 15: r = ~b; logic = true; break;
        }
        if (s && logic) { setNZ(r); C.c = co; }
        if (o < 8 || o > 11) {
            if (o == 13 && k == 0) only = rm;            // also shifted: an index is corrected through it
            else if ((o == 4 || o == 2) && k == 1) only = rn;
            else if (o == 4 && k == 0) only = valid(a) && a >= HEAP ? int(rn) : valid(b) && b >= HEAP ? int(rm) : C.from[rn] >= JUNK && C.from[rm] < JUNK ? int(rm) : int(rn);
            u32 from = only >= 0 ? C.from[only] : NONE;
            if (rd == 15) {
                C.r[15] = pc;
                if (o == 13 && k == 0 && !(op & 0xFF0)) jump(r, C.r[14] == pc + 4 && rm != 14, rm);
                else { C.r[15] = r & ~3u; }
                return;
            }
            C.r[rd] = r; C.from[rd] = from;
        }
        NEXT();
        return;
    }
    if (k == 2 || k == 3) {
        bool co = C.c;
        if (k == 3 && op & 0x10) { stop(BAD_INSTRUCTION, op); return; }
        u32 off = k == 2 ? op & 0xFFF : shift(op >> 5 & 3, C.r[rm], op >> 7 & 31, true, co);
        int ri = k == 2 ? -1 : int(rm);
        u32 base = C.r[rn], end = op & 1 << 23 ? base + off : base - off, a = op & 1 << 24 ? end : base;
        bool wb = !(op & 1 << 24) || op & 1 << 21, byte = op & 1 << 22;
        if (op & 1 << 20) {
            u32 v = byte ? read(a, 1, rn, ri) : loadWord(a, rn, ri);
            u32 from = byte || gStatus ? NONE : sourceOf(a);
            if (wb) C.r[rn] = end;
            if (rd == 15) { C.from[15] = from; jump(v, C.r[14] == pc + 4, 15); return; }
            C.r[rd] = v; C.from[rd] = from;
        } else {
            u32 v = rd == 15 ? pc + 12 : C.r[rd];
            write(a, byte ? 1 : 4, v, rn, ri, C.from[rd]);
            if (wb) C.r[rn] = end;
        }
        NEXT();
        return;
    }
    if (k == 4) {
        u32 list = op & 0xFFFF, count = __builtin_popcount(list), base = C.r[rn];
        bool up = op >> 23 & 1, pre = op >> 24 & 1, load = op >> 20 & 1;
        u32 a = up ? base + (pre ? 4 : 0) : base - count * 4 + (pre ? 0 : 4);
        u32 end = up ? base + count * 4 : base - count * 4, target = 0;
        bool toPc = false;
        u32 vals[16], from[16];
        for (int i = 0; i < 16; i++) if (list >> i & 1) {
            if (load) { vals[i] = read(a, 4, rn); from[i] = gStatus ? NONE : sourceOf(a); }
            else {
                write(a, 4, i == 15 ? pc + 12 : C.r[i], rn, -1, C.from[i]);
                if (rn == 13 && op >> 14 & 1 && isStack(a)) gSaved[(a - STACK) / 4] = true;
            }
            a += 4;
        }
        if (op & 1 << 21) C.r[rn] = end;
        if (load) for (int i = 0; i < 16; i++) if (list >> i & 1) {
            if (i == 15) { toPc = true; target = vals[15]; }
            else { C.r[i] = vals[i]; C.from[i] = from[i]; }
        }
        if (toPc) { C.r[15] = pc; C.r[14] = target; jump(target, false, 14); return; }
        NEXT();
        return;
    }
    if ((op & 0x0F000000) == 0x0F000000) {
        C.r[14] = C.r[14];
        u32 lr = C.r[14], from = C.from[14];
        answer(0xF0000000 | (op >> 16 & 0xFF), pc + 4);
        C.r[14] = lr; C.from[14] = from;
        return;
    }
    if ((op & 0x0F000010) == 0x0E000010 && rs == 15) {
        u32 key = 0xC0000000 | (op & 0x00EF00EF);
        if (op & 1 << 20) { if (rd != 15) { C.r[rd] = madeUp(key); C.from[rd] = NONE; } }
        else gIo.push_back({ key, 4, C.r[rd] });
        NEXT();
        return;
    }
    stop(BAD_INSTRUCTION, op);
}

static void thumb(u32 op)
{
    u32 pc = C.r[15];
    u32 rd = op & 7, rs = op >> 3 & 7, rn = op >> 6 & 7;
    C.r[15] = pc + 2;
    #define SET(r_, v_, f_) do { u32 v__ = (v_); C.r[r_] = v__; C.from[r_] = (f_); } while (0)
    switch (op >> 12) {
    case 0: case 1:
        if ((op >> 11) < 3) {
            bool co = C.c;
            u32 v = shift(op >> 11 & 3, C.r[rs], op >> 6 & 31, true, co);
            setNZ(v); C.c = co; SET(rd, v, C.from[rs]);
        } else {
            u32 b = op & 0x400 ? rn : C.r[rn];
            SET(rd, op & 0x200 ? addc(C.r[rs], ~b, 1, true) : addc(C.r[rs], b, 0, true), C.from[rs]);
        }
        return;
    case 2: case 3: {
        u32 r = op >> 8 & 7, i = op & 0xFF;
        switch (op >> 11 & 3) {
        case 0: setNZ(i); SET(r, i, NONE); break;
        case 1: addc(C.r[r], ~i, 1, true); break;
        case 2: SET(r, addc(C.r[r], i, 0, true), C.from[r]); break;
        case 3: SET(r, addc(C.r[r], ~i, 1, true), C.from[r]); break;
        }
        return;
    }
    case 4:
        if (op & 0x800) {
            u32 a = ((pc + 4) & ~3u) + (op & 0xFF) * 4;
            SET(op >> 8 & 7, read(a, 4), NONE);
            return;
        }
        if (op & 0x400) {
            u32 d = rd | (op >> 4 & 8), m = op >> 3 & 15, v = m == 15 ? pc + 4 : C.r[m], dv = d == 15 ? pc + 4 : C.r[d];
            switch (op >> 8 & 3) {
            case 0: v += dv; if (d == 15) C.r[15] = v & ~1u; else SET(d, v, C.from[d]); break;
            case 1: addc(dv, ~v, 1, true); break;
            case 2: if (d == 15) C.r[15] = v & ~1u; else SET(d, v, m == 15 ? NONE : C.from[m]); break;
            case 3: {
                if (op & 0x80) C.r[14] = (pc + 2) | 1;
                C.r[15] = pc;
                jump(v, op & 0x80, m == 15 ? -1 : int(m));
                break;
            }
            }
            return;
        }
        {
            u32 a = C.r[rd], b = C.r[rs], r = 0;
            bool co = C.c, keep = true;
            switch (op >> 6 & 15) {
            case 0: r = a & b; break;
            case 1: r = a ^ b; break;
            case 2: r = shift(0, a, b & 0xFF, false, co); C.c = co; break;
            case 3: r = shift(1, a, b & 0xFF, false, co); C.c = co; break;
            case 4: r = shift(2, a, b & 0xFF, false, co); C.c = co; break;
            case 5: r = addc(a, b, C.c, true); break;
            case 6: r = addc(a, ~b, C.c, true); break;
            case 7: r = shift(3, a, b & 0xFF, false, co); C.c = co; break;
            case 8: r = a & b; keep = false; break;
            case 9: r = addc(0, ~b, 1, true); break;
            case 10: addc(a, ~b, 1, true); return;
            case 11: addc(a, b, 0, true); return;
            case 12: r = a | b; break;
            case 13: r = a * b; break;
            case 14: r = a & ~b; break;
            case 15: r = ~b; break;
            }
            setNZ(r);
            if (keep) SET(rd, r, NONE);
        }
        return;
    case 5: {
        u32 a = C.r[rs] + C.r[rn];
        switch (op >> 9 & 7) {
        case 0: write(a, 4, C.r[rd], rs, rn, C.from[rd]); break;
        case 1: write(a, 2, C.r[rd], rs, rn); break;
        case 2: write(a, 1, C.r[rd], rs, rn); break;
        case 3: SET(rd, u32(s32(s8(read(a, 1, rs, rn)))), NONE); break;
        case 4: { u32 v = loadWord(a, rs, rn); SET(rd, v, gStatus ? NONE : sourceOf(a)); break; }
        case 5: SET(rd, read(a, 2, rs, rn), NONE); break;
        case 6: SET(rd, read(a, 1, rs, rn), NONE); break;
        case 7: SET(rd, u32(s32(s16(read(a, 2, rs, rn)))), NONE); break;
        }
        return;
    }
    case 6: {
        u32 a = C.r[rs] + (op >> 6 & 31) * 4;
        if (op & 0x800) { u32 v = loadWord(a, rs, -1); SET(rd, v, gStatus ? NONE : sourceOf(a)); }
        else write(a, 4, C.r[rd], rs, -1, C.from[rd]);
        return;
    }
    case 7: {
        u32 a = C.r[rs] + (op >> 6 & 31);
        if (op & 0x800) SET(rd, read(a, 1, rs), NONE); else write(a, 1, C.r[rd], rs);
        return;
    }
    case 8: {
        u32 a = C.r[rs] + (op >> 6 & 31) * 2;
        if (op & 0x800) SET(rd, read(a, 2, rs), NONE); else write(a, 2, C.r[rd], rs);
        return;
    }
    case 9: {
        u32 a = C.r[13] + (op & 0xFF) * 4, r = op >> 8 & 7;
        if (op & 0x800) { u32 v = loadWord(a, 13, -1); SET(r, v, gStatus ? NONE : sourceOf(a)); }
        else write(a, 4, C.r[r], 13, -1, C.from[r]);
        return;
    }
    case 10: SET(op >> 8 & 7, (op & 0x800 ? C.r[13] : (pc + 4) & ~3u) + (op & 0xFF) * 4, NONE); return;
    case 11:
        if ((op & 0xF00) == 0) { C.r[13] += op & 0x80 ? -((op & 0x7F) * 4) : (op & 0x7F) * 4; return; }
        if ((op & 0x600) == 0x400) {
            u32 list = op & 0xFF, sp = C.r[13];
            if (op & 0x800) {
                for (int i = 0; i < 8; i++) if (list >> i & 1) { u32 v = read(sp, 4, 13); SET(i, v, gStatus ? NONE : sourceOf(sp)); sp += 4; }
                if (op & 0x100) {
                    u32 t = read(sp, 4, 13);
                    C.r[13] = sp + 4; C.r[15] = pc; C.r[14] = t;
                    jump(t, false, 14);
                    return;
                }
                C.r[13] = sp;
            } else {
                sp -= (__builtin_popcount(list) + (op >> 8 & 1)) * 4;
                C.r[13] = sp;
                for (int i = 0; i < 8; i++) if (list >> i & 1) { write(sp, 4, C.r[i], 13, -1, C.from[i]); sp += 4; }
                if (op & 0x100) write(sp, 4, C.r[14], 13, -1, C.from[14]);
            }
            return;
        }
        break;
    case 12: {
        u32 b = op >> 8 & 7, a = C.r[b];
        for (int i = 0; i < 8; i++) if (op >> i & 1) {
            if (op & 0x800) { u32 v = read(a, 4, b); if (i != int(b)) SET(i, v, gStatus ? NONE : sourceOf(a)); else { a += 4; C.r[i] = v; b = 8; continue; } }
            else write(a, 4, C.r[i], b, -1, C.from[i]);
            a += 4;
        }
        if (b < 8) C.r[b] = a;
        return;
    }
    case 13:
        if ((op & 0xF00) == 0xF00) {
            u32 lr = C.r[14], from = C.from[14];
            answer(0xF0000000 | (op & 0xFF), (pc + 2) | 1);
            C.r[14] = lr; C.from[14] = from;
            return;
        }
        if (cond(op >> 8 & 15)) C.r[15] = pc + 4 + s32(s8(op)) * 2;
        return;
    case 14:
        if (!(op & 0x800)) { C.r[15] = pc; jump((pc + 4 + (s32(op << 21) >> 20)) | 1, false, -1); return; }
        break;
    case 15:
        if (!(op & 0x800)) {
            u32 nx = read(pc + 2, 2), t = pc + 4 + (s32(op << 21) >> 9) + (nx & 0x7FF) * 2;
            C.r[14] = (pc + 4) | 1;
            C.r[15] = pc;
            if ((nx >> 11) == 0x1F) { jump(t | 1, true, -1); return; }
            if ((nx >> 11) == 0x1D) { jump(t & ~3u, true, -1); return; }
        }
        break;
    }
    stop(BAD_INSTRUCTION, op);
}

// Where a register's value came from: a field of a word, and what was done to it since.
struct Op { u32 kind, c, old; };
struct Src {
    u32 at = NONE, word = 0;
    u8 sh = 0, bits = 32, sgn = 0, n = 0;
    Op ops[4];
};
struct Want { u64 key; u32 at, word; };
enum { ADD, AND, XOR, SHL, SHR, ASR, RSB };

static Src gSrc[16];
static std::unordered_map<u32, Src> gStackSrc;
struct Stored { Src src; u32 size; };
static std::unordered_map<u32, Stored> gStored;     // what the code put into memory, by address, outside the stack
static std::vector<Want> gWants;
static bool gRepairing;                         // see repair()
static std::vector<Src> gLoads;                 // what was read then
static u32 gSalt, gFlagsAt;

static u32 forward(const Op& o, u32 v)
{
    switch (o.kind) {
    case ADD: return v + o.c;
    case AND: return v & o.c;
    case XOR: return v ^ o.c;
    case SHL: return v << o.c;
    case SHR: return v >> o.c;
    case ASR: return u32(s32(v) >> o.c);
    default: return o.c - v;
    }
}

static Src then(Src s, u32 kind, u32 c, u32 old)
{
    if (s.at == NONE) return s;
    if (s.n == 4) { s.at = NONE; return s; }
    s.ops[s.n++] = { kind, c, old };
    return s;
}

static u32 field(const Src& s, u32 word)
{
    u32 v = word >> s.sh;
    if (s.bits == 32) return v;
    v &= (1u << s.bits) - 1;
    return s.sgn && v >> (s.bits - 1) ? v | ~0u << s.bits : v;
}

static u8 gArgKind[16];                         // the arguments that are narrower than a word, numbered as in gKind

static bool fits(u32 v, u8 kind)
{
    switch (kind) {
    case 1: return v <= 1;
    case 2: return v <= 0xFF;
    case 3: return s32(v) == s8(v);
    case 4: return v <= 0xFFFF;
    case 5: return s32(v) == s16(v);
    default: return true;
    }
}

static void want(const Src& s, u32 value, u64 key)
{
    if (s.at == NONE) return;
    u32 v = value;
    for (int i = s.n; i-- > 0;) {
        const Op& o = s.ops[i];
        switch (o.kind) {
        case ADD: v -= o.c; break;
        case AND: v = (v & o.c) | (o.old & ~o.c); break;
        case XOR: v ^= o.c; break;
        case SHL: v = v >> o.c | (o.old & ~(~0u >> o.c)); break;
        case SHR: case ASR: v = v << o.c | (o.old & ((1u << o.c) - 1)); break;
        default: v = o.c - v;
        }
    }
    u32 mask = s.bits == 32 ? ~0u : (1u << s.bits) - 1, word = (s.word & ~(mask << s.sh)) | (v & mask) << s.sh;
    u32 r = field(s, word);
    for (int i = 0; i < s.n; i++) r = forward(s.ops[i], r);
    if ((s.at & ~15u) == FROM_ARG && !fits(word, gArgKind[s.at & 15])) return;
    if (!word && (s.at & ~31u) == FROM_ARG && gObjects >> (s.at & 31) & 1) return;
    if ((s.at & ~15u) == FROM_ARG && gObjects >> (16 + (s.at & 15)) & 1) return;
    if (r == value && word != s.word) gWants.push_back({ key, s.at, word });
}

static Src loaded(u32 a, u32 bits, bool sgn)
{
    Src s;
    u32 at = a & ~3u;
    if (isStack(at)) {
        auto f = gStackSrc.find(at);
        return bits == 32 && f != gStackSrc.end() ? f->second : s;
    }
    if (!valid(at)) return s;
    if (isIo(at)) { if (at >= 0x04000280 && at < 0x040002C0) return s; u32 n = gIoReads[at]; s.word = ioRead(at); gIoReads[at] = n; }
    else {
        if (inImage(at) && !gWritable.count(at)) return s;
        Page& p = page(at);
        if (p.written[(at & 0xFFF) / 4]) {
            auto f = gStored.find(a);
            if (f == gStored.end() || f->second.size != bits) return s;
            u32 v = *(u32*)(p.data + (at & 0xFFF)) >> (a & 3) * 8;
            s = f->second.src;
            if (bits < 32 && !sgn) s = then(s, AND, (1u << bits) - 1, v);
            else if (bits < 32) s = then(then(s, SHL, 32 - bits, v), ASR, 32 - bits, v << (32 - bits));
            return s;
        }
        memcpy(&s.word, p.data + (at & 0xFFF), 4);
    }
    s.at = alike(at); s.sh = u8((a & 3) * 8); s.bits = u8(bits); s.sgn = sgn;
    if (bits == 32) s.sh = 0;
    if (gRepairing) gLoads.push_back(s);
    return s;
}

static void stored(u32 a, u32 bits, const Src& s)
{
    for (u32 i = a & ~3u; i < (a & ~3u) + 4; i++) if (i == a || bits == 32 || (i ^ a) < bits / 8) gStored.erase(i);
    gStored[a] = { s, bits };
}

// Follow what an instruction did to the registers, and note what its comparison would need to go another way.
static void track(u32 op, u32 pc, const u32* before, size_t calls)
{
    u32 k = op >> 25 & 7, rn = op >> 16 & 15, rd = op >> 12 & 15, rm = op & 15;
    bool in = pc >= gLo && pc < gHi;
    const Src none{};
    if (gStatus) return;
    if (gCalls.size() != calls) {
        for (int i : { 1, 2, 3, 12 }) gSrc[i] = none;
        gSrc[0] = none;
        if (!gReturnsThis.count(gCalls.back().target & ~1u)) { gSrc[0].at = FROM_CALL | u32(calls) * 2; gSrc[0].word = C.r[0]; }
        return;
    }
    if (k == 5 || (k == 0 && (op & 0x0FFFFFD0) == 0x012FFF10)) return;
    if (k == 0 && (op & 0x90) == 0x90) {
        if (!(op & 0x60)) { if (op & 1 << 24) gSrc[rd] = none; else gSrc[rn] = gSrc[rd] = none; return; }
        u32 off = op & 1 << 22 ? (op >> 4 & 0xF0) | (op & 15) : before[rm], base = before[rn];
        u32 a = op & 1 << 24 ? (op & 1 << 23 ? base + off : base - off) : base, sh = op >> 5 & 3;
        if (!(op & 1 << 24) || op & 1 << 21) gSrc[rn] = none;
        if (op & 1 << 20) gSrc[rd] = loaded(a, sh == 2 ? 8 : 16, sh != 1);
        else if (sh == 1 && !isStack(a)) stored(a, 16, gSrc[rd]);
        else if (sh == 2) { gSrc[rd] = loaded(a, 32, false); gSrc[(rd + 1) & 15] = loaded(a + 4, 32, false); }
        else if (sh == 3 && isStack(a)) { gStackSrc[a & ~3u] = gSrc[rd]; gStackSrc[(a & ~3u) + 4] = gSrc[(rd + 1) & 15]; }
        else if (isStack(a)) gStackSrc.erase(a & ~3u);
        return;
    }
    if (k == 0 && (op & 0x01900000) == 0x01000000) { gSrc[rd] = none; if ((op & 0x90) == 0x80) gSrc[rn] = none; return; }
    if (k == 1 && (op & 0x01B00000) == 0x01200000) return;
    if (k <= 1) {
        u32 b, o = op >> 21 & 15, a = rn == 15 ? pc + 8 : before[rn];
        Src x = rn == 15 ? none : gSrc[rn], y;
        if (k == 1) b = ror(op & 0xFF, (op >> 8 & 15) * 2);
        else {
            bool co = false;
            u32 v = rm == 15 ? pc + 8 : before[rm], type = op >> 5 & 3, n = op >> 7 & 31;
            if (op & 0x10) b = shift(type, v, before[op >> 8 & 15] & 0xFF, false, co);
            else {
                b = shift(type, v, n, true, co);
                if (rm != 15) y = gSrc[rm];
                if (n && type < 3) y = then(y, SHL + type, n, v);
                else if (n || type) y = none;
            }
        }
        Src r;
        switch (o) {
        case 0: case 8: r = x.at != NONE ? then(x, AND, b, a) : then(y, AND, a, b); break;
        case 14: r = x.at != NONE ? then(x, AND, ~b, a) : none; break;
        case 1: case 9: r = x.at != NONE ? then(x, XOR, b, a) : then(y, XOR, a, b); break;
        case 4: case 11: r = x.at != NONE ? then(x, ADD, b, a) : then(y, ADD, a, b); break;
        case 2: case 10: r = x.at != NONE ? then(x, ADD, 0 - b, a) : then(y, RSB, a, b); break;
        case 3: r = x.at != NONE ? then(x, RSB, b, a) : then(y, ADD, 0 - a, b); break;
        case 13: r = y; break;
        case 15: r = then(y, XOR, ~0u, b); break;
        }
        if (o == 10 && k == 1) gCompared = b;
        if (op >> 20 & 1) gFlagsAt = pc;
        if (op >> 20 & 1 && in) {
            u64 key = u64(pc) << 8;
            if (gRepairing && o == 10 && k == 1 && b < 0x10000) want(r, mix(gSalt, 0x9E57) % (b + 1) - b, key | 0x10);    // a value up to the limit
            if (r.at != NONE) {
                want(r, 0, key);
                want(r, 1, key | 1);
                want(r, ~0u, key | 2);
                if (o == 0 || o == 8) {
                    u32 m = x.at != NONE ? b : a;
                    want(r, m, key | 3);
                    want(r, m & (0 - m), key | 4);
                }
            }
            if (o == 10 && x.at != NONE && y.at != NONE) {     // the other side of a comparison of two values
                want(y, a, key | 5);
                want(y, a + 1, key | 6);
                want(y, a - 1, key | 7);
            }
        }
        if (rd == 15 && (o < 8 || o > 11)) {
            if (in && k == 0 && o == 4 && rn == 15 && rm != 15)         // a switch
                for (u32 i = 0; i <= gCompared && i < 0x80; i++) want(gSrc[rm], i, u64(pc) << 8 | 0x80 | i);
            return;
        }
        if (o < 8 || o > 11) gSrc[rd] = r;
        return;
    }
    if (k == 2 || k == 3) {
        bool co = false;
        u32 off = k == 2 ? op & 0xFFF : shift(op >> 5 & 3, before[rm], op >> 7 & 31, true, co), base = rn == 15 ? pc + 8 : before[rn];
        u32 a = op & 1 << 24 ? (op & 1 << 23 ? base + off : base - off) : base;
        if (!(op & 1 << 24) || op & 1 << 21) gSrc[rn] = none;
        if (op & 1 << 20) { if (rd != 15) gSrc[rd] = loaded(a, op & 1 << 22 ? 8 : 32, false); }
        else if (isStack(a)) { if (op & 1 << 22) gStackSrc.erase(a & ~3u); else gStackSrc[a & ~3u] = gSrc[rd]; }
        else stored(a, op & 1 << 22 ? 8 : 32, gSrc[rd]);
        return;
    }
    if (k == 4) {
        u32 list = op & 0xFFFF, count = __builtin_popcount(list), base = before[rn];
        bool up = op >> 23 & 1, pre = op >> 24 & 1;
        u32 a = up ? base + (pre ? 4 : 0) : base - count * 4 + (pre ? 0 : 4);
        if (op & 1 << 21) gSrc[rn] = none;
        for (int i = 0; i < 16; i++) if (list >> i & 1) {
            if (op & 1 << 20) { if (i != 15) gSrc[i] = loaded(a, 32, false); }
            else if (isStack(a)) gStackSrc[a & ~3u] = gSrc[i];
            else stored(a, 32, gSrc[i]);
            a += 4;
        }
        return;
    }
    if (k == 7 && rd != 15) gSrc[rd] = none;
}

// Whether the code that a comparison decides about has gone both ways already.
static bool settled(u32 pc)
{
    bool any = false;
    for (u32 a = pc; a < gHi && a < pc + 64; a += 4) {
        u32 op = 0;
        if (!gImage[a >> 12]) return true;
        memcpy(&op, gImage[a >> 12] + (a & 0xFFF), 4);
        u32 k = op >> 25 & 7;
        if (a != pc && k <= 1 && op >> 20 & 1 && op >> 28 == 14 && !(k == 0 && (op & 0x90) == 0x90)) break;     // other flags
        if (op >> 28 < 14) { any = true; if (gFeat[(a - gLo) / 4] != 3) return false; }
        else if (k == 5) break;
    }
    return any;
}

static void reset()
{
    for (u32 n : gTouched) { free(gPage[n].data); free(gPage[n].written); gPage[n] = {}; }
    gTouched.clear(); gCalls.clear(); gIo.clear(); gWrites.clear(); gPassed.clear(); gQuietWrites.clear(); gOnStack.clear(); gBehind.clear();
    gQuiet = false; gQuietEnd = 0; gIoReads.clear();
    if (gLearning) gSetUps.clear();
    memset(gStackSet + (gStackLow - STACK), 0, STACK + STACK_SIZE - gStackLow);
    memset((u8*)gStackFrom + (gStackLow - STACK), 0xFF, STACK + STACK_SIZE - gStackLow);
    gStackLow = STACK + STACK_SIZE;
    gUnset = false; gOdd = false; gBools.clear();
    gStatus = 0; gFixAt = NONE;
    gDivNum = gDivDen = gSqrtIn = 0; gDivCnt = gSqrtCnt = 0;
}

// The registers whose value an instruction works with or stores, by bit. Copies and saved registers don't count.
static u32 worksWith(u32 op)
{
    u32 k = op >> 25 & 7, rn = 1u << (op >> 16 & 15), rd = 1u << (op >> 12 & 15), rs = 1u << (op >> 8 & 15), rm = 1u << (op & 15);
    bool load = op >> 20 & 1;
    if (op >> 28 == 15) return 0;
    if (k == 0 && (op & 0x90) == 0x90) {
        if (!(op >> 5 & 3)) return (op >> 24 & 1) ? 0 : rm | rs | (op >> 21 & 1 ? (op >> 23 & 1 ? rn | rd : rd) : 0);
        return rn | (op >> 22 & 1 ? 0 : rm) | (load || (op >> 6 & 1 && !load) ? 0 : rd);
    }
    if (k == 0 && (op & 0x0FFFFFD0) == 0x012FFF10) return rm;
    if (k <= 1) {
        u32 what = op >> 21 & 15;
        if ((what & 12) == 8 && !load) return 0;                        // msr, mrs, clz...
        if (what == 13 && k == 0 && !(op & 0xFF0)) return 0;            // a copy
        return (what == 13 || what == 15 ? 0 : rn) | (k ? 0 : rm | (op >> 4 & 1 ? rs : 0));
    }
    if (k == 2 || k == 3) return rn | (k == 3 ? rm : 0) | (load ? 0 : rd);
    if (k == 4) return rn | (load || rn == 1u << 13 ? 0 : op & 0xFFFF);
    return 0;
}

static u32 once(u32 entry, const u32* args, u32 count, u32 budget)
{
    reset();
    memset(&C, 0, sizeof C);
    for (auto& f : C.from) f = NONE;
    for (int i = 4; i < 13; i++) { C.r[i] = 0x5AFE0000 + i; C.from[i] = JUNK; }
    C.r[13] = SP0; C.r[14] = STOP;
    for (u32 i = 0; i < count; i++) {
        auto f = gFix.find(FROM_ARG | i);
        u32 v = f != gFix.end() ? f->second : args[i];
        if (i < 4) { C.r[i] = v; C.from[i] = FROM_ARG | i; }
        else { write(SP0 + (i - 4) * 4, 4, v, -1, -1, FROM_ARG | i); }
    }
    for (u32 i = count; i < 4; i++) { C.r[i] = mix(i, 0xBAD0BAD0) | 1; C.from[i] = JUNK; }
    if (gTrack) {
        gStackSrc.clear(); gStored.clear();
        gWants.clear();
        for (u32 i = 0; i < 16; i++) {
            gSrc[i] = Src();
            if (i < count && i < 8) {
                Src s;
                s.at = FROM_ARG | i;
                if (i < 4) { s.word = C.r[i]; gSrc[i] = s; }
                else { s.word = read(SP0 + (i - 4) * 4, 4); gStackSrc[SP0 + (i - 4) * 4] = s; }
            }
        }
    }
    C.t = entry & 1;
    C.r[15] = entry & ~1u;
    gEnded = false;
    while (C.r[15] != STOP) {
        if (!budget--) { stop(BUDGET, C.r[15]); break; }
        u32 pc = C.r[15], sp = C.r[13];
        while (!gBools.empty() && pc == gBools.back().lr && sp == gBools.back().sp) {
            gOdd |= u8(C.r[0]) > 1;
            gBools.pop_back();
        }
        if (gQuietEnd && pc == gQuietEnd) gQuiet = false, gQuietEnd = 0;
        if (!gGuards.empty() && pc >= gLo && pc < gHi) {
            gQuiet = false;
            for (auto& g : gGuards) gQuiet |= pc >= g.lo && pc < g.hi;
        }
        if (gCover && pc >= gLo && pc < gHi) {
            gCover[(pc - gLo) / 2] = 1;
            if (!C.t && (pc - gLo) / 4 < gFeat.size()) {
                u32 cc = read(pc, 4) >> 28;
                u8& f = gFeat[(pc - gLo) / 4], bit = cc >= 14 || cond(cc) ? 1 : 2;
                if (!(f & bit)) { f |= bit; gNew++; }
            }
        }
        if (C.t) thumb(read(pc, 2));
        else {
            u32 op = read(pc, 4);
            if (gLearning && !gUnset && pc >= gLo && pc < gHi && (op >> 28 == 14 || cond(op >> 28)))
                for (u32 used = worksWith(op) & 0x1FFF; used; used &= used - 1) gUnset |= C.from[__builtin_ctz(used)] == JUNK;
            if (gTrack && !gStatus && op >> 28 != 15 && (op >> 28 == 14 || cond(op >> 28))) {
                u32 before[16];
                memcpy(before, C.r, sizeof before);
                before[15] = pc + 8;
                size_t calls = gCalls.size();
                arm(op);
                track(op, pc, before, calls);
            } else
                arm(op);
        }
        if (gStatus) break;
        if (C.r[13] > sp && isStack(sp) && isStack(C.r[13])) {           // what is below the stack pointer is gone
            if (sp < gStackLow) gStackLow = sp & ~3u;
            memset(gStackSet + (sp - STACK), 0, C.r[13] - sp);
            while (!gPassed.empty() && gPassed.back().at < C.r[13]) gPassed.pop_back();
        }
    }
    if (!gStatus) {
        for (int i = 4; i < 12; i++) if (!gEnded && C.r[i] != 0x5AFE0000u + i) stop(BAD_CALL, i);
        if (!gEnded && C.r[13] != SP0) stop(BAD_CALL, 13);
    }
    gUnsetResult = C.from[0] == JUNK;
    for (auto* list : { &gWrites, &gQuietWrites })
        for (auto& w : *list) memcpy(&w.value, page(w.addr).data + (w.addr & 0xFFF), 4);
    return gStatus;
}

extern "C" {

__declspec(dllexport) void clearImage()
{
    reset();
    for (u32 i = 0; i < 1 << 20; i++) if (gImage[i]) { free(gImage[i]); gImage[i] = nullptr; }
}

__declspec(dllexport) void load(u32 addr, const u8* data, u32 size)
{
    reset();
    for (u32 i = 0; i < size; i++) {
        u32 a = addr + i, n = a >> 12;
        if (!gImage[n]) gImage[n] = (u8*)calloc(PAGE + PAGE / 32, 1);
        gImage[n][a & 0xFFF] = data[i];
        gImage[n][PAGE + (a & 0xFFF) / 32] |= 1u << ((a & 0xFFF) / 4 & 7);
    }
}

__declspec(dllexport) void returnsThis(const u32* addrs, u32 count)
{
    gReturnsThis = std::unordered_set<u32>(addrs, addrs + count);
}

__declspec(dllexport) void alwaysRun(u32 start, u32 end) { if (start) gOpen.push_back({ start, end }); else gOpen.clear(); }
__declspec(dllexport) void functionStarts(const u32* addrs, u32 count) { gStarts = std::unordered_set<u32>(addrs, addrs + count); }
__declspec(dllexport) void resultKind(u32 addr, u32 kind) { if (addr) gKind[addr] = u8(kind); else { gKind.clear(); gStubKind = u8(kind); } }
__declspec(dllexport) void outputBytes(u32 addr, u32 argument, u32 from, u32 to)
{
    if (!addr) gOutputs.clear();
    else gOutputs[addr].from[argument] = u8(from), gOutputs[addr].to[argument] = u8(to);
}
__declspec(dllexport) void argumentWords(u32 addr, u32 count) { if (addr) gWords[addr] = u8(count); else gWords.clear(); }
__declspec(dllexport) u32 sawUnset() { return gUnset; }
__declspec(dllexport) u32 peek(u32 a) { u32 v; memcpy(&v, page(a).data + (a & 0xFFC), 4); return v; }     // after a run
__declspec(dllexport) u32 sawUnsetResult() { return gUnsetResult; }
__declspec(dllexport) u32 sawOdd() { return gOdd; }
__declspec(dllexport) void stubKind(u32 kind) { gStubKind = u8(kind); gStubCalled = false; }
__declspec(dllexport) u32 stubCalled() { return gStubCalled; }

struct Result { u32 status, badAddr, badPc, r0, r1, calls, io, writes; };

// Run a function. learn: this is the game's version, the world may be corrected. lo, hi: the game's function;
// selfLo, selfHi: where our own code is (never a logged call).
__declspec(dllexport) void run(u32 entry, const u32* args, u32 count, u32 seed, u32 mock, u32 learn, u32 lo, u32 hi,
                               u32 selfLo, u32 selfHi, u32 budget, u8* cover, Result* out)
{
    gSeed = seed; gMock = mock; gLearning = learn;
    gArgs = 0;
    for (u32 i = 0; i < count && gArgs < 8; i++) if (args[i] >= HEAP && args[i] < HEAP + HEAP_SIZE && !(args[i] & 15)) gArg[gArgs++] = args[i];
    gLo = lo; gHi = hi; gSelfLo = selfLo; gSelfHi = selfHi;
    gCover = nullptr;
    if (learn) {
        if (learn == 1) gFix.clear();                   // 2: the same world as before, with what repair() changed
        for (int tries = 0; tries < 200; tries++) {
            if (!once(entry, args, count, budget) || gFixAt == NONE) break;
            auto f = gFix.find(gFixAt);
            if (f != gFix.end() && f->second == gFixValue) break;
            gFix[gFixAt] = gFixValue;
        }
        if ((!gStatus || gStatus == BUDGET) && cover) { gCover = cover; once(entry, args, count, budget); }
    } else
        once(entry, args, count, budget);
    *out = { gStatus, gBadAddr, gBadPc, C.r[0], C.r[1], u32(gCalls.size()), u32(gIo.size()), u32(gWrites.size()) };
}

// Before the first run of a function whose runs should add up.
__declspec(dllexport) void function(u32 lo, u32 hi) { gFeat.assign((hi - lo) / 4 + 1, 0); }
__declspec(dllexport) void divisions(u32 a, u32 b) { gDivisions[0] = a; gDivisions[1] = b; }
__declspec(dllexport) void variables(u32 on) { gVariables = on; }
__declspec(dllexport) void writable(const u32* addrs, u32 count) { gWritable = std::unordered_set<u32>(addrs, addrs + count); }

typedef std::unordered_map<u32, u32> Fix;
static std::vector<std::pair<Fix, u32>> gQueue;         // worlds to try; how many steps from the first one, all without an end
#define FROM_FINISHED 100                               // instead: made from one that came to an end
#define MAX_UNFINISHED 4
static std::vector<std::pair<Fix, u32>> gFirst;
static std::unordered_map<u64, u8> gTries;

// Runs the version with checks built in. When one of them stops it, the value that it looked at gets changed to a possible one.
// 0: that can't be done, 1: something changed, 2: no check stopped it.
__declspec(dllexport) u32 repair(u32 entry, const u32* args, u32 count, u32 seed, u32 mock, u32 selfLo, u32 selfHi, u32 budget, u32 salt)
{
    u32 lo = gLo, hi = gHi, objects = gObjects;
    gSeed = seed; gMock = mock; gLearning = false;
    gLo = gSelfLo = selfLo; gHi = gSelfHi = selfHi;
    gObjects = 0; gCover = nullptr;
    gSalt = salt; gFlagsAt = NONE;
    gLoads.clear();
    gTrack = gRepairing = true;
    once(entry, args, count, budget);
    gTrack = gRepairing = false;
    gLo = lo; gHi = hi; gObjects = objects;
    if (gStatus != BAD_INSTRUCTION || (gBadAddr & 0xFFF000F0) != 0xE7F000F0) return 2;
    const Want* best = nullptr;
    for (auto& w : gWants)
        if (u32(w.key >> 8) == gFlagsAt && (!best || w.key & 0x10 || (!(best->key & 0x10) && mix(salt, u32(w.key)) % 2))) best = &w;
    if ((!best || (salt > 9 && salt % 3 == 0)) && !gLoads.empty()) {
        // Made from several values: one of the last that were read becomes a small one.
        const Src& s = gLoads[gLoads.size() - 1 - mix(salt, 7) % std::min<size_t>(gLoads.size(), 4)];
        u32 mask = s.bits == 32 ? ~0u : (1u << s.bits) - 1;
        gFix[s.at] = (s.word & ~(mask << s.sh)) | mix(salt, 11) % 3 << s.sh;
        return 1;
    }
    if (!best) return 0;
    gFix[best->at] = best->word;
    return 1;
}
static size_t gHead;
static bool gWide;
__declspec(dllexport) void stride(u32 n, u32 wide) { gStride = n; gWide = wide; }
__declspec(dllexport) void argumentKind(u32 i, u32 kind) { gArgKind[i & 15] = u8(kind); }
__declspec(dllexport) void steerBegin(u32 first, u32 objects)
{
    gObjects = objects;
    if (first) gTries.clear();
    gQueue.clear(); gFirst.clear(); gHead = 0;
    gQueue.push_back({ Fix(), 0 });
}

// Look for a world in which the game's version does something new. Returns 0 when there is none left, else the world stays
// for a run of ours, as after a run that learned.
__declspec(dllexport) u32 steer(u32 entry, const u32* args, u32 count, u32 seed, u32 mock, u32 lo, u32 hi, u32 selfLo, u32 selfHi,
                                u32 budget, u8* cover, u32* runs, Result* out)
{
    gSeed = seed; gMock = mock; gLearning = true;
    gArgs = 0;
    for (u32 i = 0; i < count && gArgs < 8; i++) if (args[i] >= HEAP && args[i] < HEAP + HEAP_SIZE && !(args[i] & 15)) gArg[gArgs++] = args[i];
    gLo = lo; gHi = hi; gSelfLo = selfLo; gSelfHi = selfHi;
    // With lists of equal items every branch may matter for what comes after the list: the changes are combined, the fewest first.
    bool wide = gWide;
    while ((gHead < gQueue.size() || !gFirst.empty()) && *runs) {
        --*runs;
        u32 steps;
        if (wide && gFirst.empty()) {
            gFix = std::move(gQueue[gHead].first);
            steps = gQueue[gHead++].second;
        } else {
            auto& from = wide ? gFirst : gQueue;
            gFix = std::move(from.back().first);
            steps = from.back().second;
            from.pop_back();
        }
        gCover = nullptr; gTrack = false;
        for (int tries = 0; tries < 60; tries++) {
            if (!once(entry, args, count, budget) || gFixAt == NONE) break;
            auto f = gFix.find(gFixAt);
            if (f != gFix.end() && f->second == gFixValue) break;
            gFix[gFixAt] = gFixValue;
        }
        if (gStatus && steps >= MAX_UNFINISHED && !wide) continue;
        gNew = 0;
        gCover = gStatus ? nullptr : cover;
        gTrack = true;
        once(entry, args, count, budget);
        gTrack = false;
        gCover = nullptr;
        if (wide) {
            std::unordered_set<u64> used;
            for (size_t i = gWants.size(); i-- > 0 && steps < 8 && gQueue.size() < 60000;) {
                u64 key = gWants[i].key;
                if (!used.insert(key).second) continue;
                // What leads to code that never ran comes before the rest.
                bool first = (key & 0x80 || !settled(u32(key >> 8))) && gTries[key] < 40;
                if (first) gTries[key]++;
                auto& to = first ? gFirst : gQueue;
                to.push_back({ gFix, steps + 1 });
                to.back().first[gWants[i].at] = gWants[i].word;
            }
            gWants.clear();
        }
        if (!gNew && steps && !gStatus) continue;
        for (size_t i = gWants.size(); i-- > 0;) {
            const Want& w = gWants[i];
            if (gQueue.size() > 3000 || gTries[w.key] >= 5 || (!(w.key & 0x80) && settled(u32(w.key >> 8)))) continue;
            gTries[w.key]++;
            gQueue.push_back({ gFix, gStatus ? steps + 1 : FROM_FINISHED });
            gQueue.back().first[w.at] = w.word;
        }
        if (gStatus || !gNew) continue;
        *out = { gStatus, gBadAddr, gBadPc, C.r[0], C.r[1], u32(gCalls.size()), u32(gIo.size()), u32(gWrites.size()) };
        return 1;
    }
    return 0;
}

__declspec(dllexport) const Call* calls() { return gCalls.data(); }
__declspec(dllexport) const Io* ios() { return gIo.data(); }
__declspec(dllexport) const OnStack* onStack() { return gOnStack.data(); }
__declspec(dllexport) const Behind* behindArguments() { return gBehind.data(); }
__declspec(dllexport) const Write* writes() { return gWrites.data(); }
__declspec(dllexport) const Write* quietWrites() { return gQuietWrites.data(); }
__declspec(dllexport) u32 quietCount() { return u32(gQuietWrites.size()); }
__declspec(dllexport) void endsAt(u32 addr) { gEnd = addr; }
__declspec(dllexport) void skip(u32 addr) { gSkipped = addr; }
__declspec(dllexport) void guarded(u32 lo, u32 hi, u32 word) { if (lo) gGuards.push_back({ lo, hi, word & ~3u }); else gGuards.clear(); }
}
