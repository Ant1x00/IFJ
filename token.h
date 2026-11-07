#ifndef TOKEN_H
#define TOKEN_H
#include "scanner.h"

typedef struct {
    tokenS current;
    tokenS next;
} tokenParser;

int advance(tokenParser* parser);
#endif TOKEN_H