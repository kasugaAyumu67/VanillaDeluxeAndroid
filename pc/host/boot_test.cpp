// Runs the game without a window and writes pictures of both screens:
// boot_test game.elf|original rom out_dir frames [every] [keys...]
// Keys: "300:A", "400-420:RIGHT+B". With SOUND=file the sound goes there (16-bit stereo, 32768 Hz). For work on pc/host and
// pc/game.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <sstream>
#include <string>
#include <vector>

#include "NDS.h"
#include "NDSCart.h"
#include "game_host.h"
#include "host.h"

using namespace melonDS;

namespace host
{
std::string UserDir = ".";
std::atomic<bool> StopRequested{false}, SaveWritesBlocked{false}, Blowing{false};
bool CoreDebugLog = false;
void SaveWritten(const uint8_t*, uint32_t, uint32_t, uint32_t, void*) {}
}

// The program comes from a file here.
extern "C" { extern const unsigned char nsmb_game_elf[1] = { 0 }; extern const unsigned char nsmb_game_elf_end[1] = { 0 }; extern const unsigned nsmb_game_fits = 0; }

struct Input { long from, to; u32 keys; };

static u32 Keys(const std::string& text)
{
    static const char* names[] = { "A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L", "X", "Y" };
    u32 keys = 0;
    std::stringstream s(text);
    for (std::string part; std::getline(s, part, '+');)
        for (int i = 0; i < 12; i++) if (part == names[i]) keys |= 1u << i;
    return keys;
}

static void WritePicture(NDS& nds, const std::string& path)
{
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n512 192\n255\n");
    const int fb = nds.GPU.FrontBuffer;
    std::vector<u8> row(512 * 3);
    for (int y = 0; y < 192; y++)
    {
        for (int x = 0; x < 512; x++)
        {
            const u32 p = nds.GPU.Framebuffer[fb][x / 256][y * 256 + x % 256];
            row[x * 3] = p >> 16; row[x * 3 + 1] = p >> 8; row[x * 3 + 2] = p;
        }
        fwrite(row.data(), 1, row.size(), f);
    }
    fclose(f);
}

int main(int argc, char** argv)
{
    std::string why;
    if (!game::Reserve(why)) { fprintf(stderr, "%s\n", why.c_str()); return 1; }
    if (argc < 5) return 1;
    const std::string out = argv[3];
    const long frames = atol(argv[4]), every = argc > 5 ? atol(argv[5]) : 60;
    std::vector<Input> inputs;
    for (int i = 6; i < argc; i++)
    {
        Input in{};
        const char* colon = strchr(argv[i], ':');
        if (!colon) continue;
        in.from = in.to = atol(argv[i]);
        if (const char* dash = strchr(argv[i], '-'); dash && dash < colon) in.to = atol(dash + 1);
        else in.to = in.from + 3;
        in.keys = Keys(colon + 1);
        inputs.push_back(in);
    }
    std::vector<u8> rom;
    if (FILE* f = fopen(argv[2], "rb"))
    {
        fseek(f, 0, SEEK_END);
        rom.resize(ftell(f));
        fseek(f, 0, SEEK_SET);
        if (fread(rom.data(), 1, rom.size(), f) != rom.size()) rom.clear();
        fclose(f);
    }
    // "original": the ROM's own program, in melonDS's interpreter, to compare with.
    const bool original = strcmp(argv[1], "original") == 0;
    if (!original && !game::Load(argv[1], rom.data(), rom.size(), why)) { fprintf(stderr, "%s\n", why.c_str()); return 1; }
    NDSArgs args;
    args.JIT = std::nullopt;
    auto nds = std::make_unique<NDS>(std::move(args), nullptr);
    if (!original) game::Attach(*nds);
    NDSCart::NDSCartArgs cartArgs{};
    auto copy = std::make_unique<u8[]>(rom.size());
    memcpy(copy.get(), rom.data(), rom.size());
    auto cart = NDSCart::ParseROM(std::move(copy), (u32)rom.size(), nullptr, std::move(cartArgs));
    if (!cart) return 1;
    nds->SetNDSCart(std::move(cart));
    auto boot = [&](u32 parameter)
    {
        nds->Reset();
        nds->SetupDirectBoot("game.nds");
        if (!original) game::Start(parameter);
        nds->Start();
    };
    boot(0);
    FILE* sound = getenv("SOUND") ? fopen(getenv("SOUND"), "wb") : nullptr;
    const auto start = std::chrono::steady_clock::now();
    for (long frame = 0; frame < frames; frame++)
    {
        u32 keys = 0;
        for (const Input& in : inputs) if (frame >= in.from && frame <= in.to) keys |= in.keys;
        nds->SetKeyMask(~keys & 0xFFF);
        nds->RunFrame();
        s16 samples[4096];
        for (int n; sound && (n = nds->SPU.ReadOutput(samples, 2048)) > 0;) fwrite(samples, 4, n, sound);
        if (frame % every == every - 1)
        {
            char name[64];
            snprintf(name, sizeof name, "/%05ld.ppm", frame + 1);
            WritePicture(*nds, out + name);
        }
        if (u32 parameter; game::ResetWanted(parameter)) boot(parameter);
        if (!game::Stopped().empty()) { fprintf(stderr, "stopped at frame %ld\n", frame); break; }
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    const game::Counters& c = game::GetCounters();
    fprintf(stderr, "%ld frames in %.2f s (%.0f a second); per frame: %.0f switches, %.0f reads, %.0f writes, %.0f copies, %.1f faults\n",
            frames, seconds, frames / seconds, c.switches / (double)frames, c.reads / (double)frames, c.writes / (double)frames,
            c.copies / (double)frames, c.faults / (double)frames);
    fprintf(stderr, "faults: %s\n", game::FaultPlaces(20).c_str());
    if (sound) fclose(sound);
    fflush(stderr);
    _Exit(0);
}
