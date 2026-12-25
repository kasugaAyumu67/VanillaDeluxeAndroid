// Making the HD packs (hd.h).
//
// Copyright (C) 2026 the Replumbed authors. GPL-3.0-or-later.
#include "hd.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <csignal>
#include <fcntl.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace hd
{
namespace
{
const char* const kPacks[] = {"elements/NSMBU Deluxe.nsmbhd", "models/NSMBU Deluxe.nsmbmodels", "scenes/NSMBU Deluxe.nsmbscenes"};

bool Has(const fs::path& folder)
{
    std::error_code e;
    for (const char* file : {"Pack/Layout.pack", "Pack/cobPack.pack", "Pack/jyotyuActorPack.pack", "Font/BmpFont_US.szs", "Unit/Pa0_jyotyu.szs"})
        if (!fs::is_regular_file(folder / file, e)) return false;
    return true;
}

fs::path Maker(const std::string& programDir)
{
#ifdef _WIN32
    return fs::u8path(programDir) / "hd" / "nsmb-hd.exe";
#else
    // (in an AppImage the program is not in the AppImage's own folder)
    std::error_code e;
    const fs::path own = fs::read_symlink("/proc/self/exe", e).parent_path() / "hd" / "nsmb-hd";
    return !e && fs::exists(own, e) ? own : fs::u8path(programDir) / "hd" / "nsmb-hd";
#endif
}

// Steam's picture of the game's logo, if the player gave the program's shortcut one: the title's logo is made from it.
std::vector<fs::path> Logos(const std::string& userDir)
{
    std::vector<fs::path> out;
    std::error_code e;
    if (const fs::path own = fs::u8path(userDir) / "logo.png"; fs::exists(own, e)) out.push_back(own);
    const char* id = getenv("SteamGameId");
    const unsigned long long game = id ? strtoull(id, nullptr, 10) : 0;
    if (!(game >> 32)) return out;                      // (not from a shortcut of the player's)
    const std::string name = std::to_string(game >> 32) + "_logo.png";
    std::vector<fs::path> steam;
    if (const char* path = getenv("SteamPath")) steam.push_back(fs::u8path(path));
#ifdef _WIN32
    wchar_t path[1024];
    DWORD size = sizeof path;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS) steam.push_back(path);
#else
    if (const char* home = getenv("HOME"))
        for (const char* place : {".local/share/Steam", ".steam/steam"}) steam.push_back(fs::path(home) / place);
#endif
    for (const fs::path& s : steam)
        for (const auto& user : fs::directory_iterator(s / "userdata", e))
            if (const fs::path logo = user.path() / "config" / "grid" / name; fs::exists(logo, e))
            {
                out.push_back(logo);
                return out;
            }
    return out;
}

// ---------------------------------------------------------------- the maker's process

std::thread reader;
std::atomic<bool> running{false}, ended{false}, stopped{false};
std::atomic<float> progress{0.0f};
std::string trouble, name;              // (of the reader, until ended; the character's)
bool character = false;
#ifdef _WIN32
HANDLE process = nullptr, job = nullptr, output = nullptr;
#else
pid_t process = 0;
int output = -1;
#endif

void Line(std::string line, bool& done)
{
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line.compare(0, 9, "progress ") == 0)
    {
        progress = std::clamp((float)atof(line.c_str() + 9), 0.0f, 1.0f);
        return;
    }
    if (line == "done") done = true;
    else if (line.compare(0, 7, "error: ") == 0) trouble = line.substr(7);
    else if (line.compare(0, 5, "name ") == 0) name = line.substr(5);
    if (!line.empty()) fprintf(stderr, "hd: %s\n", line.c_str());
}

void Read()
{
    std::string held;
    bool done = false;
    char part[4096];
    for (;;)
    {
#ifdef _WIN32
        DWORD n = 0;
        if (!ReadFile(output, part, sizeof part, &n, nullptr) || !n) break;
#else
        const ssize_t n = read(output, part, sizeof part);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
#endif
        held.append(part, (size_t)n);
        for (size_t end; (end = held.find('\n')) != std::string::npos; held.erase(0, end + 1)) Line(held.substr(0, end), done);
    }
    Line(held, done);
#ifdef _WIN32
    WaitForSingleObject(process, INFINITE);
    CloseHandle(process);
    CloseHandle(output);
    CloseHandle(job);
    process = job = output = nullptr;
#else
    waitpid(process, nullptr, 0);
    close(output);
    output = -1;
#endif
    if (!done && trouble.empty()) trouble = "It ended early (the log has more).";
    if (stopped) fprintf(stderr, "hd: stopped\n");
    else ended = true;
    running = false;
}
}

std::string GameFiles(const std::string& folder)
{
    const fs::path f = fs::u8path(folder);
    std::error_code e;
    for (const fs::path& at : {f, f / "romfs", f / "game" / "romfs"})
        if (Has(at)) return at.u8string();
    for (const fs::path& at : {f / "extracted", f})         // (extracted/reluxe/romfs)
        for (const auto& inside : fs::directory_iterator(at, fs::directory_options::skip_permission_denied, e))
            if (Has(inside.path() / "romfs")) return (inside.path() / "romfs").u8string();
    return {};
}

std::string WiiFiles(const std::string& folder)
{
    const fs::path f = fs::u8path(folder);
    std::error_code e;
    for (const fs::path& at : {f, f / "files", f / "game" / "files", f / "DATA" / "files"})
        if (fs::is_regular_file(at / "Object" / "crow.arc", e) && fs::is_regular_file(at / "Object" / "jump_step.arc", e)) return at.u8string();
    return {};
}

// Whether there is a file tex1_... in the folder or up to three further down; the folders of other games aren't looked into.
static bool HasTextures(const fs::path& folder)
{
    std::error_code e;
    std::deque<std::pair<fs::path, int>> todo = {{folder, 0}};
    for (int looked = 0; !todo.empty(); todo.pop_front())
        for (const auto& f : fs::directory_iterator(todo.front().first, fs::directory_options::skip_permission_denied, e))
        {
            if (++looked > 2000) return false;
            const std::string name = f.path().filename().u8string();
            if (f.is_directory(e))
            {
                const bool game = (name.size() == 3 || name.size() == 6) && name.compare(0, 3, "SMN") != 0
                               && std::all_of(name.begin(), name.end(), [](unsigned char c) { return isupper(c) || isdigit(c); });
                if (todo.front().second < 3 && !game) todo.push_back({f.path(), todo.front().second + 1});
            }
            else if (name.compare(0, 5, "tex1_") == 0) return true;
        }
    return false;
}

std::string WiiTextures(const std::string& folder)
{
    const fs::path f = fs::u8path(folder);
    std::error_code e;
    for (const auto& inside : fs::directory_iterator(f, fs::directory_options::skip_permission_denied, e))
        if (inside.path().filename().u8string().compare(0, 3, "SMN") == 0 && inside.is_directory(e) && HasTextures(inside.path())) return inside.path().u8string();
    return HasTextures(f) ? f.u8string() : std::string();
}

std::string DolphinsTextures()
{
    std::vector<fs::path> own;
#ifdef _WIN32
    wchar_t path[1024];
    DWORD size = sizeof path;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Dolphin Emulator", L"UserConfigPath", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS) own.push_back(path);
    size = sizeof path;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Shell Folders", L"Personal", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS)
        own.push_back(fs::path(path) / "Dolphin Emulator");
    if (const wchar_t* data = _wgetenv(L"APPDATA")) own.push_back(fs::path(data) / "Dolphin Emulator");
#else
    if (const char* data = getenv("XDG_DATA_HOME")) own.push_back(fs::path(data) / "dolphin-emu");
    if (const char* home = getenv("HOME"))
        for (const char* place : {".local/share/dolphin-emu", ".var/app/org.DolphinEmu.dolphin-emu/data/dolphin-emu", ".dolphin-emu"}) own.push_back(fs::path(home) / place);
#endif
    std::error_code e;
    for (const fs::path& at : own)
        for (const auto& pack : fs::directory_iterator(at / "Load" / "Textures", fs::directory_options::skip_permission_denied, e))
        {
            const std::string name = pack.path().filename().u8string();
            bool its = name.compare(0, 3, "SMN") == 0;
            if (!its)                                   // (any name, and in it a list of the games it is for)
                for (const auto& game : fs::directory_iterator(pack.path() / "gameids", e))
                    its = its || game.path().filename().u8string().compare(0, 3, "SMN") == 0;
            if (its && HasTextures(pack.path())) return pack.path().u8string();
        }
    return {};
}

std::string Nearby(const std::string& programDir, Finder files)
{
    std::error_code e;
    const fs::path own = fs::u8path(programDir);
    for (const fs::path& at : {own.parent_path(), own.parent_path().parent_path()})
        if (!at.empty() && at != at.root_path())
            for (const auto& f : fs::directory_iterator(at, fs::directory_options::skip_permission_denied, e))
                if (f.is_directory(e) && !files(f.path().u8string()).empty()) return f.path().u8string();
    return {};
}

bool CanMake(const std::string& programDir)
{
    std::error_code e;
    return fs::is_regular_file(Maker(programDir), e);
}

static bool Run(const std::vector<fs::path>& args);

bool Start(const std::string& programDir, const std::string& rom, const std::string& files, const std::string& wii, const std::string& wiiTextures,
           const std::string& userDir)
{
    if (Running()) return false;
    std::vector<fs::path> args = {Maker(programDir), fs::u8path(rom), fs::u8path(files), fs::u8path(userDir)};
    if (!wii.empty()) args.push_back("--wii"), args.push_back(fs::u8path(wii));
    if (!wiiTextures.empty()) args.push_back("--wii-textures"), args.push_back(fs::u8path(wiiTextures));
    const std::vector<fs::path> logos = Logos(userDir);
    for (const fs::path& logo : logos) args.push_back("--logo"), args.push_back(logo);
    fprintf(stderr, "hd: making the packs from %s%s%s%s%s%s\n", files.c_str(), wii.empty() ? "" : " and ", wii.c_str(),
            wiiTextures.empty() ? "" : ", with the textures of ", wiiTextures.c_str(), logos.empty() ? "" : ", with a picture of the logo");
    character = false;
    return Run(args);
}

static std::string Kind(const fs::path& file)
{
    std::string kind = file.extension().u8string();
    for (char& c : kind) c = (char)tolower((unsigned char)c);
    return kind;
}

bool IsCharacter(const std::string& file)
{
    const std::string kind = Kind(fs::u8path(file));
    return kind == ".nsmbcharacter" || kind == ".glb" || kind == ".vrm" || kind == ".cue" || kind == ".bin" || kind == ".iso";
}

bool StartCharacter(const std::string& programDir, const std::string& rom, const std::string& file, const std::string& userDir)
{
    if (Running()) return false;
    fprintf(stderr, "hd: a character from %s\n", file.c_str());
    const fs::path from = fs::u8path(file);
    character = true;
    name.clear();
    if (Kind(from) != ".nsmbcharacter") return Run({Maker(programDir), "--character", fs::u8path(rom), from, fs::u8path(userDir)});
    if (reader.joinable()) reader.join();
    name = from.stem().u8string();
    trouble.clear();
    std::error_code e;
    const fs::path folder = fs::u8path(userDir) / "characters";
    fs::create_directories(folder, e);
    if (!fs::copy_file(from, folder / fs::u8path(name + ".nsmbcharacter.new"), fs::copy_options::overwrite_existing, e)) trouble = "The file could not be copied.";
    ended = true;
    return true;
}

bool MakesCharacter() { return character; }
const std::string& Character() { return name; }

static bool Run(const std::vector<fs::path>& args)
{
    if (reader.joinable()) reader.join();
    ended = stopped = false;
    progress = 0;
    trouble.clear();
#ifdef _WIN32
    std::wstring command;
    for (const fs::path& a : args) command += (command.empty() ? L"\"" : L" \"") + a.wstring() + L"\"";
    SECURITY_ATTRIBUTES inherit{sizeof inherit, nullptr, TRUE};
    HANDLE in = nullptr, none = nullptr;
    if (!CreatePipe(&output, &in, &inherit, 0)) return false;
    SetHandleInformation(output, HANDLE_FLAG_INHERIT, 0);
    none = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = none;
    si.hStdOutput = si.hStdError = in;
    PROCESS_INFORMATION pi{};
    // (all its processes end with this one)
    job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit{};
    limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof limit);
    const bool ok = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS,
                                   nullptr, nullptr, &si, &pi);
    const DWORD error = GetLastError();
    CloseHandle(in);
    CloseHandle(none);
    if (!ok)
    {
        fprintf(stderr, "hd: error: the maker did not start (error %lu)\n", error);
        CloseHandle(output);
        CloseHandle(job);
        output = job = nullptr;
        return false;
    }
    AssignProcessToJobObject(job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    process = pi.hProcess;
#else
    std::vector<std::string> text;
    for (const fs::path& a : args) text.push_back(a.string());
    std::vector<char*> argv;
    for (std::string& t : text) argv.push_back(t.data());
    argv.push_back(nullptr);
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0) return false;
    process = fork();
    if (process < 0)
    {
        close(ends[0]);
        close(ends[1]);
        return false;
    }
    if (process == 0)
    {
        // A group of its own, which ends with this program (the maker sees to the rest of it).
        setpgid(0, 0);
        prctl(PR_SET_PDEATHSIG, SIGTERM);
        const int none = open("/dev/null", O_RDONLY);
        dup2(none, 0);
        dup2(ends[1], 1);
        dup2(ends[1], 2);
        signal(SIGPIPE, SIG_DFL);
        unsetenv("LD_PRELOAD");                             // (Steam's overlay)
        if (nice(5) == -1) {}
        execv(argv[0], argv.data());
        _exit(127);
    }
    setpgid(process, process);
    close(ends[1]);
    output = ends[0];
#endif
    running = true;
    reader = std::thread(Read);
    return true;
}

void Stop()
{
    if (running)
    {
        stopped = true;
#ifdef _WIN32
        TerminateJobObject(job, 1);
#else
        kill(-process, SIGKILL);
#endif
    }
    if (reader.joinable()) reader.join();
}

bool Running() { return running || ended; }             // (until its end is taken)
float Progress() { return progress; }

bool Ended(std::string& problem)
{
    if (!ended.exchange(false)) return false;
    if (reader.joinable()) reader.join();
    problem = trouble;
    return true;
}

bool Take(const std::string& userDir)
{
    std::vector<std::string> packs(std::begin(kPacks), std::end(kPacks));
    if (character) packs = {"characters/" + name + ".nsmbcharacter"};
    for (const std::string& pack : packs)
    {
        const fs::path to = fs::u8path(userDir) / fs::u8path(pack);
        fs::path from = to;
        from += ".new";
        std::error_code e;
        fs::rename(from, to, e);
        if (e)
        {
            fprintf(stderr, "hd: error: %s could not be put in its place: %s\n", pack.c_str(), e.message().c_str());
            return false;
        }
    }
    return true;
}
}
