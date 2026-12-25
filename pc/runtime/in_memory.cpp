// The program's own code and data in memory of its own (see in_memory.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "in_memory.h"

#ifdef __linux__
#include <sys/mman.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

long KeepInMemory()
{
    const char* mounted = getenv("APPDIR");
    if (!mounted || !*mounted || !getenv("APPIMAGE")) return 0;
    const std::string folder = std::string(mounted) + "/";

    struct Part { unsigned long from, to; int protection; };
    std::vector<Part> parts;
    if (FILE* maps = fopen("/proc/self/maps", "r"))
    {
        char line[4608];
        while (fgets(line, sizeof line, maps))
        {
            Part p{};
            char allowed[5] = {};
            int name = 0;
            if (sscanf(line, "%lx-%lx %4s %*s %*s %*s %n", &p.from, &p.to, allowed, &name) < 3 || !name) continue;
            if (strncmp(line + name, folder.c_str(), folder.size()) || allowed[0] != 'r' || allowed[3] != 'p') continue;
            p.protection = PROT_READ | (allowed[1] == 'w' ? PROT_WRITE : 0) | (allowed[2] == 'x' ? PROT_EXEC : 0);
            parts.push_back(p);
        }
        fclose(maps);
    }

    const unsigned long page = (unsigned long)sysconf(_SC_PAGESIZE);
    long kept = 0;
    for (const Part& p : parts)
    {
        const size_t size = p.to - p.from;
        if (p.protection & PROT_WRITE)
        {
            // (written to, a page is the program's own)
            for (unsigned long at = p.from; at < p.to; at += page) *(volatile char*)at = *(volatile char*)at;
        }
        else
        {
            void* copy = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (copy == MAP_FAILED) continue;
            memcpy(copy, (const void*)p.from, size);
            // (one step for the kernel: the code that is running is there again when it returns)
            if (mprotect(copy, size, p.protection) || mremap(copy, size, size, MREMAP_MAYMOVE | MREMAP_FIXED, (void*)p.from) == MAP_FAILED)
            {
                munmap(copy, size);
                continue;
            }
        }
        kept += (long)(size / 1024);
    }
    return kept;
}
#else
long KeepInMemory() { return 0; }
#endif
