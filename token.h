#ifndef TOKEN_H
#define TOKEN_H

#include "parser.h"

/**
 * Loads the next token into p->current, the old current becomes p->previous.
 * String values are copied, so they stay valid after the next scanner call.
 * Returns 0 on success, otherwise error code.
 */
int advance(parserS *p);

#endif 