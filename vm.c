#include "vm.h"

static void resetStack(VM* vm) {
    vm->stackTop = vm->stack;
}

void initVirtualMachine(VM* vm) {
    resetStack(vm);
}

void freeVirtualMachine(VM* vm) {
    
}

static InterpretResult run(VM* vm) {
    #define READ_BYTE() (*vm->ip++)
    #define READ_CONSTANT() (vm->chk->constants.values[READ_BYTE()])
    #define BINARY_OP(op) \
            do { \
                double b = pop(vm); \
                double a = pop(vm); \
                push(vm, a op b); \
            } while(false)

    for (;;) {
        #ifdef DEBUG_TRACE_EXECUTION
            printf("          ");
            for (Value* slot = vm->stack; slot < vm->stackTop; slot++) {
                printf("[ ");
                printValue(*slot);
                printf(" ]");
            }
            printf("\n");
            disassembleInstruction(vm->chk, (int)(vm->ip - vm->chk->code));
        #endif    

        uint8_t instruction;
        switch (instruction = READ_BYTE()) {
            case OP_CST: 
                Value constant = READ_CONSTANT();
                push(vm, constant);
                break;
            case OP_ADD: BINARY_OP(+); break;
            case OP_SUB: BINARY_OP(-); break;
            case OP_MUL: BINARY_OP(*); break;
            case OP_DIV: BINARY_OP(/); break;
            case OP_NEG: push(vm, -pop(vm)); break;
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

InterpretResult interpret(VM* vm, const char* src) {
    Chunk chk;
    initChunk(&chk);

    if (!compile(&chk, src)) {
        freeChunk(&chk);
        return INTERPRET_COMPILE_ERROR;
    }

    vm->chk = &chk;
    vm->ip = vm->chk->code;

    InterpretResult result = run(vm);

    freeChunk(&chk);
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