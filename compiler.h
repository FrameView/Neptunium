#ifndef np_compiler_h
#define np_compiler_h

#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "vm.h"
#include "scanner.h"
#include "chunk.h"

typedef struct {
    Token current;
    Token previous;
    bool hadError;
    bool panicMode;
} Parser;

bool compile(Chunk* chk, const char* src);

#endif