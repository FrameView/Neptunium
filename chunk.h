#ifndef np_chunk_h
#define np_chunk_h

#include <stdlib.h>

#include "common.h"
#include "memory.h"
#include "value.h"

typedef enum {
    OP_CST,
    OP_NLL,
    OP_TRU,
    OP_FLS,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_NEG,
    OP_RET,
} OpCode;

typedef struct {
    int count;
    int capacity;
    uint8_t* code;
    int* lines;
    ValueArray constants;
} Chunk;

void initChunk(Chunk* chk);
void freeChunk(Chunk* chk);
void writeChunk(Chunk* chk, uint8_t byte, int line);
int addConstant(Chunk* chk, Value val);

#endif