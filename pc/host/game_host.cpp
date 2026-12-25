#include "game_host.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <unordered_map>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>
#endif

#include <zlib.h>

#include "NDS.h"

using namespace melonDS;

#define SYSV __attribute__((sysv_abi))

// ---------------------------------------------------------------- the switch between the console's side and the game's
// The console's side keeps on its stack what a function has to keep, and in Windows the bounds of the stack that it knows.
// PC_call and PC_giveBack of pc/game/Context.S are the other half: the game comes back to nsmb_leave.
#ifdef _WIN32
asm(R"(
    .text
    .globl nsmb_enter
nsmb_enter:                         # (where to keep the console's stack, where the game's is, the bounds of the game's stacks)
    pushq %rbx
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    pushq %gs:0x08
    pushq %gs:0x10
    subq $168, %rsp
    movups %xmm6, 0(%rsp)
    movups %xmm7, 16(%rsp)
    movups %xmm8, 32(%rsp)
    movups %xmm9, 48(%rsp)
    movups %xmm10, 64(%rsp)
    movups %xmm11, 80(%rsp)
    movups %xmm12, 96(%rsp)
    movups %xmm13, 112(%rsp)
    movups %xmm14, 128(%rsp)
    movups %xmm15, 144(%rsp)
    movq %rsp, (%rcx)
    movq (%rdx), %rsp
    movq %r8, %gs:0x10
    movq %r9, %gs:0x08
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    ret

    .globl nsmb_leave
nsmb_leave:
    movups 0(%rsp), %xmm6
    movups 16(%rsp), %xmm7
    movups 32(%rsp), %xmm8
    movups 48(%rsp), %xmm9
    movups 64(%rsp), %xmm10
    movups 80(%rsp), %xmm11
    movups 96(%rsp), %xmm12
    movups 112(%rsp), %xmm13
    movups 128(%rsp), %xmm14
    movups 144(%rsp), %xmm15
    addq $168, %rsp
    popq %gs:0x10
    popq %gs:0x08
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rsi
    popq %rdi
    popq %rbp
    popq %rbx
    ret
)");
#else
asm(R"(
    .text
    .globl nsmb_enter
nsmb_enter:                         # (where to keep the console's stack, where the game's is)
    pushq %rbx
    pushq %rbp
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    subq $8, %rsp                   # (what is called from the game wants the stack at a multiple of 16)
    movq %rsp, (%rdi)
    movq (%rsi), %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    ret

    .globl nsmb_leave
nsmb_leave:
    addq $8, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    ret
)");
#endif
extern "C" void nsmb_enter(uint64_t* consoleStack, const uint64_t* gameStack, uint64_t limit, uint64_t base);
extern "C" void nsmb_leave();

namespace
{
// ---------------------------------------------------------------- memory

constexpr u32 kItcm = 0x01FF0000, kMain = 0x02000000, kMainSize = 0x400000, kDtcm = 0x027E0000, kShared = 0x027F0000;
constexpr u32 kHardware = 0x04000000, kHardwareEnd = 0x0A000000;
constexpr u32 kArena = 0x021901E0;              // the game's own memory starts here; below it the program's variables
constexpr u32 kStacks = 0x0C000000, kStackSize = 0x40000, kStackCount = 32, kScratch = 0x80000;
constexpr u32 kWatch = kStacks + kStackSize * kStackCount + kScratch, kWatchSize = 0x2000;      // the variables of pc/game (tools/pc/build.py: WATCH_SIZE)
constexpr u32 kCode = 0x10000000, kCodeSize = 0x800000;
constexpr u32 kBios = 0xFFFF0000;               // the Nintendo logo is read there

struct Shared                   // PCShared of decomp/include/PC/Port.hpp
{
    u32 irq, spin, frame, turnOver;
    u32 values[60];
    game::SpriteOwner sprites[2][128];
};

struct Module
{
    u32 textStart, textEnd, dataStart, dataEnd, bssStart, bssEnd, initStart, initEnd;
};

struct Overlay
{
    u32 id, ram, size, bss, initStart, initEnd, file, flags, romOffset, romSize;
};

struct SymbolEntry
{
    u32 address, size;
    std::string name;
};

bool reserved = false;
std::vector<u8> image;                          // the variables' first values, from kMain on
std::vector<Overlay> overlays;
std::vector<SymbolEntry> symbols;               // by address
std::unordered_map<std::string, u32> symbolAddress;
u32 entry = 0;
Shared* shared = nullptr;
u32 values[60];                                 // what SetValue was given; the game's memory can be cleared or loaded
const Module* modules = nullptr;
u32 moduleCount = 0;

NDS* console = nullptr;
u64* gameStack = nullptr;                       // PC_gameStack, PC_hostStack, PC_callStack of the game
u64* consoleStack = nullptr;
u64* callStack = nullptr;
u32 hostTable = 0;
u32 constants = 0, constantsEnd = 0;     // the program's, in the game's memory
u32 programSum = 0;                             // of the game's program: a save state is only for the same one
u32 (*eventHandler)(u32, u32, u32, u32) = nullptr;
bool given[60];                                 // which values SetValue was given
#ifdef _WIN32
DWORD gameThread = 0;                           // the thread that runs the game's turn now
#endif
long (*fatal)(void*) = nullptr;
bool started = false, resetWanted = false;
u32 resetParameter = 0;
std::string stopped;
game::Counters counters{};

// ---------------------------------------------------------------- the game's turn

constexpr u32 kCpuBlocked = CPUStop_DMA9 | CPUStop_GXStall;

bool Blocked() { return console->ARM9.Halted || (console->CPUStop & kCpuBlocked); }

void RunGame(ARMv5* cpu)
{
    NDS& nds = cpu->NDS;
    if (!started)
    {
        nds.ARM9Timestamp = nds.ARM9Target;
        return;
    }
    if (cpu->Halted == 1 && !nds.HaltInterrupted(0))
    {
        nds.ARM9Timestamp = nds.ARM9Target;
        return;
    }
    cpu->Halted = 0;
#ifdef _WIN32
    gameThread = GetCurrentThreadId();
#else
    // The signals of this thread have a stack of their own: the game's may be at its end.
    thread_local std::vector<u8> signalStack;
    if (signalStack.empty())
    {
        signalStack.resize(256 << 10);
        stack_t own{};
        own.ss_sp = signalStack.data();
        own.ss_size = signalStack.size();
        sigaltstack(&own, nullptr);
        // The game's code keeps the stack's bounds where Windows has them, at gs. Nothing else uses that here.
        static thread_local u64 bounds[4];
        syscall(SYS_arch_prctl, 0x1001 /* ARCH_SET_GS */, bounds);
    }
#endif
    while (started && nds.ARM9Timestamp < nds.ARM9Target)
    {
        counters.switches++;
        shared->irq = cpu->IRQ != 0;
        shared->turnOver = 0;
        nsmb_enter(consoleStack, gameStack, kStacks, kStacks + kStackSize * kStackCount);
        if (Blocked()) break;
    }
#ifdef _WIN32
    gameThread = 0;
#endif
    if (cpu->Halted == 1) nds.ARM9Timestamp = std::max(nds.ARM9Timestamp, nds.ARM9Target);
    if (cpu->Halted == 2) cpu->Halted = 0;
    if (!started) nds.ARM9Timestamp = nds.ARM9Target;
}

// After everything that takes time or changes the hardware. True when it is the console's turn: the game gives it back as
// soon as the function that was called returns.
inline bool Spend(u32 cycles)
{
    console->ARM9Timestamp += cycles;
    shared->irq = console->ARM9.IRQ != 0;
    if (console->ARM9Timestamp < console->ARM9Target && !Blocked()) return false;
    shared->turnOver = 1;
    return true;
}

constexpr u32 kAccess = 8;              // cycles of the ARM9 for one access

SYSV u32 Read8(u32 address) { counters.reads++; u32 v = console->ARM9Read8(address); Spend(kAccess); return v; }
SYSV u32 Read16(u32 address) { counters.reads++; u32 v = console->ARM9Read16(address & ~1); Spend(kAccess); return v; }
SYSV u32 Read32(u32 address) { counters.reads++; u32 v = console->ARM9Read32(address & ~3); Spend(kAccess); return v; }
SYSV void Write8(u32 address, u32 value) { counters.writes++; console->ARM9Write8(address, value); Spend(kAccess); }
SYSV void Write16(u32 address, u32 value) { counters.writes++; console->ARM9Write16(address & ~1, value); Spend(kAccess); }
SYSV void Write32(u32 address, u32 value) { counters.writes++; console->ARM9Write32(address & ~3, value); Spend(kAccess); }

bool IsHardware(u32 address) { return address - kHardware < kHardwareEnd - kHardware; }

SYSV u32 Copy(u32 from, u32 to, u32 size, u32 unit)
{
    counters.copies++;
    const bool in = IsHardware(from), out = IsHardware(to);
    u32 i = 0;
    while (i < size)
    {
        u32 value;
        if (unit == 4)
        {
            value = in ? console->ARM9Read32(from + i) : *(u32*)(uintptr_t)(from + i);
            if (out) console->ARM9Write32(to + i, value);
            else *(u32*)(uintptr_t)(to + i) = value;
        }
        else
        {
            value = in ? console->ARM9Read16(from + i) : *(u16*)(uintptr_t)(from + i);
            if (out) console->ARM9Write16(to + i, value);
            else *(u16*)(uintptr_t)(to + i) = value;
        }
        i += unit;
        if (Blocked()) break;
    }
    Spend(i / 4);
    return i;
}

SYSV u32 Fill(u32 value, u32 to, u32 size, u32 unit)
{
    counters.copies++;
    u32 i = 0;
    while (i < size)
    {
        if (unit == 4) console->ARM9Write32(to + i, value);
        else console->ARM9Write16(to + i, value);
        i += unit;
        if (Blocked()) break;
    }
    Spend(i / 4);
    return i;
}

SYSV u32 Send(u32 from, u32 to, u32 size)
{
    counters.copies++;
    u32 i = 0;
    while (i < size)
    {
        const u32 value = *(u32*)(uintptr_t)(from + i);
        i += 4;
        if (!IsHardware(to)) *(u32*)(uintptr_t)to = value;
        else
        {
            console->ARM9Write32(to, value);
            if (Spend(2)) break;
        }
    }
    return i;
}

SYSV void Halt()
{
    console->ARM9.Halted = 1;
    shared->turnOver = 1;
}

SYSV void Wait(u32 cycles) { Spend(cycles); }

SYSV void ResetModule(u32 id)
{
    const Module& m = modules[id];
    if (m.dataEnd > m.dataStart) memcpy((void*)(uintptr_t)m.dataStart, &image[m.dataStart - kMain], m.dataEnd - m.dataStart);
    if (m.bssEnd > m.bssStart) memset((void*)(uintptr_t)m.bssStart, 0, m.bssEnd - m.bssStart);
}

SYSV u32 OverlayInfo(u32 id, void* info)
{
    if (id >= overlays.size()) return 0;
    const Overlay& o = overlays[id];
    u32* out = (u32*)info;                      // FSOverlayInfo, but for its target
    memcpy(out, &o, 32);
    out[9] = o.romOffset;
    out[10] = o.romSize;
    return 1;
}

void End()
{
    started = false;            // the game gives the turn back and does not get another one
    shared->turnOver = 1;
}

SYSV void WantReset(u32 parameter)
{
    resetWanted = true;
    resetParameter = parameter;
    fprintf(stderr, "game: starts again, parameter %08X\n", parameter);
    End();
}

SYSV void StopGame(const char* why)
{
    stopped = why;
    fprintf(stderr, "game: stopped: %s\n%s", why, game::Stack(*callStack, 24).c_str());
    fflush(stderr);
    End();
}

SYSV void LogText(const char* text) { fprintf(stderr, "game: says: %s\n", text); }
SYSV u32 Event(u32 event, u32 a, u32 b, u32 c)
{
    return eventHandler ? eventHandler(event, a, b, c) : 0;
}

// ---------------------------------------------------------------- plain accesses to the hardware
// The volatile accesses and the SDK's copies come through the functions above. What else writes video memory or palettes
// faults here: the page gets what the hardware has, the instruction runs, and what it changed goes to the hardware.

struct Page
{
    u32 address;
    u8 before[4096];
};
Page pages[4];
int pageCount = 0;
std::map<u32, u64> faultPlaces;

bool IsVideo(u32 address) { return address >= 0x05000000 && address < 0x08000000; }

// A page of video memory with what the hardware has in it, or nothing that can be read or written.
void OpenPage(u32 address)
{
#ifdef _WIN32
    VirtualAlloc((void*)(uintptr_t)address, 4096, MEM_COMMIT, PAGE_READWRITE);
    DWORD old;
    VirtualProtect((void*)(uintptr_t)address, 4096, PAGE_READWRITE, &old);
#else
    mprotect((void*)(uintptr_t)address, 4096, PROT_READ | PROT_WRITE);
#endif
}

void ClosePage(u32 address)
{
#ifdef _WIN32
    DWORD old;
    VirtualProtect((void*)(uintptr_t)address, 4096, PAGE_NOACCESS, &old);
#else
    mprotect((void*)(uintptr_t)address, 4096, PROT_NONE);
#endif
}

// After the instruction: what it changed goes to the hardware.
bool Stepped()
{
    if (pageCount == 0) return false;
    for (int i = 0; i < pageCount; i++)
    {
        Page& p = pages[i];
        const u16* now = (const u16*)(uintptr_t)p.address;
        const u16* before = (const u16*)p.before;
        for (u32 n = 0; n < 2048; n++)
            if (now[n] != before[n]) console->ARM9Write16(p.address + n * 2, now[n]);
        ClosePage(p.address);
    }
    pageCount = 0;
    return true;
}

// An access that faulted. true: the instruction at pc can run, alone (Stepped follows).
bool Faulted(u64 pc, u64 sp, u64 address, bool write)
{
    if (!console || pc < kCode || pc >= kCode + kCodeSize) return false;
    if (address >= 0x100000000ull || !IsVideo((u32)address) || pageCount == 4)
    {
        fprintf(stderr, "game: %s of address %08llX at %s\n%s", write ? "write" : "read",
                (unsigned long long)address, game::Name((u32)pc).c_str(), game::Stack(sp, 24).c_str());
        fflush(stderr);
        return false;
    }
    counters.faults++;
    faultPlaces[(u32)pc]++;
    Page& p = pages[pageCount++];
    p.address = (u32)address & ~4095u;
    OpenPage(p.address);
    u32* words = (u32*)(uintptr_t)p.address;
    for (u32 n = 0; n < 1024; n++) words[n] = console->ARM9Read32(p.address + n * 4);
    memcpy(p.before, words, 4096);
    return true;
}

#ifdef _WIN32
// What ends the program. In the game's turn Windows does not find the program's own handler through the game's stack.
LONG Fatal(EXCEPTION_POINTERS* info)
{
    switch (info->ExceptionRecord->ExceptionCode)
    {
    case EXCEPTION_ACCESS_VIOLATION: case EXCEPTION_IN_PAGE_ERROR: case EXCEPTION_ILLEGAL_INSTRUCTION: case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_STACK_OVERFLOW: case EXCEPTION_INT_DIVIDE_BY_ZERO: case EXCEPTION_INT_OVERFLOW:
        if (fatal && gameThread && gameThread == GetCurrentThreadId()) return fatal(info);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI OnException(EXCEPTION_POINTERS* info)
{
    const EXCEPTION_RECORD& record = *info->ExceptionRecord;
    CONTEXT& context = *info->ContextRecord;
    if (record.ExceptionCode == EXCEPTION_SINGLE_STEP && Stepped())
    {
        context.EFlags &= ~0x100u;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (record.ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record.NumberParameters < 2
        || !Faulted(context.Rip, context.Rsp, record.ExceptionInformation[1], record.ExceptionInformation[0] != 0)) return Fatal(info);
    context.EFlags |= 0x100;
    return EXCEPTION_CONTINUE_EXECUTION;
}
#else
void OnSignal(int signal, siginfo_t* info, void* context)
{
    greg_t* const r = ((ucontext_t*)context)->uc_mcontext.gregs;
    if (signal == SIGTRAP && Stepped())
    {
        r[REG_EFL] &= ~0x100ll;
        return;
    }
    if (signal == SIGSEGV && Faulted(r[REG_RIP], r[REG_RSP], (u64)info->si_addr, r[REG_ERR] & 2))
    {
        r[REG_EFL] |= 0x100;
        return;
    }
    const game::Signal what{ signal, info, context };
    if (fatal) fatal((void*)&what);
    std::signal(signal, SIG_DFL);           // (it comes again, and ends the program)
    if (signal == SIGTRAP) raise(signal);
}
#endif

// ---------------------------------------------------------------- the ROM

u32 Get32(const u8* p) { u32 v; memcpy(&v, p, 4); return v; }

// Nintendo's compression of programs: from the end to the front.
std::vector<u8> Unpack(const u8* data, size_t size)
{
    std::vector<u8> out(data, data + size);
    if (size < 8) return out;
    const u32 bounds = Get32(data + size - 8), growth = Get32(data + size - 4);
    if (growth == 0) return out;
    out.resize(size + growth);
    size_t from = size - (bounds >> 24), to = size + growth, stop = size - (bounds & 0xFFFFFF);
    while (from > stop)
    {
        u32 bits = data[--from];
        for (int i = 0; i < 8 && from > stop; i++, bits <<= 1)
        {
            if (!(bits & 0x80))
            {
                out[--to] = data[--from];
                continue;
            }
            const u32 high = data[--from], low = data[--from];
            const size_t distance = ((high << 8 | low) & 0xFFF) + 3;
            for (u32 n = (high >> 4) + 3; n > 0; n--) { to--; out[to] = out[to + distance]; }
        }
    }
    return out;
}

struct Block { u32 ram; std::vector<u8> data; };

bool ReadRom(const u8* rom, size_t size, std::vector<Block>& blocks, std::string& why)
{
    // blocks: the main program, what it copies to the CPU's fast memories and elsewhere, then the overlays.
    if (size < 0x200) { why = "the ROM is too short"; return false; }
    const u32 arm9 = Get32(rom + 0x20), ram = Get32(rom + 0x28), length = Get32(rom + 0x2C);
    const u32 fat = Get32(rom + 0x48), table = Get32(rom + 0x50), tableSize = Get32(rom + 0x54);
    if ((u64)arm9 + length + 12 > size || (u64)table + tableSize > size) { why = "the ROM is not complete"; return false; }
    const u32 params = Get32(rom + arm9 + length + 4);
    if (Get32(rom + arm9 + length) != 0xDEC00621 || params + 0x24 > length) { why = "the ROM has no module parameters"; return false; }
    const u32 list = Get32(rom + arm9 + params), listEnd = Get32(rom + arm9 + params + 4), dataAt = Get32(rom + arm9 + params + 8);
    const u32 packedEnd = Get32(rom + arm9 + params + 20);
    Block main{ ram, {} };
    if (packedEnd)
    {
        main.data = Unpack(rom + arm9, packedEnd - ram);
        main.data.insert(main.data.end(), rom + arm9 + (packedEnd - ram), rom + arm9 + length);
    }
    else main.data.assign(rom + arm9, rom + arm9 + length);
    blocks.push_back(std::move(main));
    const std::vector<u8> program = blocks[0].data;
    u32 at = dataAt - ram;
    for (u32 p = list - ram; p < listEnd - ram && p + 12 <= program.size(); p += 12)
    {
        const u32 to = Get32(&program[p]), bytes = Get32(&program[p + 4]);
        if ((u64)at + bytes > program.size()) { why = "the ROM's program is not complete"; return false; }
        blocks.push_back({ to, std::vector<u8>(program.begin() + at, program.begin() + at + bytes) });
        at += bytes;
    }
    overlays.clear();
    for (u32 i = 0; i < tableSize / 32; i++)
    {
        Overlay o{};
        memcpy(&o, rom + table + i * 32, 32);
        const u32 start = Get32(rom + fat + o.file * 8), end = Get32(rom + fat + o.file * 8 + 4);
        if (end > size || start > end) { why = "an overlay of the ROM is not complete"; return false; }
        o.romOffset = start;
        o.romSize = end - start;
        overlays.push_back(o);
    }
    return true;
}

// ---------------------------------------------------------------- the program

extern "C" const unsigned char nsmb_game_elf[];
extern "C" const unsigned char nsmb_game_elf_end[];
extern "C" const u32 nsmb_game_fits;

bool ReadProgram(const std::string& path, std::vector<u8>& out)
{
    if (path.empty())
    {
        if (nsmb_game_elf_end - nsmb_game_elf < 52) return false;
        out.assign(nsmb_game_elf, nsmb_game_elf_end);
        return true;
    }
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    out.resize(ftell(f));
    fseek(f, 0, SEEK_SET);
    const bool ok = fread(out.data(), 1, out.size(), f) == out.size();
    fclose(f);
    return ok;
}

#ifdef _WIN32
bool Map(u32 address, u32 size, HANDLE section, u32 offset)
{
    return MapViewOfFileEx(section, FILE_MAP_ALL_ACCESS, 0, offset, size, (void*)(uintptr_t)address) == (void*)(uintptr_t)address;
}

bool Take(u32 address, u32 size, DWORD type, DWORD protection)
{
    return VirtualAlloc((void*)(uintptr_t)address, size, type, protection) == (void*)(uintptr_t)address;
}
#else
bool Map(u32 address, u32 size, int file, u32 offset, int protection = PROT_READ | PROT_WRITE)
{
#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
    void* const at = (void*)(uintptr_t)address;
    void* const got = mmap(at, size, protection, MAP_FIXED_NOREPLACE | (file < 0 ? MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE : MAP_SHARED), file, offset);
    if (got != at && got != MAP_FAILED) munmap(got, size), errno = EEXIST;      // (kernels before 4.17 take it as a wish)
    return got == at;
}
#endif

void ProtectCode(bool write)
{
#ifdef _WIN32
    DWORD old;
    VirtualProtect((void*)(uintptr_t)kCode, kCodeSize, write ? PAGE_READWRITE : PAGE_EXECUTE_READ, &old);
    if (!write) FlushInstructionCache(GetCurrentProcess(), (void*)(uintptr_t)kCode, kCodeSize);
#else
    mprotect((void*)(uintptr_t)kCode, kCodeSize, PROT_READ | (write ? PROT_WRITE : PROT_EXEC));
#endif
}
}

namespace game
{
bool Reserve(std::string& why)
{
    if (reserved) return true;
#ifdef _WIN32
    HANDLE section = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, kMainSize, nullptr);
    const bool ok = section && Take(kItcm, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) && Map(kMain, kMainSize, section, 0)
        && Map(kMain + kMainSize, 0x3E0000, section, 0) && Take(kDtcm, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
        && Map(kShared, 0x10000, section, kMainSize - 0x10000)
        && Take(kHardware, kHardwareEnd - kHardware, MEM_RESERVE, PAGE_NOACCESS)
        && Take(kStacks, kStackSize * kStackCount + kScratch + kWatchSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
        && Take(kCode, kCodeSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
        && Take(kBios, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!ok)
    {
        why = "the addresses of the DS's memory are taken (error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    AddVectoredExceptionHandler(1, OnException);
#else
    const int file = memfd_create("nsmb-main", MFD_CLOEXEC);
    const bool ok = file >= 0 && ftruncate(file, kMainSize) == 0 && Map(kItcm, 0x10000, -1, 0) && Map(kMain, kMainSize, file, 0)
        && Map(kMain + kMainSize, 0x3E0000, file, 0) && Map(kDtcm, 0x10000, -1, 0) && Map(kShared, 0x10000, file, kMainSize - 0x10000)
        && Map(kHardware, kHardwareEnd - kHardware, -1, 0, PROT_NONE) && Map(kStacks, kStackSize * kStackCount + kScratch + kWatchSize, -1, 0)
        && Map(kCode, kCodeSize, -1, 0) && Map(kBios, 0x10000, -1, 0);
    if (!ok)
    {
        why = "the addresses of the DS's memory are taken (error " + std::to_string(errno) + ")";
        return false;
    }
    close(file);
    struct sigaction action{};
    action.sa_sigaction = OnSignal;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    sigemptyset(&action.sa_mask);
    sigaction(SIGSEGV, &action, nullptr);
    sigaction(SIGTRAP, &action, nullptr);
#endif
    return reserved = true;
}

bool Load(const std::string& path, const u8* rom, size_t romSize, std::string& why)
{
    std::vector<u8> file;
    if (!Reserve(why)) return false;
    if (!ReadProgram(path, file) || file.size() < 52 || memcmp(file.data(), "\x7F" "ELF", 4)) { why = "the game's program is missing"; return false; }
    std::vector<Block> blocks;
    if (!ReadRom(rom, romSize, blocks, why)) return false;

    const u8* d = file.data();
    entry = Get32(d + 24);
    const u32 heads = Get32(d + 28), sections = Get32(d + 32);
    const u16 headCount = d[44] | d[45] << 8, sectionCount = d[48] | d[49] << 8;
    image.assign(kArena - kMain, 0);
    ProtectCode(true);
    for (u32 i = 0; i < headCount; i++)
    {
        const u8* h = d + heads + i * 32;
        const u32 type = Get32(h), offset = Get32(h + 4), address = Get32(h + 8), bytes = Get32(h + 16);
        if (type != 1 || bytes == 0) continue;
        if (address >= kMain && address + bytes <= kArena) memcpy(&image[address - kMain], d + offset, bytes);
        else if (address >= kCode && address + bytes <= kCode + kCodeSize) memcpy((void*)(uintptr_t)address, d + offset, bytes);
        else { why = "the game's program has a part at an unknown address"; return false; }
    }
    ProtectCode(false);

    symbols.clear();
    symbolAddress.clear();
    for (u32 i = 0; i < sectionCount; i++)
    {
        const u8* h = d + sections + i * 40;
        if (Get32(h + 4) != 2) continue;
        const u32 strings = Get32(d + sections + Get32(h + 24) * 40 + 16);
        const u32 start = Get32(h + 16), bytes = Get32(h + 20);
        for (u32 at = start; at + 16 <= start + bytes; at += 16)
        {
            const u32 name = Get32(d + at), value = Get32(d + at + 4), size = Get32(d + at + 8);
            if (!name || !value) continue;
            const char* text = (const char*)d + strings + name;
            if (!strncmp(text, "PC_was", 6)) continue;
            if (!strncmp(text, "PC_now", 6)) text += 6;     // (a changed function: its name is the place it had)
            else
            symbolAddress.emplace(text, value);
            symbols.push_back({ value, size, text });
        }
    }
    std::sort(symbols.begin(), symbols.end(), [](const SymbolEntry& a, const SymbolEntry& b) { return a.address < b.address; });

    shared = (Shared*)(uintptr_t)Symbol("PC_shared");
    modules = (const Module*)(uintptr_t)Symbol("PC_modules");
    const u32 countAt = Symbol("PC_moduleCount"), assets = Symbol("PC_assets"), table = Symbol("PC_hostTable");
    gameStack = (u64*)(uintptr_t)Symbol("PC_gameStack");
    consoleStack = (u64*)(uintptr_t)Symbol("PC_hostStack");
    callStack = (u64*)(uintptr_t)Symbol("PC_callStack");
    if (!shared || !modules || !countAt || !assets || !table || !gameStack || !consoleStack || !callStack) { why = "the game's program is not complete"; return false; }
    moduleCount = Get32(&image[countAt - kMain]);
    constants = Symbol("PC_rodata");
    constantsEnd = Symbol("PC_rodataEnd");

    // The pictures and tables that are only in the ROM.
    for (u32 at = assets - kMain; Get32(&image[at + 8]) != 0; at += 16)
    {
        const u32 kind = Get32(&image[at]), place = Get32(&image[at + 4]), size = Get32(&image[at + 8]), to = Get32(&image[at + 12]);
        std::vector<u8> overlay;
        const std::vector<u8>* from = nullptr;
        u32 base = 0;
        if (kind >= 3)
        {
            if (kind - 3 >= overlays.size()) { why = "the ROM has too few overlays"; return false; }
            const Overlay& o = overlays[kind - 3];
            overlay = o.flags & 1 << 24 ? Unpack(rom + o.romOffset, o.flags & 0xFFFFFF)
                                        : std::vector<u8>(rom + o.romOffset, rom + o.romOffset + o.romSize);
            from = &overlay;
            base = o.ram;
        }
        else
        {
            // The main program, or one of the blocks that it copies.
            for (size_t b = blocks.size(); b-- > 0 && !from;)
                if (place >= blocks[b].ram && place + size <= blocks[b].ram + blocks[b].data.size()) { from = &blocks[b].data; base = blocks[b].ram; }
        }
        if (!from || place < base || place + size > base + from->size()) { why = "a table of the game is not in the ROM"; return false; }
        memcpy(&image[to - kMain], from->data() + (place - base), size);
    }

    void* const functions[] = { (void*)Read8, (void*)Read16, (void*)Read32, (void*)Write8, (void*)Write16, (void*)Write32, (void*)Copy,
                                (void*)Fill, (void*)Send, (void*)Halt, (void*)Wait, (void*)ResetModule, (void*)OverlayInfo, (void*)WantReset,
                                (void*)StopGame, (void*)LogText, (void*)Event, (void*)nsmb_leave };
    memcpy(&image[table - kMain], functions, sizeof functions);
    hostTable = table;
    programSum = nsmb_game_fits ? nsmb_game_fits : crc32(0, file.data(), (uInt)file.size());
    return true;
}

bool Loaded() { return shared != nullptr; }

void Attach(NDS& nds)
{
    console = &nds;
    nds.MainRAM = (u8*)(uintptr_t)kMain;
    nds.ARM9.NativeRun = RunGame;
}

void Start(u32 parameter)
{
    memcpy((void*)(uintptr_t)kMain, image.data(), image.size());
    memcpy(shared->values, values, sizeof values);
    memset((void*)(uintptr_t)kItcm, 0, 0x10000);
    memset((void*)(uintptr_t)kDtcm, 0, 0x10000);
    for (u32 i = 0; i < 0x1000; i += 4) At<u32>(kBios + i) = console->ARM9Read32(kBios + i);
    At<u32>(0x027FFC20) = parameter;
    // (pc/game's variables stay, but not what the last run had on the screen)
    if (const u32 message = Symbol("PC_message")) At<u32>(message) = 0;
    if (const u32 asking = Symbol("PC_asking")) At<u8>(asking) = 0;
    resetWanted = false;
    stopped.clear();
    // The first switch goes to the program's entry as if it had been called there.
    u64* sp = (u64*)(uintptr_t)(kStacks + kStackSize - 64);
    *--sp = 0;                                  // where it would return to
    *--sp = entry;
    for (int i = 0; i < 6; i++) *--sp = 0;
    *gameStack = (u64)sp;
    started = true;
}

bool ResetWanted(u32& parameter)
{
    parameter = resetParameter;
    return resetWanted;
}

const std::string& Stopped() { return stopped; }

u32 Symbol(const std::string& name)
{
    const auto it = symbolAddress.find(name);
    return it == symbolAddress.end() ? 0 : it->second;
}

std::string Name(u32 address)
{
    auto it = std::upper_bound(symbols.begin(), symbols.end(), address, [](u32 a, const SymbolEntry& s) { return a < s.address; });
    char text[600];
    if (it == symbols.begin()) { snprintf(text, sizeof text, "%08X", address); return text; }
    --it;
    snprintf(text, sizeof text, "%s+0x%X", it->name.c_str(), address - it->address);
    return text;
}

std::string Stack(u64 sp, int count)
{
    std::string out;
    if (sp < kStacks || sp >= kStacks + kStackSize * kStackCount) return out;
    const u64 end = (sp - kStacks) / kStackSize * kStackSize + kStacks + kStackSize;
    for (u64 at = sp & ~7ull; at < end && count > 0; at += 8)
    {
        const u64 value = *(u64*)at;
        if (value < kCode + 8 || value >= kCode + kCodeSize) continue;
        const u8* p = (const u8*)value;
        const bool call = p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) || (p[-3] == 0xFF && (p[-2] & 0xF8) == 0x50)
            || (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10) || (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10);
        if (!call) continue;
        out += "game:   " + Name((u32)value) + "\n";
        count--;
    }
    return out;
}

void SetValue(int index, u32 value)
{
    if (index < 0 || index >= 60) return;
    values[index] = value;
    given[index] = true;
    if (started) shared->values[index] = value;
}
const SpriteOwner* SpriteOwners(int engine) { return shared ? shared->sprites[engine & 1] : nullptr; }
u32 GetValue(int index) { return shared && index >= 0 && index < 60 ? shared->values[index] : 0; }
const Counters& GetCounters() { return counters; }

std::string FaultPlaces(int count)
{
    std::vector<std::pair<u64, u32>> list;
    for (const auto& [at, n] : faultPlaces) list.push_back({ n, at });
    std::sort(list.rbegin(), list.rend());
    std::string out;
    for (const auto& [n, at] : list)
    {
        if (count-- <= 0) break;
        out += (out.empty() ? "" : ", ") + Name(at) + " " + std::to_string(n);
    }
    return out;
}

void OnFatal(long (*handler)(void*)) { fatal = handler; }
void OnEvent(u32 (*handler)(u32, u32, u32, u32)) { eventHandler = handler; }
u64 CallStack() { return callStack ? *callStack : 0; }

// ---------------------------------------------------------------- save states
// The console's own state has the main memory, and with it the game's variables. The rest: the fast memories and the stacks,
// of which only the pages that hold something.

u32 Program()
{
    // (asked for before Load too, for the launcher's list of states)
    if (!programSum) programSum = nsmb_game_fits ? nsmb_game_fits : crc32(0, nsmb_game_elf, (uInt)(nsmb_game_elf_end - nsmb_game_elf));
    return programSum;
}

constexpr u32 kPage = 4096;
constexpr struct { u32 start, size; } kKept[] = { { kItcm, 0x10000 }, { kDtcm, 0x10000 }, { kStacks, kStackSize * kStackCount }, { kWatch, kWatchSize } };

void SaveState(std::vector<u8>& out)
{
    static const u8 nothing[kPage] = {};
    const size_t countAt = out.size();
    u32 count = 0;
    out.resize(countAt + 8);
    for (const auto& part : kKept)
        for (u32 at = part.start; at < part.start + part.size; at += kPage)
        {
            const u8* page = (const u8*)(uintptr_t)at;
            if (!memcmp(page, nothing, kPage)) continue;
            out.insert(out.end(), (const u8*)&at, (const u8*)&at + 4);
            out.insert(out.end(), page, page + kPage);
            count++;
        }
    const u32 head[2] = { started, count };
    memcpy(&out[countAt], head, 8);
}

bool CheckState(const u8* data, size_t size)
{
    if (size < 8 || Get32(data) != 1 || size != 8 + (u64)Get32(data + 4) * (4 + kPage)) return false;
    for (size_t at = 8; at < size; at += 4 + kPage)
    {
        const u32 address = Get32(data + at);
        bool known = false;
        for (const auto& part : kKept) known |= address >= part.start && address < part.start + part.size && address % kPage == 0;
        if (!known) return false;
    }
    return true;
}

void LoadState(const u8* data, size_t size)
{
    for (const auto& part : kKept) memset((void*)(uintptr_t)part.start, 0, part.size);
    for (size_t at = 8; at < size; at += 4 + kPage) memcpy((void*)(uintptr_t)Get32(data + at), data + at + 4, kPage);
    // The program's own things in the game's memory are those of now, and so are its constants: another version's have the places
    // that its changed functions had.
    u32 other = 0;
    for (u32 at = constants; at < constantsEnd; at++) other += At<u8>(at) != image[at - kMain];
    if (other) fprintf(stderr, "states: %u bytes of the program's constants were another version's\n", other);
    memcpy((void*)(uintptr_t)constants, &image[constants - kMain], constantsEnd - constants);
    memcpy((void*)(uintptr_t)hostTable, &image[hostTable - kMain], 18 * 8);
    for (int i = 0; i < 60; i++)
        if (given[i]) shared->values[i] = values[i];
    started = true;
    resetWanted = false;
    stopped.clear();
}
}
