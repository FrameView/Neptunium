#ifndef np_chunk_h
#define np_chunk_h

#include <stdlib.h>

#include "common.h"
#include "memory.h"
#include "value.h"

typedef enum {
    OP_CST,//constant
    OP_NLL,//null
    OP_TRU,//true
    OP_FLS,//false
    OP_EQL,//equal
    OP_GTR,//greater
    OP_LSS,//less
    OP_ADD,//add
    OP_SUB,//substract
    OP_MUL,//multiply
    OP_DIV,//divide
    OP_NOT,//not
    OP_NEG,//negate
    OP_RET,//return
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