#include "compiler.h"

static void errorAt(Parser* psr, Token* tkn, const char* msg) {
    if (psr->panicMode) return;
    psr->panicMode = true;
    fprintf(stderr, "[line %d] Error", tkn->line);

    if (tkn->type == TOKEN_EOF) {
        fprintf(stderr, " at end");
    } else if (tkn->type == TOKEN_ERR) {
        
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

static void advance(Scanner* snr, Parser* psr) {
    psr->previous = psr->current;

    for (;;) {
        psr->current = scanToken(snr);
        if (psr->current.type != TOKEN_ERR) break;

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

bool compile(Chunk* chk, const char* src) {
    Scanner snr;
    initScanner(&snr, src);

    Parser psr;
    psr.hadError = false;
    psr.panicMode = false;
    advance(&snr, &psr);

    //expression();
    consume(&snr, &psr, TOKEN_EOF, "Expect end of expression.");
    return !psr.hadError;
}