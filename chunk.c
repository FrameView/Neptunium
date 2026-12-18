#include <stdlib.h>

#include "chunk.h"
#include "memory.h"


void initChunk(CK* ck) {
    ck->count = 0;
    ck->capacity = 0;
    ck->code = NULL;
    ck->lines = NULL;
    initValueArray(&ck->constants);
}

void freeChunk(CK* ck) {
    FREE_ARRAY(uint8_t, ck->code, ck->capacity);
    FREE_ARRAY(int, ck->lines, ck->capacity);
    freeValueArray(&ck->constants);
    initChunk(ck);
}

void writeChunk(CK* ck, uint8_t byte, int line) {
    if (ck->capacity < ck->count + 1) {
        int oldCapacity = ck->capacity;
        ck->capacity = GROW_CAPACITY(oldCapacity);
        ck->code = GROW_ARRAY(uint8_t, ck->code, oldCapacity, ck->capacity);
        ck->lines = GROW_ARRAY(int, ck->lines, oldCapacity, ck->capacity);
    }

    ck->code[ck->count] = byte;
    ck->lines[ck->count] = line;
    ck->count++;
}

int addConstant(CK* ck, Value val) {
    writeValueArray(&ck->constants, val);
    return ck->constants.count - 1;
}