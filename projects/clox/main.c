#include "chunk.h"
#include "debug.h"
#include "vm.h"

int main(int argc, const char *argv[]) {
  vm_init();

  Chunk chunk;
  chunk_init(&chunk);
  int constant = chunk_add_constant(&chunk, 1.2);
  chunk_write(&chunk, OP_CONSTANT, 123);
  chunk_write(&chunk, constant, 123);
  chunk_write(&chunk, OP_NEGATE, 123);
  chunk_write(&chunk, OP_RETURN, 123);
  debug_disassemble_chunk(&chunk, "test chunk");
  vm_interpret(&chunk);
  vm_free();
  chunk_free(&chunk);
  return 0;
}
