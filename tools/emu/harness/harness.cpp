// Arnés sin pantalla de melonDS (BIOS libre) para medir el NSMB original.
// Uso: harness ROM script.txt   (comandos: run n | press KEY [n] | hold KEY | release KEY | touch x y [n]
//   | poke hexaddr hexval [bytes] | peek hexaddr [bytes] | shot file.ppm | save f | load f | log f hexaddr nwords n)
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <mutex>
#include <semaphore>
#include <memory>
#include "NDS.h"
#include "NDSCart.h"
#include "Platform.h"
#include "Savestate.h"
#include "GPU.h"
#include "Args.h"
#include "SPI_Firmware.h"
using namespace melonDS;
namespace melonDS { extern u32 HookAddr9; extern void (*HookFn9)(ARM*); }
static FILE* g_sefile = nullptr; static long* g_frame = nullptr;
static int g_rh_reg = -1, g_rh_reg2 = -1; static u32 g_rh_val = 0, g_rh_val2 = 0;
// reghook: al pasar por la dirección, escribe un registro (o solo lo anota si REG = -1)
static void reg_hook(ARM* a) { fprintf(stderr, "H %ld %08x %08x %08x %08x\n", g_frame ? *g_frame : -1, a->R[0], a->R[1], a->R[2], a->R[3]);
  if (g_rh_reg >= 0) a->R[g_rh_reg] = g_rh_val; if (g_rh_reg2 >= 0) a->R[g_rh_reg2] = g_rh_val2; }
static void se_hook(ARM* a) { if (g_sefile) fprintf(g_sefile, "%ld %d %d\n", *g_frame, (int)a->R[0], (int)a->R[1]); }
namespace melonDS::Platform {
struct FileHandle { FILE* f; };
void SignalStop(StopReason, void*) {}
std::string GetLocalFilePath(const std::string& n) { return n; }
FileHandle* OpenFile(const std::string& p, FileMode m) {
  const char* mode = (m & FileMode::Write) ? ((m & FileMode::Read) ? "r+b" : "wb") : "rb";
  FILE* f = fopen(p.c_str(), mode); if (!f) return nullptr; return new FileHandle{f}; }
FileHandle* OpenLocalFile(const std::string& p, FileMode m) { return OpenFile(p, m); }
bool FileExists(const std::string& n) { FILE* f = fopen(n.c_str(), "rb"); if (f) fclose(f); return f; }
bool LocalFileExists(const std::string& n) { return FileExists(n); }
bool CheckFileWritable(const std::string&) { return false; }
bool CheckLocalFileWritable(const std::string&) { return false; }
bool CloseFile(FileHandle* h) { if (h) { fclose(h->f); delete h; } return true; }
bool IsEndOfFile(FileHandle* h) { return feof(h->f); }
bool FileReadLine(char* s, int c, FileHandle* h) { return fgets(s, c, h->f); }
u64 FilePosition(FileHandle* h) { return ftell(h->f); }
bool FileSeek(FileHandle* h, s64 o, FileSeekOrigin w) { return fseek(h->f, o, w == FileSeekOrigin::Start ? SEEK_SET : w == FileSeekOrigin::Current ? SEEK_CUR : SEEK_END) == 0; }
void FileRewind(FileHandle* h) { rewind(h->f); }
u64 FileRead(void* d, u64 s, u64 c, FileHandle* h) { return fread(d, s, c, h->f); }
bool FileFlush(FileHandle* h) { return fflush(h->f) == 0; }
u64 FileWrite(const void* d, u64 s, u64 c, FileHandle* h) { return fwrite(d, s, c, h->f); }
u64 FileWriteFormatted(FileHandle*, const char*, ...) { return 0; }
u64 FileLength(FileHandle* h) { long p = ftell(h->f); fseek(h->f, 0, SEEK_END); long l = ftell(h->f); fseek(h->f, p, SEEK_SET); return l; }
void Log(LogLevel, const char*, ...) {}
struct Thread { std::thread t; };
Thread* Thread_Create(std::function<void()> f) { return new Thread{std::thread(f)}; }
void Thread_Free(Thread* t) { if (t->t.joinable()) t->t.join(); delete t; }
void Thread_Wait(Thread* t) { if (t->t.joinable()) t->t.join(); }
struct Semaphore { std::counting_semaphore<1024> s{0}; };
Semaphore* Semaphore_Create() { return new Semaphore; }
void Semaphore_Free(Semaphore* s) { delete s; }
void Semaphore_Reset(Semaphore* s) { while (s->s.try_acquire()) {} }
void Semaphore_Wait(Semaphore* s) { s->s.acquire(); }
bool Semaphore_TryWait(Semaphore* s, int ms) { return ms ? s->s.try_acquire_for(std::chrono::milliseconds(ms)) : s->s.try_acquire(); }
void Semaphore_Post(Semaphore* s, int c) { s->s.release(c); }
struct Mutex { std::mutex m; };
Mutex* Mutex_Create() { return new Mutex; }
void Mutex_Free(Mutex* m) { delete m; }
void Mutex_Lock(Mutex* m) { m->m.lock(); }
void Mutex_Unlock(Mutex* m) { m->m.unlock(); }
bool Mutex_TryLock(Mutex* m) { return m->m.try_lock(); }
void Sleep(u64 u) { std::this_thread::sleep_for(std::chrono::microseconds(u)); }
u64 GetMSCount() { return 0; }
u64 GetUSCount() { return 0; }
void WriteNDSSave(const u8*, u32, u32, u32, void*) {}
void WriteGBASave(const u8*, u32, u32, u32, void*) {}
void WriteFirmware(const Firmware&, u32, u32, void*) {}
void WriteDateTime(int, int, int, int, int, int, void*) {}
void MP_Begin(void*) {} void MP_End(void*) {}
int MP_SendPacket(u8*, int, u64, void*) { return 0; }
int MP_RecvPacket(u8*, u64*, void*) { return 0; }
int MP_SendCmd(u8*, int, u64, void*) { return 0; }
int MP_SendReply(u8*, int, u64, u16, void*) { return 0; }
int MP_SendAck(u8*, int, u64, void*) { return 0; }
int MP_RecvHostPacket(u8*, u64*, void*) { return 0; }
u16 MP_RecvReplies(u8*, u64, u16, void*) { return 0; }
int Net_SendPacket(u8*, int, void*) { return 0; }
int Net_RecvPacket(u8*, void*) { return 0; }
void Camera_Start(int, void*) {} void Camera_Stop(int, void*) {}
void Camera_CaptureFrame(int, u32*, int, int, bool, void*) {}
void Mic_Start(void*) {} void Mic_Stop(void*) {}
int Mic_ReadInput(s16* d, int n, void*) { memset(d, 0, n * 2); return n; }
AACDecoder* AAC_Init() { return nullptr; }
void AAC_DeInit(AACDecoder*) {}
bool AAC_Configure(AACDecoder*, int, int) { return false; }
bool AAC_DecodeFrame(AACDecoder*, const void*, int, void*, int) { return false; }
bool Addon_KeyDown(KeyType, void*) { return false; }
void Addon_RumbleStart(u32, void*) {} void Addon_RumbleStop(void*) {}
float Addon_MotionQuery(MotionQueryType, void*) { return 0; }
DynamicLibrary* DynamicLibrary_Load(const char*) { return nullptr; }
void DynamicLibrary_Unload(DynamicLibrary*) {}
void* DynamicLibrary_LoadFunction(DynamicLibrary*, const char*) { return nullptr; }
}

static u32 keybit(const std::string& k) {
  static const char* n[] = {"A","B","SELECT","START","RIGHT","LEFT","UP","DOWN","R","L","X","Y"};
  for (int i = 0; i < 12; i++) if (k == n[i]) return 1u << i; return 0; }

int main(int argc, char** argv) {
  if (argc < 3) return 1;
  std::ifstream rf(argv[1], std::ios::binary); std::vector<char> rom((std::istreambuf_iterator<char>(rf)), {});
  auto buf = std::make_unique<u8[]>(rom.size()); memcpy(buf.get(), rom.data(), rom.size());
  NDSArgs args; args.JIT = std::nullopt;
  auto nds = std::make_unique<NDS>(std::move(args));
  auto cart = NDSCart::ParseROM(std::move(buf), rom.size());
  if (!cart) { fprintf(stderr, "ROM invalida\n"); return 2; }
  nds->SetNDSCart(std::move(cart));
  nds->Reset();
  if (nds->NeedsDirectBoot()) nds->SetupDirectBoot(argv[1]);
  nds->Start();
  u32 held = 0; int tx = -1, ty = -1; long frame = 0;
  auto apply = [&] { nds->SetKeyMask(~held); if (tx >= 0) nds->TouchScreen(tx, ty); else nds->ReleaseScreen(); };
  auto step = [&](int n) { for (int i = 0; i < n; i++) { apply(); nds->RunFrame(); frame++; } };
  std::ifstream sf(argv[2]); std::string line;
  while (std::getline(sf, line)) {
    std::istringstream ss(line); std::string c; ss >> c; if (c.empty() || c[0] == '#') continue;
    if (c == "run") { int n; ss >> n; step(n); }
    else if (c == "press") { std::string k; int n = 6; ss >> k >> n; held |= keybit(k); step(n); held &= ~keybit(k); }
    else if (c == "hold") { std::string k; ss >> k; held |= keybit(k); }
    else if (c == "release") { std::string k; ss >> k; held &= ~keybit(k); }
    else if (c == "touch") { int n = 6; ss >> tx >> ty >> n; step(n); tx = ty = -1; }
    else if (c == "poke") { std::string a, v; int b = 4; ss >> a >> v >> b; u32 ad = strtoul(a.c_str(), 0, 16), val = strtoul(v.c_str(), 0, 16);
      if (b == 4) nds->ARM9Write32(ad, val); else if (b == 2) nds->ARM9Write16(ad, val); else nds->ARM9Write8(ad, val); }
    else if (c == "peek") { std::string a; int b = 4; ss >> a >> b; u32 ad = strtoul(a.c_str(), 0, 16);
      u32 v = b == 4 ? nds->ARM9Read32(ad) : b == 2 ? nds->ARM9Read16(ad) : nds->ARM9Read8(ad); fprintf(stderr, "%08x\n", v); }
    else if (c == "polys") { std::string f; ss >> f; FILE* o = fopen(f.c_str(), "w");   // polígonos 3D: texparam, paleta y vértices en pantalla
      auto& g3 = nds->GPU.GPU3D;
      for (u32 i = 0; i < g3.RenderNumPolygons; i++) { auto* p = g3.RenderPolygonRAM[i]; fprintf(o, "%08x %08x", p->TexParam, p->TexPalette);
        for (u32 v = 0; v < p->NumVertices; v++) fprintf(o, " %d,%d", p->Vertices[v]->FinalPosition[0], p->Vertices[v]->FinalPosition[1]); fprintf(o, "\n"); }
      fclose(o); }
    else if (c == "vram") { std::string f; ss >> f; FILE* o = fopen(f.c_str(), "wb");   // texturas 3D (512 KB) + paletas (128 KB)
      for (u32 i = 0; i < 0x80000; i += 4) { u32 v = nds->GPU.ReadVRAMFlat_Texture<u32>(i); fwrite(&v, 4, 1, o); }
      for (u32 i = 0; i < 0x20000; i += 4) { u32 v = nds->GPU.ReadVRAMFlat_TexPal<u32>(i); fwrite(&v, 4, 1, o); } fclose(o); }
    else if (c == "dump") { std::string f, a; u32 len; ss >> f >> a >> len; u32 ad = strtoul(a.c_str(), 0, 16); FILE* o = fopen(f.c_str(), "wb");
      for (u32 i = 0; i < len; i += 4) { u32 v = nds->ARM9Read32(ad + i); fwrite(&v, 4, 1, o); } fclose(o); }
    else if (c == "until") { std::string a, v; int mx = 5000; ss >> a >> v >> mx; u32 ad = strtoul(a.c_str(), 0, 16), val = strtoul(v.c_str(), 0, 16);
      int n = 0; while (nds->ARM9Read32(ad) != val && n++ < mx) step(1); fprintf(stderr, "until %d\n", n); }
    else if (c == "peekt") { // peekt ETIQUETA dirección: "ETIQUETA fotograma valor" (32 bits)
      std::string lab; u32 a; ss >> lab >> std::hex >> a;
      fprintf(stderr, "%s %ld %08x\n", lab.c_str(), frame, nds->ARM9Read32(a));
    }
    else if (c == "objs") { // objs : objetos del juego (base con autorreferencias en +0x24 y +0x30)
      // una línea "O frame uid clase ajustes x y" (x, y en píxeles, y hacia abajo) por objeto
      for (u32 a = 0x2000000; a < 0x23E0000; a += 4) {
        if (nds->ARM9Read32(a + 0x24) != a || nds->ARM9Read32(a + 0x30) != a) continue;
        s32 x = (s32)nds->ARM9Read32(a + 0x60), y = (s32)nds->ARM9Read32(a + 0x64);
        // +0x3F4: función de estado actual (updateFunction de los StageEntity, ver NSMB-Code-Reference)
        // +0xA0/+0xA4: rotación (S16Vec3 x,y | z,pad) — StageEntity::rotation (0x9C real)
        fprintf(stderr, "O %ld %u %u %08x %.3f %.3f %08x %08x %08x %08x\n", frame, nds->ARM9Read32(a + 4), nds->ARM9Read32(a + 0xc) & 0xffff,
                nds->ARM9Read32(a + 8), x / 4096.0, -y / 4096.0, nds->ARM9Read32(a + 0x3f4), nds->ARM9Read32(a + 0xa0), nds->ARM9Read32(a + 0xa4), a);
      }
    }
    else if (c == "frame") { fprintf(stderr, "%ld\n", frame); }
    else if (c == "shot") { std::string f; ss >> f; void* t; void* b; if (nds->GPU.GetFramebuffers(&t, &b) && t) {
        FILE* o = fopen(f.c_str(), "wb"); fprintf(o, "P6\n256 384\n255\n");
        for (int s = 0; s < 2; s++) { u32* p = (u32*)(s ? b : t); for (int i = 0; i < 256 * 192; i++) { u32 v = p[i]; unsigned char px[3] = {(unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v}; fwrite(px, 1, 3, o); } }
        fclose(o); } else fprintf(stderr, "sin framebuffer\n"); }
    else if (c == "save") { std::string f; ss >> f; Savestate st; nds->DoSavestate(&st); FILE* o = fopen(f.c_str(), "wb"); fwrite(st.Buffer(), 1, st.Length(), o); fclose(o); }
    else if (c == "load") { std::string f; ss >> f; std::ifstream i(f, std::ios::binary); std::vector<char> d((std::istreambuf_iterator<char>(i)), {}); Savestate st(d.data(), d.size(), false); nds->DoSavestate(&st); }
    else if (c == "reghook") { // reghook DIRECCIÓN REG VALOR [REG2 VALOR2] (hex): fuerza registros al pasar por DIRECCIÓN; REG -1 = solo anota
      std::string a, v, v2; g_rh_reg2 = -1; ss >> a >> g_rh_reg >> v; if (ss >> g_rh_reg2 >> v2) g_rh_val2 = strtoul(v2.c_str(), 0, 16); else g_rh_reg2 = -1; HookAddr9 = strtoul(a.c_str(), 0, 16); g_rh_val = strtoul(v.c_str(), 0, 16); g_frame = &frame; HookFn9 = reg_hook; }
    else if (c == "sehook") { // sehook fichero : cada efecto de sonido (playSFX interno 0204E2F8) -> "fotograma r0 r1"
      std::string f; ss >> f; g_sefile = fopen(f.c_str(), "a"); g_frame = &frame; HookAddr9 = 0x0204E2F8; HookFn9 = se_hook; }
    else if (c == "log") { // log fichero hexaddr nwords nframes : una línea por fotograma con n palabras
      std::string f, a; int nw, nf; ss >> f >> a >> nw >> nf; u32 ad = strtoul(a.c_str(), 0, 16); FILE* o = fopen(f.c_str(), "a"); static std::map<std::string,int> cnt;
      for (int i = 0; i < nf; i++) { step(1); fprintf(o, "%d", ++cnt[f]); for (int w = 0; w < nw; w++) fprintf(o, " %x", nds->ARM9Read32(ad + 4 * w)); fprintf(o, "\n"); } fclose(o); }
  }
  return 0;
}
