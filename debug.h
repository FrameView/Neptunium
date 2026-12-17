#ifndef np_debug_h
#define np_debug_h

#include "chunk.h"

void disassembleChunk(Chunk* chk, const char* name);
int disassembleInstruction(Chunk* chk, int offset);

#endif