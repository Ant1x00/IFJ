#include "parser.h"
#include "token.h"
#include "scanner.h"
#include "error.h"
#include <stdbool.h>

// Is it type
bool type(const int type) {
    switch(type) {
        case(TOKEN_TYPE_INT):
        case(TOKEN_TYPE_DOUBLE):
        case(TOKEN_TYPE_STRING):
        case(TOKEN_UNIT):
            return true;
        default:
            return false;
    }
}

// Is it operator
bool operator(const int type) {
    switch(type) {
        case(TOKEN_DIV):
        case(TOKEN_MUL):
        case(TOKEN_PLUS):
        case(TOKEN_MINUS):
            return true;
        default:
            return false;
    }
}

// Is it term
bool term(const int type) {
    switch(type) {
        case(TOKEN_NUM):
        case(TOKEN_DOUBLE_NUM):
        case(TOKEN_STRING):
            return true;
        default:
            return false;
    }
}


static int expect(tokenParser *p, tokenType type) {
    if (p->current.type != type) {
        return ERR_SYN;
    }
    advance(p);
    return 0;
}

#define CHECK(x) do { int _e = (x); if (_e != 0) return _e; } while (0)


int prolog(tokenParser* token) {
    CHECK(expect(token, TOKEN_IMPORT));
    CHECK(expect(token, TOKEN_IFJ));
    CHECK(expect(token, TOKEN_EOL));
    return 0;
}

int def(tokenParser* token) {
    CHECK(expect(token, TOKEN_DEF));
    CHECK(expect(token, TOKEN_ID));
    CHECK(expect(token, TOKEN_LPAREN));
    // TODO: innder function
    CHECK(expect(token, TOKEN_RPAREN));
    return 0;
}

int var(tokenParser* token) {
    CHECK(expect(token, TOKEN_VAR));
    CHECK(expect(token, TOKEN_ID));
    if(isType(token->current.type) == false)
        return ERR_SYN;
    expect(token, TOKEN_EQUAL);
    return 0;
}

int functionMain(tokenParser* token) {
    CHECK(expect(token, TOKEN_MAIN));
    if (token->current.type == TOKEN_EOL) {
        advance(token);
    }
    CHECK(expect(token, TOKEN_DEF));
    CHECK(expect(token, TOKEN_ID));
    CHECK(expect(token, TOKEN_LPAREN));
    // TODO: variable and typeOF

    CHECK(expect(token, TOKEN_RPAREN));
    CHECK(expect(token, TOKEN_2DOT));
    CHECK(expect(token, TOKEN_UNIT));

    return 0;
}

int skeleton(tokenParser* p) {
    switch(p->current.type) {
        case TOKEN_VAR: return var(p);
        case TOKEN_MAIN: return functionMain(p);
        case TOKEN_EOF: return 0;
    }
    return 0;
}

int parse() {
    int main = 0;
    tokenParser parser;
    advance(&parser);

    // Control for header 
    prolog(&parser);

    // Control for body 
    skeleton(&parser);
    return 0;
}