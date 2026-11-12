#ifndef TOKEN_H
#define TOKEN_H
#include "scanner.h"

typedef struct {
    tokenS current;
    tokenS previous;
} tokenParser;

int advance(tokenParser* parser, string buffer);
#endif TOKEN_H