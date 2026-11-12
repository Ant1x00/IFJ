#include <stdio.h>
#include "parser.h"
#include "token.h"
#include "scanner.h"
#include "error.h"
#include <stdbool.h>

// Calls a parser function and returns its error code if it failed
#define TRY(call)          \
  do {                     \
    int err_ = (call);     \
    if (err_ != 0)         \
      return err_;         \
  } while (0)

static int expect(parserS *p, tokenType type) {
    if (p->current.type != type) {
        return ERR_SYN;
    }
    advance(p, p->buffer);
    return 0;
}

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

int parseProlog(parserS *p) {
  TRY(expect(p, TOKEN_IMPORT));

  // Prolog must be exactly "ifj26"
  if (p->current.type != TOKEN_ID || strcmp(p->current.stringValue, "ifj26") != 0)
    return ERR_SYN;

  TRY(expect(p, TOKEN_DOT));
  TRY(expect(p, TOKEN_MUL));
  TRY(expect(p, TOKEN_EOL));
  return 0;
}

int parse() {
    parserS parser;
    parser.current.stringValue = NULL;
    parser.previous.stringValue = NULL;
    strInit(&parser.buffer);

    int result = advance(&parser, parser.buffer);

    if(result == 0)
        result = prolog(&parser);
    if(result == 0)
        result = skeleton(&parser);
    if(result == 0)
        result = expect(EOF, TOKEN_EOF);

    free(parser.current.stringValue);
    free(parser.previous.stringValue);
    strFree(&parser.buffer);
    return result;
}