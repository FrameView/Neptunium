#ifndef islet_chunk_h
#define islet_chunk_h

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
} CK;

void initChunk(CK* ck);
void freeChunk(CK* ck);
void writeChunk(CK* ck, uint8_t byte, int line);
int addConstant(CK* ck, Value val);

#endif