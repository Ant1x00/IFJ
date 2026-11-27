/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Interface of the syntax analysis (recursive descent).
 *
 * @author <xlogin> <Jméno Příjmení>
 */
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