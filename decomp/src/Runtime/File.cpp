#include "Runtime/Stdio.hpp"

int __flush_all()
{
    int result = 0;
    for (s32 i = 0; i < FILE_COUNT; i++) {
        FILE* file = &__files[i];
        if (file->kind != FILE_CLOSED && fflush(file) != 0)
            result = END_OF_FILE;
    }
    return result;
}

// Writes what is in the buffer. The number of bytes goes to length if that isn't NULL.
s32 __flush_buffer(FILE* file, u32* length)
{
    if (file->next != file->buffer) {
        file->length = file->next - file->buffer;
        if (!file->isBinary)
            __convert_from_newlines(file->buffer, &file->length);
        s32 error = file->write(file->handle, file->buffer, &file->length, file->argument);
        if (length != NULL)
            *length = file->length;
        if (error != 0)
            return error;
        file->position += file->length;
    }
    __prep_buffer(file);
    return 0;
}

void __prep_buffer(FILE* file)
{
    file->next = file->buffer;
    file->length = file->bufferSize;
    file->length -= file->position & file->alignment;
    file->bufferPosition = file->position;
}

// Line ends are one character here, as in the program.
void __convert_from_newlines(char* buffer, u32* length)
{
}

int fflush(FILE* file)
{
    if (file == NULL)
        return __flush_all();
    if (file->hasError || file->kind == FILE_CLOSED)
        return END_OF_FILE;
    if (file->ioMode == FILE_READ)
        return 0;

    if (file->state >= FILE_REREADING)
        file->state = FILE_READING;
    if (file->state == FILE_READING)
        file->length = 0;
    if (file->state != FILE_WRITING) {
        file->state = FILE_NEUTRAL;
        return 0;
    }

    if (__flush_buffer(file, NULL) != 0) {
        file->hasError = true;
        file->length = 0;
        return END_OF_FILE;
    }
    file->state = FILE_NEUTRAL;
    file->position = 0;
    file->length = 0;
    return 0;
}
