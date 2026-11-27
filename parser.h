#ifndef PARSER_H
#define PARSER_H
#include "scanner.h"
#include "str.h"
#include "ast.h"

typedef struct {
    tokenS current;
    tokenS previous;
    string buffer;
} parserS;

int parseCallArgs(parserS *p, astNode *call);
int parse(astNode **program);
#endif