#include "Host.hpp"
#include "Nitro/FsInternal.hpp"

// The parts of the program that the DS loads when it needs them. Here all of it is in memory; "loading" one gives its
// variables their first values and runs its static initializers.

typedef void (*Function)();

struct PCModule {                       // tools/pc/build.py makes the table: 0 is the main program, overlay n is n + 1
    u32 textStart, textEnd;
    u32 dataStart, dataEnd;
    u32 bssStart, bssEnd;
    const Function* initStart;
    const Function* initEnd;
};

#define EXIT_FUNCTION_COUNT 1024

extern "C" {
extern const PCModule PC_modules[];
extern const u32 PC_moduleCount;

void PC_runInitializers(u32 module);
int atexit(Function function);

struct {
    Function function;
    u32 module;
} PC_exitFunctions[EXIT_FUNCTION_COUNT];        // the destructors of static objects, the newest last
u32 PC_exitFunctionCount;
}

void PC_runInitializers(u32 module)
{
    const PCModule& info = PC_modules[module];
    for (const Function* function = info.initStart; function < info.initEnd; function++)
        (*function)();
}

int atexit(Function function)
{
    u32 address = (u32)function;
    u32 module = 0;
    for (u32 i = 0; i < PC_moduleCount; i++) {
        if (address >= PC_modules[i].textStart && address < PC_modules[i].textEnd)
            module = i;
    }
    if (PC_exitFunctionCount == EXIT_FUNCTION_COUNT)
        PC_stop("too many static objects");
    PC_exitFunctions[PC_exitFunctionCount].function = function;
    PC_exitFunctions[PC_exitFunctionCount].module = module;
    PC_exitFunctionCount++;
    return 0;
}

static void runExitFunctions(u32 module)
{
    for (u32 i = PC_exitFunctionCount; i-- > 0;) {
        if (i >= PC_exitFunctionCount || PC_exitFunctions[i].module != module)
            continue;
        Function function = PC_exitFunctions[i].function;
        for (u32 j = i + 1; j < PC_exitFunctionCount; j++)
            PC_exitFunctions[j - 1] = PC_exitFunctions[j];
        PC_exitFunctionCount--;
        function();
    }
}

BOOL FS_LoadOverlayInfo(FSOverlayInfo* info, MIProcessor target, u32 id)
{
    info->target = target;
    return PCH_overlayInfo(id, info);
}

BOOL FS_LoadOverlay(MIProcessor, u32 id)
{
    if (id + 1 >= PC_moduleCount)
        return false;
    PCH_loadModule(id + 1);
    PC_runInitializers(id + 1);
    return true;
}

BOOL FS_UnloadOverlay(MIProcessor, u32 id)
{
    if (id + 1 >= PC_moduleCount)
        return false;
    runExitFunctions(id + 1);
    return true;
}

FSFileID FS_GetOverlayFileID(const FSOverlayInfo* info)
{
    FSFileID id;
    id.arc = &FSi_RomArchive;
    id.file_id = info->file_id;
    return id;
}

// For programs that came from another console, which there are none of here.
void FS_AttachOverlayTable(MIProcessor, const void*, u32) {}
