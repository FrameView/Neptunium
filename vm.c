#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "compiler.h"
#include "debug.h"
#include "object.h"

static void resetStack(VM* vm) {
    vm->stackTop = vm->stack;
}

static void runtimeError(VM* vm, const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    fputs("\n", stderr);

    size_t instruction = vm->ip - vm->ck->code - 1;
    int line = vm->ck->lines[instruction];
    fprintf(stderr, "[line %d] in script\n", line);
    resetStack(vm);
}

void initVirtualMachine(VM* vm) {
    resetStack(vm);
    vm->objects = NULL;
    initHashTable(&vm->strings);
}

void freeVirtualMachine(VM* vm) {
    freeHashTable(&vm->strings);
    freeObjects(vm);
}

static Value peek(VM* vm, int distance) {
    return vm->stackTop[-1 - distance];
}

static bool isFalsey(Value val) {
    return IS_NULL(val) || (IS_BOOL(val) && !AS_BOOL(val));
}

static void concatenate(VM* vm) {
    ObjString* b = AS_STRING(pop(vm));
    ObjString* a = AS_STRING(pop(vm));

    int length = a->length + b->length;
    char* chars = ALLOCATE(char, length + 1);
    memcpy(chars, a->chars, a->length);
    memcpy(chars + a->length, b->chars, b->length);
    chars[length] = '\0';

    ObjString* result = takeString(vm, chars, length);
    push(vm, OBJECT_VAL(result));
}

static InterpretResult run(VM* vm) {
    #define READ_BYTE() (*vm->ip++)
    #define READ_CONSTANT() (vm->ck->constants.values[READ_BYTE()])
    #define BINARY_OP(valueType, op) \
            do { \
                if (!IS_NUMBER(peek(vm, 0)) || !IS_NUMBER(peek(vm, 1))) { \
                    runtimeError(vm, "Operands must be numbers."); \
                    return INTERPRET_RUNTIME_ERROR; \
                } \
                double b = AS_NUMBER(pop(vm)); \
                double a = AS_NUMBER(pop(vm)); \
                push(vm, valueType(a op b)); \
            } while (false)

    for (;;) {
        #ifdef DEBUG_TRACE_EXECUTION
            printf("          ");
            for (Value* slot = vm->stack; slot < vm->stackTop; slot++) {
                printf("[ ");
                printValue(*slot);
                printf(" ]");
            }
            printf("\n");
            disassembleInstruction(vm->ck, (int)(vm->ip - vm->ck->code));
        #endif    

        uint8_t instruction;
        switch (instruction = READ_BYTE()) {
            case OP_CST: 
                Value constant = READ_CONSTANT();
                push(vm, constant);
                break;
            case OP_NLL: push(vm, NULL_VAL);        break;
            case OP_TRU: push(vm, BOOL_VAL(true));  break;
            case OP_FLS: push(vm, BOOL_VAL(false)); break;
            case OP_EQL: 
                Value b = pop(vm);
                Value a = pop(vm);
                push(vm, BOOL_VAL(valuesEqual(a, b)));
                break;
            case OP_GTR: BINARY_OP(BOOL_VAL,   >);  break;
            case OP_LSS: BINARY_OP(BOOL_VAL,   <);  break;
            case OP_ADD: 
                if (IS_STRING(peek(vm, 0)) && IS_STRING(peek(vm, 1))) {
                    concatenate(vm);
                } else if (IS_NUMBER(peek(vm, 0)) && IS_NUMBER(peek(vm, 1))) {
                    double b = AS_NUMBER(pop(vm));
                    double a = AS_NUMBER(pop(vm));
                    push(vm, NUMBER_VAL(a + b));
                } else {
                    runtimeError(vm, "Operands must be two numbers or two strings.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                break;
            case OP_SUB: BINARY_OP(NUMBER_VAL, -);  break;
            case OP_MUL: BINARY_OP(NUMBER_VAL, *);  break;
            case OP_DIV: BINARY_OP(NUMBER_VAL, /);  break;
            case OP_NOT:
                push(vm, BOOL_VAL(isFalsey(pop(vm))));
                break;
            case OP_NEG:
                if (!IS_NUMBER(peek(vm, 0))) {
                    runtimeError(vm, "Operand must be a number.");
                    return INTERPRET_RUNTIME_ERROR;
                }
                push(vm, NUMBER_VAL(-AS_NUMBER(pop(vm))));
                break;
            case OP_RET: 
                printValue(pop(vm));
                printf("\n");
                return INTERPRET_OK;
        }
    }

    #undef READ_BYTE
    #undef READ_CONSTANT
    #undef BINARY_OP
}

InterpretResult interpret(VM* vm, const char* source) {
    CK ck;
    initChunk(&ck);

    if (!compile(vm, &ck, source)) {
        freeChunk(&ck);
        return INTERPRET_COMPILE_ERROR;
    }

    vm->ck = &ck;
    vm->ip = vm->ck->code;

    InterpretResult result = run(vm);

    freeChunk(&ck);
    return result;
}

void push(VM* vm, Value val) {
    *vm->stackTop = val;
    vm->stackTop++;
}

Value pop(VM* vm) {
    vm->stackTop--;
    return *vm->stackTop;
}