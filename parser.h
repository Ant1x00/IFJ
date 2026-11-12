#ifndef PARSER_H
#define PARSER_H
#include "scanner.h"
#include "str.h"

typedef struct {
    tokenS current;
    tokenS previous;
    string buffer;
} parserS;

int parse(void);
#endif