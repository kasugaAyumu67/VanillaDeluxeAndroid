// What memory.hpp needs of <stdlib.h>.
#pragma once
#include <stddef.h>
extern "C" { void* malloc(size_t); void free(void*); }
