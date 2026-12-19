#ifndef islet_debug_h
#define islet_debug_h

#include "chunk.h"

void disassembleChunk(CK* ck, const char* name);
int disassembleInstruction(CK* ck, int offset);

#endif