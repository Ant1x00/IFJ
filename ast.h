/**
 * IFJ 2025/26
 *
 * ast nodes
 *
 * @author xsvobol01
 */

#ifndef AST.H
#define AST.H
#include "scanner.h"

typedef struct {
    tokenS token;
    astNode* left; //No children == NULL
    astNode* right;
} astNode;

#endif