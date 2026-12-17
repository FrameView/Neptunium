#include <stdlib.h>

#include "chunk.h"
#include "memory.h"


void initChunk(Chunk* chk) {
    chk->count = 0;
    chk->capacity = 0;
    chk->code = NULL;
    chk->lines = NULL;
    initValueArray(&chk->constants);
}

void freeChunk(Chunk* chk) {
    FREE_ARRAY(uint8_t, chk->code, chk->capacity);
    FREE_ARRAY(int, chk->lines, chk->capacity);
    freeValueArray(&chk->constants);
    initChunk(chk);
}

void writeChunk(Chunk* chk, uint8_t byte, int line) {
    if (chk->capacity < chk->count + 1) {
        int oldCapacity = chk->capacity;
        chk->capacity = GROW_CAPACITY(oldCapacity);
        chk->code = GROW_ARRAY(uint8_t, chk->code, oldCapacity, chk->capacity);
        chk->lines = GROW_ARRAY(int, chk->lines, oldCapacity, chk->capacity);
    }

    chk->code[chk->count] = byte;
    chk->lines[chk->count] = line;
    chk->count++;
}

int addConstant(Chunk* chk, Value val) {
    writeValueArray(&chk->constants, val);
    return chk->constants.count - 1;
}