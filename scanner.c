#include <stdio.h>
#include <string.h>

#include "scanner.h"
#include "common.h"

void initScanner(SR* sr, const char* source) {
    sr->start = source;
    sr->current = source;
    sr->line = 1;
}

static bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_';
}

static bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

static char peek(SR* sr) {
    return *sr->current;
}

static bool isAtEnd(SR* sr) {
    return peek(sr) == '\0';
}

static char peekNext(SR* sr) {
    if (isAtEnd(sr)) return '\0';
    return sr->current[1];
}

static char advance(SR* sr) {
    sr->current++;
    return sr->current[-1];
}

static bool match(SR* sr, char expected) {
    if (isAtEnd(sr)) return false;
    if (peek(sr) != expected) return false;
    sr->current++;
    return true;
}

static void skipWhitespace(SR* sr) {
    for (;;) {
        char c = peek(sr);
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance(sr); break;
            case '\n':
                sr->line++; advance(sr); break;     
            case '/':
                if (peekNext(sr) == '/') {
                    while (peek(sr) != '\n' && !isAtEnd(sr)) {
                        advance(sr);
                    }
                } else {
                    return;
                }
                break;    
            default:
                return;    
        }
    }
} 

static Token makeToken(SR* sr, TokenType type) {
    Token tkn;
    tkn.type = type;
    tkn.start = sr->start;
    tkn.length = (int)(sr->current - sr->start);
    tkn.line = sr->line;
    return tkn;
}

static Token errorToken(SR* sr, const char* msg){
    Token tkn;
    tkn.type = TKN_ERR;
    tkn.start = msg;
    tkn.length = (int)strlen(msg);
    tkn.line = sr->line;
    return tkn;
}

static Token string(SR* sr) {
    while(peek(sr) != '"' && !isAtEnd(sr)) {
        if (peek(sr) == '\n') sr->line++;
        advance(sr);
    }

    if (isAtEnd(sr)) return errorToken(sr, "Unterminated string.");

    advance(sr);
    return makeToken(sr, TKN_STRING);
}

static Token number(SR* sr) {
    while (isDigit(peek(sr))) advance(sr);

    if (peek(sr) == '.' && isDigit(peekNext(sr))) {
        advance(sr);
        while (isDigit(peek(sr))) advance(sr);
    }

    return makeToken(sr, TKN_NUMBER);
}

static TokenType checkKeyword(SR* sr, int start, int length,
                              const char* rest, TokenType type) {
    if (sr->current - sr->start == start + length &&
        memcmp(sr->start + start, rest, length) == 0) {
        return type;
    }
    return TKN_IDENTIFIER;
}

static TokenType identifierType(SR* sr) {
    switch (sr->start[0]) {
        case 'a': return checkKeyword(sr, 1, 2, "nd", TKN_AND);
        case 'b': return checkKeyword(sr, 1, 3, "ase", TKN_BASE);
        case 'e':
            if (sr->current - sr->start > 1) {
                switch (sr->start[1]) {
                    case 'c': return checkKeyword(sr, 2, 2, "ho", TKN_ECHO);
                    case 'l': return checkKeyword(sr, 2, 2, "se", TKN_ELSE);
                }
            }
            break;
        case 'f':
            if (sr->current - sr->start > 1) {
                switch (sr->start[1]) {
                    case 'a': return checkKeyword(sr, 2, 3, "lse", TKN_FALSE);
                    case 'n': return checkKeyword(sr, 2, 0, "", TKN_FN);
                    case 'o': return checkKeyword(sr, 2, 1, "r", TKN_FOR);
                }
            }
            break;
        case 'i': return checkKeyword(sr, 1, 1, "f", TKN_IF);
        case 'n': return checkKeyword(sr, 1, 3, "ull", TKN_NULL);
        case 'o':
            if (sr->current - sr->start > 1) {
                switch (sr->start[1]) {
                    case 'b': return checkKeyword(sr, 2, 1, "j", TKN_OBJ);
                    case 'r': return checkKeyword(sr, 2, 0, "", TKN_OR);
                }
            }
            break;
        case 'r': return checkKeyword(sr, 1, 2, "et", TKN_RET);
        case 't':
            if (sr->current - sr->start > 1) {
                switch (sr->start[1]) {
                    case 'h': return checkKeyword(sr, 2, 2, "is", TKN_THIS);
                    case 'r': return checkKeyword(sr, 2, 2, "ue", TKN_TRUE);
                }
            }
            break;
        case 'u': return checkKeyword(sr, 1, 4, "ntil", TKN_UNTIL);    
        case 'v': return checkKeyword(sr, 1, 2, "ar", TKN_VAR);
        case 'w': return checkKeyword(sr, 1, 4, "hile", TKN_WHILE);
    }
    return TKN_IDENTIFIER;
}

static Token identifier(SR* sr) {
    while (isAlpha(peek(sr)) || isDigit(peek(sr))) advance(sr);
    return makeToken(sr, identifierType(sr));
}

Token scanToken(SR* sr) {
    skipWhitespace(sr);
    sr->start = sr->current;
    if (isAtEnd(sr)) return makeToken(sr, TKN_EOF);

    char c = advance(sr);
    if (isAlpha(c)) return identifier(sr);
    if (isDigit(c)) return number(sr);

    switch (c) {
        case '(': return makeToken(sr, TKN_LEFT_PAREN);
        case ')': return makeToken(sr, TKN_RIGHT_PAREN);
        case '[': return makeToken(sr, TKN_LEFT_BRACKET);
        case ']': return makeToken(sr, TKN_RIGHT_BRACKET);
        case ';': return makeToken(sr, TKN_SEMICOLON);
        case ',': return makeToken(sr, TKN_COMMA);
        case '.': return makeToken(sr, TKN_DOT);
        case '-': return makeToken(sr, TKN_MINUS);
        case '+': return makeToken(sr, TKN_PLUS);
        case '/': return makeToken(sr, TKN_SLASH);
        case '*': return makeToken(sr, TKN_STAR);
        case '!': return makeToken(sr, 
            match(sr, '=') ? TKN_BANG_EQUAL : TKN_BANG);
        case '=': return makeToken(sr, 
            match(sr, '=') ? TKN_EQUAL_EQUAL : TKN_EQUAL);
        case '<': return makeToken(sr, 
            match(sr, '=') ? TKN_LESS_EQUAL : TKN_LESS);
        case '>': return makeToken(sr, 
            match(sr, '=') ? TKN_GREATER_EQUAL : TKN_GREATER);
        case '"': return string(sr);    
    }

    return errorToken(sr, "Unexpected character.");
}