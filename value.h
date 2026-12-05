#ifndef np_value_h
#define np_value_h

#include <stdio.h>

#include "common.h"
#include "memory.h"

typedef double Value;

typedef struct {
    int count;
    int capacity;
    Value* values;
} ValueArray;

void initValueArray(ValueArray* arr);
void freeValueArray(ValueArray* arr);
void writeValueArray(ValueArray* arr, Value val);
void printValue(Value val);

#endif