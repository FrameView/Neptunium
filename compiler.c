#include <stdio.h>
#include <stdlib.h>

#include "compiler.h"
#include "object.h"

#ifdef DEBUG_PRINT_CODE
#include "debug.h"
#endif

//----------------------------------------- CURRENT CHUNK -----------------------------------------
CK* compilingChunk;

static CK* currentChunk() {
    return compilingChunk;
}
//-------------------------------------------------------------------------------------------------


//----------------------------------------- SYNTAX ERRORS -----------------------------------------
static void errorAt(PR* pr, Token* tkn, const char* msg) {
    if (pr->panicMode) return;
    pr->panicMode = true;
    fprintf(stderr, "[line %d] Error", tkn->line);

    if (tkn->type == TKN_EOF) {
        fprintf(stderr, " at end");
    } else if (tkn->type == TKN_ERR) {
        
    } else {
        fprintf(stderr, " at '%.*s'", tkn->length, tkn->start);
    }

    fprintf(stderr, ": %s\n", msg);
    pr->hadError = true;
}

static void error(PR* pr, const char* msg) {
    errorAt(pr, &pr->previous, msg);
}

static void errorAtCurrent(PR* pr, const char* msg) {
    errorAt(pr, &pr->current, msg);
}
//-------------------------------------------------------------------------------------------------


//---------------------------------------- PARSING TOKENS -----------------------------------------
static void advance(SR* sr, PR* pr) {
    pr->previous = pr->current;

    for (;;) {
        pr->current = scanToken(sr);
        if (pr->current.type != TKN_ERR) break;

        errorAtCurrent(pr, pr->current.start);
    }
}

static void consume(SR* sr, PR* pr, TokenType type, const char* msg) {
    if (pr->current.type == type) {
        advance(sr, pr);
        return;
    }

    errorAtCurrent(pr, msg);
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------- EMITTING BYTECODE ---------------------------------------
static void emitByte(PR* pr, uint8_t byte) {
    writeChunk(currentChunk(), byte, pr->previous.line);
}

static void emitBytes(PR* pr, uint8_t b1, uint8_t b2) {
    emitByte(pr, b1);
    emitByte(pr, b2);
}

static void emitReturn(PR* pr) {
    emitByte(pr, OP_RET);
}

static void endCompiler(PR* pr) {
    emitReturn(pr);
#ifdef DEBUG_PRINT_CODE
    if (!pr->hadError) {
        disassembleChunk(currentChunk(), "code");
    }
#endif
}
//-------------------------------------------------------------------------------------------------


//-------------------------------------- FORWARD DECLARATIONS -------------------------------------
static Rule* getRule(TokenType type);
static void expression(VM* vm, SR* sr, PR* pr);
static void parsePrecedence(VM* vm, SR* sr, PR* pr, Precedence precedence);
//-------------------------------------------------------------------------------------------------


//--------------------------------------- PREFIX EXPRESSIONS --------------------------------------
static uint8_t makeConstant(PR* pr, Value val) {
    int constant = addConstant(currentChunk(), val);
    if (constant > UINT8_MAX) {
        error(pr, "Too many constants in one chunk.");
        return 0;
    }
    return (uint8_t)constant;
}

static void emitConstant(PR* pr, Value val) {
    emitBytes(pr, OP_CST, makeConstant(pr, val));
}

static void number(VM* vm, SR* sr, PR* pr) {
    double val = strtod(pr->previous.start, NULL);
    emitConstant(pr, NUMBER_VAL(val));
}

static void grouping(VM* vm, SR* sr, PR* pr) {
    expression(vm, sr, pr);
    consume(sr, pr, TKN_RIGHT_PAREN, "Expect ')' after expression.");
}

static void unary(VM* vm, SR* sr, PR* pr) {
    TokenType operatorType = pr->previous.type;

    parsePrecedence(vm, sr, pr, PREC_UNARY);

    switch (operatorType) {
        case TKN_BANG:  emitByte(pr, OP_NOT); break;
        case TKN_MINUS: emitByte(pr, OP_NEG); break;
        default: return; 
    }
}

static void literal(VM* vm, SR* sr, PR* pr) {
    switch (pr->previous.type) {
        case TKN_FALSE: emitByte(pr, OP_FLS); break;
        case TKN_NULL:  emitByte(pr, OP_NLL); break;
        case TKN_TRUE:  emitByte(pr, OP_TRU); break;
        default: return;
    }
}

static void string(VM* vm, SR* sr, PR* pr) {
    emitConstant(pr, OBJECT_VAL(copyString(vm, 
        pr->previous.start + 1, pr->previous.length - 2)));
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------- INFIX EXPRESSIONS ---------------------------------------
static void binary(VM* vm, SR* sr, PR* pr) {
    TokenType operatorType = pr->previous.type;
    Rule* rule = getRule(operatorType);
    parsePrecedence(vm, sr, pr, (Precedence)(rule->precedence + 1));

    switch (operatorType) {
        case TKN_BANG_EQUAL:    emitBytes(pr, OP_EQL, OP_NOT); break;
        case TKN_EQUAL_EQUAL:   emitByte(pr,  OP_EQL);         break;
        case TKN_GREATER:       emitByte(pr,  OP_GTR);         break;
        case TKN_GREATER_EQUAL: emitBytes(pr, OP_LSS, OP_NOT); break;
        case TKN_LESS:          emitByte(pr,  OP_LSS);         break;
        case TKN_LESS_EQUAL:    emitBytes(pr, OP_GTR, OP_NOT); break;
        case TKN_PLUS:          emitByte(pr,  OP_ADD);         break;
        case TKN_MINUS:         emitByte(pr,  OP_SUB);         break;
        case TKN_STAR:          emitByte(pr,  OP_MUL);         break;
        case TKN_SLASH:         emitByte(pr,  OP_DIV);         break;
        default: return;
    }
}
//-------------------------------------------------------------------------------------------------


//--------------------------------------------- RULES ---------------------------------------------
Rule rules[] = {
  [TKN_LEFT_PAREN]    = {grouping, NULL,   PREC_NONE},
  [TKN_RIGHT_PAREN]   = {NULL,     NULL,   PREC_NONE},
  [TKN_LEFT_BRACKET]    = {NULL,     NULL,   PREC_NONE}, 
  [TKN_RIGHT_BRACKET]   = {NULL,     NULL,   PREC_NONE},
  [TKN_COMMA]         = {NULL,     NULL,   PREC_NONE},
  [TKN_DOT]           = {NULL,     NULL,   PREC_NONE},
  [TKN_MINUS]         = {unary,    binary, PREC_TERM},
  [TKN_PLUS]          = {NULL,     binary, PREC_TERM},
  [TKN_SEMICOLON]     = {NULL,     NULL,   PREC_NONE},
  [TKN_SLASH]         = {NULL,     binary, PREC_FACTOR},
  [TKN_STAR]          = {NULL,     binary, PREC_FACTOR},
  [TKN_BANG]          = {unary,    NULL,   PREC_NONE},
  [TKN_BANG_EQUAL]    = {NULL,     binary, PREC_EQUALITY},
  [TKN_EQUAL]         = {NULL,     NULL,   PREC_NONE},
  [TKN_EQUAL_EQUAL]   = {NULL,     binary, PREC_EQUALITY},
  [TKN_GREATER]       = {NULL,     binary, PREC_COMPARISON},
  [TKN_GREATER_EQUAL] = {NULL,     binary, PREC_COMPARISON},
  [TKN_LESS]          = {NULL,     binary, PREC_COMPARISON},
  [TKN_LESS_EQUAL]    = {NULL,     binary, PREC_COMPARISON},
  [TKN_IDENTIFIER]    = {NULL,     NULL,   PREC_NONE},
  [TKN_STRING]        = {string,   NULL,   PREC_NONE},
  [TKN_NUMBER]        = {number,   NULL,   PREC_NONE},
  [TKN_AND]           = {NULL,     NULL,   PREC_NONE},
  [TKN_BASE]          = {NULL,     NULL,   PREC_NONE},
  [TKN_ECHO]          = {NULL,     NULL,   PREC_NONE},
  [TKN_ELSE]          = {NULL,     NULL,   PREC_NONE},
  [TKN_FALSE]         = {literal,  NULL,   PREC_NONE},
  [TKN_FN]            = {NULL,     NULL,   PREC_NONE},
  [TKN_FOR]           = {NULL,     NULL,   PREC_NONE},
  [TKN_IF]            = {NULL,     NULL,   PREC_NONE},
  [TKN_NULL]          = {literal,  NULL,   PREC_NONE},
  [TKN_OBJ]           = {NULL,     NULL,   PREC_NONE},
  [TKN_OR]            = {NULL,     NULL,   PREC_NONE},
  [TKN_RET]           = {NULL,     NULL,   PREC_NONE},
  [TKN_THIS]          = {NULL,     NULL,   PREC_NONE},
  [TKN_TRUE]          = {literal,  NULL,   PREC_NONE},
  [TKN_UNTIL]         = {NULL,     NULL,   PREC_NONE},
  [TKN_VAR]           = {NULL,     NULL,   PREC_NONE},
  [TKN_WHILE]         = {NULL,     NULL,   PREC_NONE},
  [TKN_ERR]           = {NULL,     NULL,   PREC_NONE},
  [TKN_EOF]           = {NULL,     NULL,   PREC_NONE},
};

static Rule* getRule(TokenType type) {
    return &rules[type];
}

static void parsePrecedence(VM* vm, SR* sr, PR* pr, Precedence precedence) {
    advance(sr, pr);

    ParseFn prefixRule = getRule(pr->previous.type)->prefix;
    if (prefixRule == NULL) {
        error(pr, "Expect expression.");
        return;
    }
    prefixRule(vm, sr, pr);

    while (precedence <= getRule(pr->current.type)->precedence) {
        advance(sr, pr);
        ParseFn infixRule = getRule(pr->previous.type)->infix;
        infixRule(vm, sr, pr);
  }
}

static void expression(VM* vm, SR* sr, PR* pr) {
    parsePrecedence(vm, sr, pr, PREC_ASSIGNMENT);
}
//-------------------------------------------------------------------------------------------------


//-------------------------------------------- COMPILER -------------------------------------------
bool compile(VM* vm, CK* ck, const char* source) {
    SR sr;
    initScanner(&sr, source);
    compilingChunk = ck;
    PR pr;
    pr.hadError = false;
    pr.panicMode = false;

    advance(&sr, &pr);
    expression(vm, &sr, &pr);
    consume(&sr, &pr, TKN_EOF, "Expect end of expression.");
    endCompiler(&pr);
    return !pr.hadError;
}
//-------------------------------------------------------------------------------------------------