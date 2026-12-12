#ifndef ri_CLOX_COMPILER_H
#define ri_CLOX_COMPILER_H

#include "vm.h"

bool compiler_compile(const char *source, Chunk *chunk);

#endif
