/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Moving between tokens for the parser.
 *
 * @author xantalm00 <Jméno Příjmení>
 */
#ifndef TOKEN_H
#define TOKEN_H

#include "parser.h"

/**
 * @brief Loads the next token.
 *
 * The old current token becomes p->previous and the next token from
 * the scanner is stored to p->current. String value of the token is
 * copied, so it stays valid after the next call of the scanner.
 *
 * @param p parser with the current and previous token
 * @return 0 on success, ERR_LEX on lexical error,
 *         ERR_INTERNAL on memory allocation failure
 */
int advance(parserS *p);
#endif // TOKEN_H