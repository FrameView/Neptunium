#include <stdio.h>
#include <stdlib.h>

#include "compiler.h"
#include "object.h"

#ifdef DEBUG_PRINT_CODE
#include "debug.h"
#endif

//----------------------------------------- CURRENT CHUNK -----------------------------------------
Chunk* compilingChunk;

static Chunk* currentChunk() {
    return compilingChunk;
}
//-------------------------------------------------------------------------------------------------


//----------------------------------------- SYNTAX ERRORS -----------------------------------------
static void errorAt(Parser* psr, Token* tkn, const char* msg) {
    if (psr->panicMode) return;
    psr->panicMode = true;
    fprintf(stderr, "[line %d] Error", tkn->line);

    if (tkn->type == TKN_EOF) {
        fprintf(stderr, " at end");
    } else if (tkn->type == TKN_ERR) {
        
    } else {
        fprintf(stderr, " at '%.*s'", tkn->length, tkn->start);
    }

    fprintf(stderr, ": %s\n", msg);
    psr->hadError = true;
}

static void error(Parser* psr, const char* msg) {
    errorAt(psr, &psr->previous, msg);
}

static void errorAtCurrent(Parser* psr, const char* msg) {
    errorAt(psr, &psr->current, msg);
}
//-------------------------------------------------------------------------------------------------


//---------------------------------------- PARSING TOKENS -----------------------------------------
static void advance(Scanner* snr, Parser* psr) {
    psr->previous = psr->current;

    for (;;) {
        psr->current = scanToken(snr);
        if (psr->current.type != TKN_ERR) break;

        errorAtCurrent(psr, psr->current.start);
    }
}

static void consume(Scanner* snr, Parser* psr, TokenType type, const char* msg) {
    if (psr->current.type == type) {
        advance(snr, psr);
        return;
    }

    errorAtCurrent(psr, msg);
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------- EMITTING BYTECODE ---------------------------------------
static void emitByte(Parser* psr, uint8_t byte) {
    writeChunk(currentChunk(), byte, psr->previous.line);
}

static void emitBytes(Parser* psr, uint8_t b1, uint8_t b2) {
    emitByte(psr, b1);
    emitByte(psr, b2);
}

static void emitReturn(Parser* psr) {
    emitByte(psr, OP_RET);
}

static void endCompiler(Parser* psr) {
    emitReturn(psr);
#ifdef DEBUG_PRINT_CODE
    if (!psr->hadError) {
        disassembleChunk(currentChunk(), "code");
    }
#endif
}
//-------------------------------------------------------------------------------------------------


//-------------------------------------- FORWARD DECLARATIONS -------------------------------------
static ParseRule* getRule(TokenType type);
static void expression(VM* vm, Scanner* snr, Parser* psr);
static void parsePrecedence(VM* vm, Scanner* snr, Parser* psr, Precedence prc);
//-------------------------------------------------------------------------------------------------


//--------------------------------------- PREFIX EXPRESSIONS --------------------------------------
static uint8_t makeConstant(Parser* psr, Value val) {
    int constant = addConstant(currentChunk(), val);
    if (constant > UINT8_MAX) {
        error(psr, "Too many constants in one chunk.");
        return 0;
    }
    return (uint8_t)constant;
}

static void emitConstant(Parser* psr, Value val) {
    emitBytes(psr, OP_CST, makeConstant(psr, val));
}

static void number(VM* vm, Scanner* snr, Parser* psr) {
    double val = strtod(psr->previous.start, NULL);
    emitConstant(psr, NUMBER_VAL(val));
}

static void grouping(VM* vm, Scanner* snr, Parser* psr) {
    expression(vm, snr, psr);
    consume(snr, psr, TKN_RIGHT_PAREN, "Expect ')' after expression.");
}

static void unary(VM* vm, Scanner* snr, Parser* psr) {
    TokenType operatorType = psr->previous.type;

    parsePrecedence(vm, snr, psr, PRC_UNARY);

    switch (operatorType) {
        case TKN_BANG:  emitByte(psr, OP_NOT); break;
        case TKN_MINUS: emitByte(psr, OP_NEG); break;
        default: return; 
    }
}

static void literal(VM* vm, Scanner* snr, Parser* psr) {
    switch (psr->previous.type) {
        case TKN_FALSE: emitByte(psr, OP_FLS); break;
        case TKN_NULL:  emitByte(psr, OP_NLL); break;
        case TKN_TRUE:  emitByte(psr, OP_TRU); break;
        default: return;
    }
}

static void string(VM* vm, Scanner* snr, Parser* psr) {
    emitConstant(psr, OBJECT_VAL(copyString(vm, 
        psr->previous.start + 1, psr->previous.length - 2)));
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------- INFIX EXPRESSIONS ---------------------------------------
static void binary(VM* vm, Scanner* snr, Parser* psr) {
    TokenType operatorType = psr->previous.type;
    ParseRule* rule = getRule(operatorType);
    parsePrecedence(vm, snr, psr, (Precedence)(rule->prc + 1));

    switch (operatorType) {
        case TKN_BANG_EQUAL:    emitBytes(psr, OP_EQL, OP_NOT); break;
        case TKN_EQUAL_EQUAL:   emitByte(psr,  OP_EQL);         break;
        case TKN_GREATER:       emitByte(psr,  OP_GTR);         break;
        case TKN_GREATER_EQUAL: emitBytes(psr, OP_LSS, OP_NOT); break;
        case TKN_LESS:          emitByte(psr,  OP_LSS);         break;
        case TKN_LESS_EQUAL:    emitBytes(psr, OP_GTR, OP_NOT); break;
        case TKN_PLUS:          emitByte(psr,  OP_ADD);         break;
        case TKN_MINUS:         emitByte(psr,  OP_SUB);         break;
        case TKN_STAR:          emitByte(psr,  OP_MUL);         break;
        case TKN_SLASH:         emitByte(psr,  OP_DIV);         break;
        default: return;
    }
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------------- RULES ---------------------------------------------
ParseRule rules[] = {
  [TKN_LEFT_PAREN]    = {grouping, NULL,   PRC_NONE},
  [TKN_RIGHT_PAREN]   = {NULL,     NULL,   PRC_NONE},
  [TKN_LEFT_BRACE]    = {NULL,     NULL,   PRC_NONE}, 
  [TKN_RIGHT_BRACE]   = {NULL,     NULL,   PRC_NONE},
  [TKN_COMMA]         = {NULL,     NULL,   PRC_NONE},
  [TKN_DOT]           = {NULL,     NULL,   PRC_NONE},
  [TKN_MINUS]         = {unary,    binary, PRC_TERM},
  [TKN_PLUS]          = {NULL,     binary, PRC_TERM},
  [TKN_SEMICOLON]     = {NULL,     NULL,   PRC_NONE},
  [TKN_SLASH]         = {NULL,     binary, PRC_FACTOR},
  [TKN_STAR]          = {NULL,     binary, PRC_FACTOR},
  [TKN_BANG]          = {unary,    NULL,   PRC_NONE},
  [TKN_BANG_EQUAL]    = {NULL,     binary, PRC_EQUALITY},
  [TKN_EQUAL]         = {NULL,     NULL,   PRC_NONE},
  [TKN_EQUAL_EQUAL]   = {NULL,     binary, PRC_EQUALITY},
  [TKN_GREATER]       = {NULL,     binary, PRC_COMPARISON},
  [TKN_GREATER_EQUAL] = {NULL,     binary, PRC_COMPARISON},
  [TKN_LESS]          = {NULL,     binary, PRC_COMPARISON},
  [TKN_LESS_EQUAL]    = {NULL,     binary, PRC_COMPARISON},
  [TKN_IDENTIFIER]    = {NULL,     NULL,   PRC_NONE},
  [TKN_STRING]        = {string,   NULL,   PRC_NONE},
  [TKN_NUMBER]        = {number,   NULL,   PRC_NONE},
  [TKN_AND]           = {NULL,     NULL,   PRC_NONE},
  [TKN_BASE]          = {NULL,     NULL,   PRC_NONE},
  [TKN_ECHO]          = {NULL,     NULL,   PRC_NONE},
  [TKN_ELSE]          = {NULL,     NULL,   PRC_NONE},
  [TKN_FALSE]         = {literal,  NULL,   PRC_NONE},
  [TKN_FN]            = {NULL,     NULL,   PRC_NONE},
  [TKN_FOR]           = {NULL,     NULL,   PRC_NONE},
  [TKN_IF]            = {NULL,     NULL,   PRC_NONE},
  [TKN_NULL]          = {literal,  NULL,   PRC_NONE},
  [TKN_OBJ]           = {NULL,     NULL,   PRC_NONE},
  [TKN_OR]            = {NULL,     NULL,   PRC_NONE},
  [TKN_RET]           = {NULL,     NULL,   PRC_NONE},
  [TKN_THIS]          = {NULL,     NULL,   PRC_NONE},
  [TKN_TRUE]          = {literal,  NULL,   PRC_NONE},
  [TKN_UNTIL]         = {NULL,     NULL,   PRC_NONE},
  [TKN_VAR]           = {NULL,     NULL,   PRC_NONE},
  [TKN_WHILE]         = {NULL,     NULL,   PRC_NONE},
  [TKN_ERR]           = {NULL,     NULL,   PRC_NONE},
  [TKN_EOF]           = {NULL,     NULL,   PRC_NONE},
};

static ParseRule* getRule(TokenType type) {
    return &rules[type];
}

static void parsePrecedence(VM* vm, Scanner* snr, Parser* psr, Precedence prc) {
    advance(snr, psr);

    ParseFn prefixRule = getRule(psr->previous.type)->prefix;
    if (prefixRule == NULL) {
        error(psr, "Expect expression.");
        return;
    }
    prefixRule(vm, snr, psr);

    while (prc <= getRule(psr->current.type)->prc) {
        advance(snr, psr);
        ParseFn infixRule = getRule(psr->previous.type)->infix;
        infixRule(vm, snr, psr);
  }
}

static void expression(VM* vm, Scanner* snr, Parser* psr) {
    parsePrecedence(vm, snr, psr, PRC_ASSIGNMENT);
}
//-------------------------------------------------------------------------------------------------


//-------------------------------------------- COMPILER -------------------------------------------
bool compile(VM* vm, Chunk* chk, const char* src) {
    Scanner snr;
    initScanner(&snr, src);
    compilingChunk = chk;
    Parser psr;
    psr.hadError = false;
    psr.panicMode = false;

    advance(&snr, &psr);
    expression(vm, &snr, &psr);
    consume(&snr, &psr, TKN_EOF, "Expect end of expression.");
    endCompiler(&psr);
    return !psr.hadError;
}
//-------------------------------------------------------------------------------------------------