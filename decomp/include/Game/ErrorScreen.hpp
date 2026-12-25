#pragma once

#include "Nitro/Os.hpp"

// The developers' screen after a fatal error: registers and stack, on both screens. Players only see the picture stand
// still: it appears when L, R, left and A, then B and down, then select and start are held one after the other.
namespace ErrorScreen {

struct ExceptionContext {
    enum { SP = 14, REGISTER_COUNT = 18 };

    u32 registers[REGISTER_COUNT];  // CPSR, R0 to R12, SP, LR, PC + 4, SP of the supervisor mode
    u32 unk48[7];
    u32 spsr;
    u32 cp15;
};

void show();                        // never returns
void update();
void waitVBlank();
void setup();
void clear();
void fill(u32 value, void* to, u32 size);
void printState();
void printStack();
void printMemory(u16* screen, u32 address, u32 size);
bool isMemory(u32 address, u32 size);

// How text looks.
struct TextStyle {
    u16 unk0;
    u16 tileFlags;                  // added to every character: GX_BG_PALETTE
};

// Each character takes one of the background's entries; the font has them by their code.
void printf(const TextStyle* style, u16* screen, const char* format, ...);
void print(const TextStyle* style, u16* screen, const char* text);
void vprintf(u16* screen, u16 tileFlags, const char* format, va_list args);
void print(u16* screen, u16 tileFlags, const char* text);
void printChar(u16* screen, u16 tileFlags, char character);

extern const u8 font[];             // compressed
extern const u16 fontColors[3];     // for the minigames' ListMenuScene
extern const u16 palettes[3][16];
extern const char registerNames[];  // three characters for each

extern u8 step;
extern u32 keys;
extern u16* mainScreen;
extern u16* subScreen;

// What App::exceptionContext doesn't tell; nothing sets these in the game as it was sold.
extern u32 stackPointer;
extern u32 programCounter;
extern const char* assertFile;
extern u32 assertLine;
extern const char* assertMessage;

}
