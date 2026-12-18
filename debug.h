#ifndef np_debug_h
#define np_debug_h

#include "chunk.h"

void disassembleChunk(CK* ck, const char* name);
int disassembleInstruction(CK* ck, int offset);

#endif