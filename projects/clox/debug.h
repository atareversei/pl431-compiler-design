#ifndef ri_RLOX_DEBUG_H
#define ri_RLOX_DEBUG_H

#include "chunk.h"

void debug_disassemble_chunk(Chunk *chunk, const char *name);
int debug_disassemble_instruction(Chunk *chunk, int offset);

#endif
