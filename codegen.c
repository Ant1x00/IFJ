/**
 * IFJ 2026/27
 *
 * Generator of the target code IFJcode26 from AST.
 *
 * @author xadamo04
 */

#include "codegen.h"
#include <stdio.h>

// Generates one function: label, frame, body, return
static void genFunction(astNode *func) {
    printf("LABEL $%s\n", func->name);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
    (void)func;
}

int generate(astNode *program) {

    printf(".IFJcode26\n");
    for (astNode *func = program->left; func != NULL; func = func->next) {
        if (func->isMain) {
            printf("CALL $%s\n", func->name);
            printf("EXIT int@0\n");
        }

    }
    for (astNode *func = program->left; func != NULL; func = func->next) {
        genFunction(func);
    }
    return 0;
}
