/**
 * IFJ 2025/26
 *
 * Semantic analyze
 *
 * @author xsvobol01
 */

#ifndef SEMAN_H
#define SEMAN_H

#include "ast.h"
#include "symtable.h"
#include <stdlib.h>

bool isNum(valType type);

static int semNode(astNode* astN, valType* vType);

int semantic(astNode* astN);



#endif