#include <stdio.h>

#include "debug.h"

void disassembleChunk(Chunk* chk, const char* name) {
    printf("== %s ==\n", name);

    for (int offset = 0; offset < chk->count;) {
        offset = disassembleInstruction(chk, offset);
    }
}

static int constantInstruction(const char* name, Chunk* chk, int offset) {
    uint8_t constant = chk->code[offset + 1];
    printf("%-16s %4d '", name, constant);
    printValue(chk->constants.values[constant]);
    printf("'\n");
    return offset + 2;
}

static int simpleInstruction(const char* name, int offset) {
    printf("%s\n", name);
    return offset + 1;
}

int disassembleInstruction(Chunk* chk, int offset) {
    printf("%04d ", offset);
    if (offset > 0 && chk->lines[offset] == chk->lines[offset - 1]) {
        printf("   | ");
    } else {
        printf("%4d ", chk->lines[offset]);
    }

    uint8_t instruction = chk->code[offset];
    switch (instruction) {
        case OP_CST:
            return constantInstruction("OP_CST", chk, offset);
        case OP_NLL:
            return simpleInstruction("OP_NLL", offset);
        case OP_TRU:
            return simpleInstruction("OP_TRU", offset);
        case OP_FLS:
            return simpleInstruction("OP_FLS", offset);
        case OP_EQL:
            return simpleInstruction("OP_EQL", offset);
        case OP_GTR:
            return simpleInstruction("OP_GTR", offset);
        case OP_LSS:
            return simpleInstruction("OP_LSS", offset);
        case OP_ADD:
            return simpleInstruction("OP_ADD", offset);
        case OP_SUB:
            return simpleInstruction("OP_SUB", offset);
        case OP_MUL:
            return simpleInstruction("OP_MUL", offset);
        case OP_DIV:
            return simpleInstruction("OP_DIV", offset);    
        case OP_NOT:
            return simpleInstruction("OP_NOT", offset);
        case OP_NEG:
            return simpleInstruction("OP_NEG", offset);
        case OP_RET:
            return simpleInstruction("OP_RET", offset);
        default:
            printf("Unknown opcode %d\n", instruction);
            return offset + 1;  
    }
}