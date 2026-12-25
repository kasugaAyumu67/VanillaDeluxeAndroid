#pragma once

// Files of the compiler's C library. The game never opens one: there are only the three standard ones, and they go to a debugger.
#include "Types.hpp"

enum FileIoMode { FILE_READ = 1, FILE_WRITE = 2 };
enum FileKind { FILE_CLOSED = 0, FILE_CONSOLE = 2 };
enum FileState { FILE_NEUTRAL, FILE_WRITING, FILE_READING, FILE_REREADING };    // the last: characters were given back

// Move size bytes and put what was moved there; 0 if it worked.
typedef s32 (*FileMoveFunc)(u32 handle, char* buffer, u32* size, void* argument);
typedef s32 (*FileCloseFunc)(u32 handle);

struct FILE {
    u32 handle;
    u32 unkMode0 : 2;
    u32 ioMode : 3;         // FileIoMode
    u32 bufferMode : 2;     // 0 for none, 1 for lines
    u32 kind : 3;           // FileKind
    u32 unkMode10 : 2;
    u32 isBinary : 1;       // line ends stay as they are
    u32 : 19;
    u32 state : 3;          // FileState and more for characters that were given back
    u32 unkState3 : 29;
    u8 unkC;
    u8 hasError;
    u8 unkE[10];
    u32 position;           // in the file, of the buffer's start
    char* buffer;
    u32 bufferSize;
    char* next;             // in the buffer
    u32 length;             // of what is left in the buffer, or to write
    u32 alignment;          // a mask: the buffer ends at a multiple of this in the file
    u32 unk30;
    u32 bufferPosition;     // in the file
    u32 unk38;
    FileMoveFunc read;
    FileMoveFunc write;
    FileCloseFunc close;
    void* argument;
};
CHECK_SIZEOF(FILE, 0x4C);

const s32 FILE_COUNT = 3;
const s32 END_OF_FILE = -1;

extern "C" {
extern FILE __files[FILE_COUNT];    // stdin, stdout and stderr

int fflush(FILE* file);             // of all with NULL
int __flush_all();
s32 __flush_buffer(FILE* file, u32* length);
void __prep_buffer(FILE* file);
void __convert_from_newlines(char* buffer, u32* length);

s32 __read_console(u32 handle, char* buffer, u32* size, void* argument);
s32 __write_console(u32 handle, char* buffer, u32* size, void* argument);
s32 __close_console(u32 handle);

// A character to or from the debugger.
void sys_writec(const char* character);
int sys_readc();
}
