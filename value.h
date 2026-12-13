#ifndef np_value_h
#define np_value_h

#include <stdio.h>

#include "common.h"
#include "memory.h"

typedef enum {
    VAL_BOOL,
    VAL_NULL, 
    VAL_NUMBER,
} ValueType;

typedef struct {
    ValueType type;//4 bytes
    //4 bytes padding
    union {
        bool boolean;//1 byte
        double number;//8 bytes
    } as; 
    //7 bytes padding if boolean
} Value;//16 bytes each

#define IS_BOOL(value)    ((value).type == VAL_BOOL)
#define IS_NULL(value)    ((value).type == VAL_NULL)
#define IS_NUMBER(value)  ((value).type == VAL_NUMBER)

#define AS_BOOL(value)    ((value).as.boolean)
#define AS_NUMBER(value)  ((value).as.number)

#define BOOL_VAL(value)   ((Value){VAL_BOOL, {.boolean = value}})
#define NULL_VAL          ((Value){VAL_NULL, {.number = 0}})
#define NUMBER_VAL(value) ((Value){VAL_NUMBER, {.number = value}})

typedef struct {
    int count;
    int capacity;
    Value* values;
} ValueArray;

bool valuesEqual(Value a, Value b);
void initValueArray(ValueArray* arr);
void freeValueArray(ValueArray* arr);
void writeValueArray(ValueArray* arr, Value val);
void printValue(Value val);

#endif