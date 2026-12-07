#ifndef np_vm_h
#define np_vm_h

#include <stdarg.h>
#include <stdio.h>

#include "common.h"
#include "compiler.h"
#include "debug.h"
#include "chunk.h"
#include "value.h"

#define STACK_MAX 256

typedef struct {
    Chunk* chk;
    uint8_t* ip;
    Value stack[STACK_MAX];
    Value* stackTop;
} VM;

typedef enum {
    INTERPRET_OK,
    INTERPRET_COMPILE_ERROR,
    INTERPRET_RUNTIME_ERROR
} InterpretResult;

void initVirtualMachine(VM* vm);
void freeVirtualMachine(VM* vm);
InterpretResult interpret(VM* vm, const char* src);
void push(VM* vm, Value val);
Value pop(VM* vm);

#endif