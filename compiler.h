#ifndef np_compiler_h
#define np_compiler_h

#include "vm.h"
#include "scanner.h"

typedef struct {
    Token current;
    Token previous;
    bool hadError;
    bool panicMode;
} Parser;

typedef enum {
    PRC_NONE,
    PRC_ASSIGNMENT,  // =
    PRC_OR,          // or
    PRC_AND,         // and
    PRC_EQUALITY,    // == !=
    PRC_COMPARISON,  // < > <= >=
    PRC_TERM,        // + -
    PRC_FACTOR,      // * /
    PRC_UNARY,       // ! -
    PRC_CALL,        // . ()
    PRC_PRIMARY
} Precedence;

typedef void (*ParseFn)(VM* vm, Scanner* snr, Parser* psr);

typedef struct {
    ParseFn prefix;
    ParseFn infix;
    Precedence prc;
} ParseRule;

bool compile(VM* vm, Chunk* chk, const char* src);

#endif