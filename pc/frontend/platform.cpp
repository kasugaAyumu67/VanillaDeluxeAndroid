// The program's implementation of melonDS's Platform interface: files, threads, the
// save file, and stubs for what this port does not use (local wireless, the DSi's
// camera and AAC decoder, add-on cartridges).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "Platform.h"
#include "SPI_Firmware.h"
#include "host.h"

namespace melonDS::Platform
{

void SignalStop(StopReason reason, void*)
{
    fprintf(stderr, "core: the console stopped (reason %d)\n", (int)reason);
    host::StopRequested = true;
}

std::string GetLocalFilePath(const std::string& filename)
{
    if (filename.empty() || filename[0] == '/' || filename[0] == '\\' || (filename.size() > 1 && filename[1] == ':'))
        return filename;
    return host::UserDir + "/" + filename;
}

static const char* ModeString(FileMode mode, bool exists)
{
    if (mode & FileMode::Append) return (mode & FileMode::Text) ? "a" : "ab";
    if (!(mode & FileMode::Write)) return (mode & FileMode::Text) ? "r" : "rb";
    if (mode & FileMode::Preserve)
    {
        if (exists) return (mode & FileMode::Text) ? "r+" : "rb+";
        if (mode & FileMode::NoCreate) return nullptr;
        return (mode & FileMode::Text) ? "w+" : "wb+";
    }
    if (mode & FileMode::Read) return (mode & FileMode::Text) ? "w+" : "wb+";
    return (mode & FileMode::Text) ? "w" : "wb";
}

static FILE* Open(const std::string& path, const char* mode)
{
#ifdef _WIN32
    int n = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    std::wstring w(n > 0 ? n - 1 : 0, L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, w.data(), n);
    std::wstring m(mode, mode + strlen(mode));
    return _wfopen(w.c_str(), m.c_str());
#else
    return fopen(path.c_str(), mode);
#endif
}

bool FileExists(const std::string& name)
{
    FILE* f = Open(name, "rb");
    if (!f) return false;
    fclose(f);
    return true;
}
bool LocalFileExists(const std::string& name) { return FileExists(GetLocalFilePath(name)); }

FileHandle* OpenFile(const std::string& path, FileMode mode)
{
    const char* m = ModeString(mode, FileExists(path));
    if (!m) return nullptr;
    return (FileHandle*)Open(path, m);
}
FileHandle* OpenLocalFile(const std::string& path, FileMode mode) { return OpenFile(GetLocalFilePath(path), mode); }

bool CheckFileWritable(const std::string& filepath)
{
    FILE* f = Open(filepath, "ab");
    if (!f) return false;
    fclose(f);
    return true;
}
bool CheckLocalFileWritable(const std::string& filepath) { return CheckFileWritable(GetLocalFilePath(filepath)); }

bool CloseFile(FileHandle* file) { return fclose((FILE*)file) == 0; }
bool IsEndOfFile(FileHandle* file) { return feof((FILE*)file) != 0; }
bool FileReadLine(char* str, int count, FileHandle* file) { return fgets(str, count, (FILE*)file) != nullptr; }
u64 FilePosition(FileHandle* file) { return (u64)ftello((FILE*)file); }
bool FileSeek(FileHandle* file, s64 offset, FileSeekOrigin origin)
{
    int whence = origin == FileSeekOrigin::Start ? SEEK_SET : origin == FileSeekOrigin::Current ? SEEK_CUR : SEEK_END;
    return fseeko((FILE*)file, (off_t)offset, whence) == 0;
}
void FileRewind(FileHandle* file) { rewind((FILE*)file); }
u64 FileRead(void* data, u64 size, u64 count, FileHandle* file) { return fread(data, size, count, (FILE*)file); }
bool FileFlush(FileHandle* file) { return fflush((FILE*)file) == 0; }
u64 FileWrite(const void* data, u64 size, u64 count, FileHandle* file) { return fwrite(data, size, count, (FILE*)file); }
u64 FileWriteFormatted(FileHandle* file, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = vfprintf((FILE*)file, fmt, args);
    va_end(args);
    return n < 0 ? 0 : (u64)n;
}
u64 FileLength(FileHandle* file)
{
    FILE* f = (FILE*)file;
    off_t pos = ftello(f);
    fseeko(f, 0, SEEK_END);
    off_t len = ftello(f);
    fseeko(f, pos, SEEK_SET);
    return (u64)len;
}

void Log(LogLevel level, const char* fmt, ...)
{
    if (level == LogLevel::Debug && !host::CoreDebugLog) return;
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    size_t n = strlen(buf);
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
    if (!n) return;
    static const char* const names[] = {"debug", "info", "warning", "error"};
    fprintf(stderr, "core: %s: %s\n", names[(int)level & 3], buf);
}

struct Thread { std::thread t; };
Thread* Thread_Create(std::function<void()> func) { return new Thread{std::thread(std::move(func))}; }
void Thread_Free(Thread* thread)
{
    if (thread->t.joinable()) thread->t.detach();
    delete thread;
}
void Thread_Wait(Thread* thread)
{
    if (thread->t.joinable()) thread->t.join();
}

struct Semaphore
{
    std::mutex m;
    std::condition_variable cv;
    int count = 0;
};
Semaphore* Semaphore_Create() { return new Semaphore; }
void Semaphore_Free(Semaphore* sema) { delete sema; }
void Semaphore_Reset(Semaphore* sema)
{
    std::lock_guard<std::mutex> lock(sema->m);
    sema->count = 0;
}
void Semaphore_Wait(Semaphore* sema)
{
    std::unique_lock<std::mutex> lock(sema->m);
    sema->cv.wait(lock, [&] { return sema->count > 0; });
    sema->count--;
}
bool Semaphore_TryWait(Semaphore* sema, int timeout_ms)
{
    std::unique_lock<std::mutex> lock(sema->m);
    if (!sema->cv.wait_for(lock, std::chrono::milliseconds(timeout_ms), [&] { return sema->count > 0; })) return false;
    sema->count--;
    return true;
}
void Semaphore_Post(Semaphore* sema, int count)
{
    {
        std::lock_guard<std::mutex> lock(sema->m);
        sema->count += count;
    }
    if (count == 1) sema->cv.notify_one();
    else sema->cv.notify_all();
}

struct Mutex { std::mutex m; };
Mutex* Mutex_Create() { return new Mutex; }
void Mutex_Free(Mutex* mutex) { delete mutex; }
void Mutex_Lock(Mutex* mutex) { mutex->m.lock(); }
void Mutex_Unlock(Mutex* mutex) { mutex->m.unlock(); }
bool Mutex_TryLock(Mutex* mutex) { return mutex->m.try_lock(); }

void Sleep(u64 usecs) { std::this_thread::sleep_for(std::chrono::microseconds(usecs)); }

u64 GetMSCount()
{
    return (u64)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
u64 GetUSCount()
{
    return (u64)std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// The game writes its save memory; the frontend writes the file (host.h).
void WriteNDSSave(const u8* savedata, u32 savelen, u32 writeoffset, u32 writelen, void* userdata)
{
    host::SaveWritten(savedata, savelen, writeoffset, writelen, userdata);
}
void WriteGBASave(const u8*, u32, u32, u32, void*) {}
// The firmware (user settings) is made fresh at every start from the program's settings.
void WriteFirmware(const Firmware&, u32, u32, void*) {}
void WriteDateTime(int, int, int, int, int, int, void*) {}

void MP_Begin(void*) {}
void MP_End(void*) {}
int MP_SendPacket(u8*, int, u64, void*) { return 0; }
int MP_RecvPacket(u8*, u64*, void*) { return 0; }
int MP_SendCmd(u8*, int, u64, void*) { return 0; }
int MP_SendReply(u8*, int, u64, u16, void*) { return 0; }
int MP_SendAck(u8*, int, u64, void*) { return 0; }
int MP_RecvHostPacket(u8*, u64*, void*) { return 0; }
u16 MP_RecvReplies(u8*, u64, u16, void*) { return 0; }

int Net_SendPacket(u8*, int, void*) { return 0; }
int Net_RecvPacket(u8*, void*) { return 0; }

void Camera_Start(int, void*) {}
void Camera_Stop(int, void*) {}
void Camera_CaptureFrame(int, u32* frame, int width, int height, bool, void*)
{
    memset(frame, 0, (size_t)width * height * sizeof(u32));
}

void Mic_Start(void*) {}
void Mic_Stop(void*) {}
// Silence, or wind as the minigames know it (decomp/src/Minigame/BlowDetector.cpp: isWind), who look at the last 1024 samples of 8000 a
// second: as loud as can be, short waves of 5 samples and now and then one of 32.
int Mic_ReadInput(s16* data, int count, void*)
{
    static double at = 0;                       // of those samples, in the pattern
    const double pattern = 640.0;
    count = std::min(count, 256);               // (no more than 5 ms ahead)
    for (int i = 0; i < count; i++)
    {
        const bool high = at < 32.0 ? at < 16.0 : std::fmod(at - 32.0, 5.0) < 2.5;
        data[i] = !host::Blowing ? 0 : high ? 0x7F00 : -0x7F00;
        at += 8000.0 / 47606.0;
        if (at >= pattern) at -= pattern;
    }
    return count;
}

AACDecoder* AAC_Init() { return nullptr; }
void AAC_DeInit(AACDecoder*) {}
bool AAC_Configure(AACDecoder*, int, int) { return false; }
bool AAC_DecodeFrame(AACDecoder*, const void*, int, void*, int) { return false; }

bool Addon_KeyDown(KeyType, void*) { return false; }
void Addon_RumbleStart(u32, void*) {}
void Addon_RumbleStop(void*) {}
float Addon_MotionQuery(MotionQueryType type, void*)
{
    return type == MotionAccelerationZ ? 9.80665f : 0.0f;
}

DynamicLibrary* DynamicLibrary_Load(const char* lib)
{
#ifdef _WIN32
    return (DynamicLibrary*)LoadLibraryA(lib);
#else
    return (DynamicLibrary*)dlopen(lib, RTLD_NOW | RTLD_LOCAL);
#endif
}
void DynamicLibrary_Unload(DynamicLibrary* lib)
{
#ifdef _WIN32
    FreeLibrary((HMODULE)lib);
#else
    dlclose(lib);
#endif
}
void* DynamicLibrary_LoadFunction(DynamicLibrary* lib, const char* name)
{
#ifdef _WIN32
    return (void*)GetProcAddress((HMODULE)lib, name);
#else
    return dlsym(lib, name);
#endif
}

}
