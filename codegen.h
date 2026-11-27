/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Generator of the target code IFJcode26 from AST.
 *
 * @author xadamo04 Dmitrii Adamovich
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/**
 * Generates IFJcode26 for the whole program to stdout.
 *
 * @param program root of AST (AST_PROGRAM)
 * @return 0 on success, error code otherwise
 */
int generate(astNode *program);

#endif // CODEGEN_H
