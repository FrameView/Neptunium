#include "scanner.h"

void initScanner(Scanner* snr, const char* src) {
    snr->start = src;
    snr->current = src;
    snr->line = 1;
}

static bool isAlpha(char c) {
    return (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_';
}

static bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

static char peek(Scanner* snr) {
    return *snr->current;
}

static bool isAtEnd(Scanner* snr) {
    return peek(snr) == '\0';
}

static char peekNext(Scanner* snr) {
    if (isAtEnd(snr)) return '\0';
    return snr->current[1];
}

static char advance(Scanner* snr) {
    snr->current++;
    return snr->current[-1];
}

static bool match(Scanner* snr, char expected) {
    if (isAtEnd(snr)) return false;
    if (peek(snr) != expected) return false;
    snr->current++;
    return true;
}

static void skipWhitespace(Scanner* snr) {
    for (;;) {
        char c = peek(snr);
        switch (c) {
            case ' ':
            case '\r':
            case '\t':
                advance(snr); break;
            case '\n':
                snr->line++; advance(snr); break;     
            case '/':
                if (peekNext(snr) == '/') {
                    while (peek(snr) != '\n' && !isAtEnd(snr)) {
                        advance(snr);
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

static Token makeToken(Scanner* snr, TokenType type) {
    Token tkn;
    tkn.type = type;
    tkn.start = snr->start;
    tkn.length = (int)(snr->current - snr->start);
    tkn.line = snr->line;
    return tkn;
}

static Token errorToken(Scanner* snr, const char* msg){
    Token tkn;
    tkn.type = TOKEN_ERR;
    tkn.start = msg;
    tkn.length = (int)strlen(msg);
    tkn.line = snr->line;
    return tkn;
}

static Token string(Scanner* snr) {
    while(peek(snr) != '"' && !isAtEnd(snr)) {
        if (peek(snr) == '\n') snr->line++;
        advance(snr);
    }

    if (isAtEnd(snr)) return errorToken(snr, "Unterminated string.");

    advance(snr);
    return makeToken(snr, TOKEN_STRING);
}

static Token number(Scanner* snr) {
    while (isDigit(peek(snr))) advance(snr);

    if (peek(snr) == '.' && isDigit(peekNext(snr))) {
        advance(snr);
        while (isDigit(peek(snr))) advance(snr);
    }

    return makeToken(snr, TOKEN_NUMBER);
}

static TokenType checkKeyword(Scanner* snr, int start, int length,
                              const char* rest, TokenType type) {
    if (snr->current - snr->start == start + length &&
        memcmp(snr->start + start, rest, length) == 0) {
        return type;
    }
    return TOKEN_IDENTIFIER;
}

static TokenType identifierType(Scanner* snr) {
    switch (snr->start[0]) {
        case 'a': return checkKeyword(snr, 1, 2, "nd", TOKEN_AND);
        case 'b': return checkKeyword(snr, 1, 3, "ase", TOKEN_BASE);
        case 'e':
            if (snr->current - snr->start > 1) {
                switch (snr->start[1]) {
                    case 'c': return checkKeyword(snr, 2, 2, "ho", TOKEN_ECHO);
                    case 'l': return checkKeyword(snr, 2, 2, "se", TOKEN_ELSE);
                }
            }
            break;
        case 'f':
            if (snr->current - snr->start > 1) {
                switch (snr->start[1]) {
                    case 'a': return checkKeyword(snr, 2, 3, "lse", TOKEN_FALSE);
                    case 'n': return checkKeyword(snr, 2, 0, "", TOKEN_FN);
                    case 'o': return checkKeyword(snr, 2, 1, "r", TOKEN_FOR);
                }
            }
            break;
        case 'i': return checkKeyword(snr, 1, 1, "f", TOKEN_IF);
        case 'n': return checkKeyword(snr, 1, 3, "ull", TOKEN_NULL);
        case 'o':
            if (snr->current - snr->start > 1) {
                switch (snr->start[1]) {
                    case 'b': return checkKeyword(snr, 2, 1, "j", TOKEN_OBJ);
                    case 'r': return checkKeyword(snr, 2, 0, "", TOKEN_OR);
                }
            }
            break;
        case 'r': return checkKeyword(snr, 1, 2, "et", TOKEN_RET);
        case 't':
            if (snr->current - snr->start > 1) {
                switch (snr->start[1]) {
                    case 'h': return checkKeyword(snr, 2, 2, "is", TOKEN_THIS);
                    case 'r': return checkKeyword(snr, 2, 2, "ue", TOKEN_TRUE);
                }
            }
            break;
        case 'u': return checkKeyword(snr, 1, 4, "ntil", TOKEN_UNTIL);    
        case 'v': return checkKeyword(snr, 1, 2, "ar", TOKEN_VAR);
        case 'w': return checkKeyword(snr, 1, 4, "hile", TOKEN_WHILE);
    }
    return TOKEN_IDENTIFIER;
}

static Token identifier(Scanner* snr) {
    while (isAlpha(peek(snr)) || isDigit(peek(snr))) advance(snr);
    return makeToken(snr, identifierType(snr));
}

Token scanToken(Scanner* snr) {
    skipWhitespace(snr);
    snr->start = snr->current;
    if (isAtEnd(snr)) return makeToken(snr, TOKEN_EOF);

    char c = advance(snr);
    if (isAlpha(c)) return identifier(snr);
    if (isDigit(c)) return number(snr);

    switch (c) {
        case '(': return makeToken(snr, TOKEN_LEFT_PAREN);
        case ')': return makeToken(snr, TOKEN_RIGHT_PAREN);
        case '{': return makeToken(snr, TOKEN_LEFT_BRACE);
        case '}': return makeToken(snr, TOKEN_RIGHT_BRACE);
        case ';': return makeToken(snr, TOKEN_SEMICOLON);
        case ',': return makeToken(snr, TOKEN_COMMA);
        case '.': return makeToken(snr, TOKEN_DOT);
        case '-': return makeToken(snr, TOKEN_MINUS);
        case '+': return makeToken(snr, TOKEN_PLUS);
        case '/': return makeToken(snr, TOKEN_SLASH);
        case '*': return makeToken(snr, TOKEN_STAR);
        case '!': return makeToken(snr, 
            match(snr, '=') ? TOKEN_BANG_EQUAL : TOKEN_BANG);
        case '=': return makeToken(snr, 
            match(snr, '=') ? TOKEN_EQUAL_EQUAL : TOKEN_EQUAL);
        case '<': return makeToken(snr, 
            match(snr, '=') ? TOKEN_LESS_EQUAL : TOKEN_LESS);
        case '>': return makeToken(snr, 
            match(snr, '=') ? TOKEN_GREATER_EQUAL : TOKEN_GREATER);
        case '"': return string(snr);    
    }

    return errorToken(snr, "Unexpected character.");
}