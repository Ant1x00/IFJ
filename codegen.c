/**
 * IFJ 2026/27
 *
 * Generator of the target code IFJcode26 from AST.
 *
 * @author xadamo04
 */

#include "codegen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void genConst(astNode *lit);
static void genCall(astNode *call);
static void genStmt(astNode *stmt);
static void genBlock(astNode *block);
static void genFunction(astNode *func);




// Generates one function: label, frame, body, return
static void genFunction(astNode *func) {
    printf("LABEL $%s\n", func->name);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    if(func->right != NULL && func->right->kind == AST_BLOCK) {
        genBlock(func->right);
    }
    printf("POPFRAME\n");
    printf("RETURN\n");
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
static void genBlock(astNode *block) {
    for (astNode *stmt = block->left; stmt != NULL; stmt = stmt->next) {
        genStmt(stmt);
    }




}
static void genStmt(astNode *stmt) {
    switch (stmt->kind) {
        case AST_CALL:
            genCall(stmt);
            break;
        default:
            break;

    }
}
static void genCall(astNode *call) {
    if (strcmp(call->name, "print") == 0 && call->left->kind == AST_LITERAL){
        printf("WRITE ");
        genConst(call->left);
        printf("\n");
    }

}

static void genConst(astNode *lit) {
    switch (lit->op) {
        case TOKEN_NUM:
            printf("int@%s", lit->name);
            break;
        case TOKEN_DOUBLE_NUM:
            printf("float@%a", strtod(lit->name, NULL));
            break;
        case TOKEN_STRING:
            if(lit->name != NULL) {
                printf("string@");
                for(const char *s = lit->name; *s != '\0'; s++) {
                    if (*s <= 32 || *s == 35 || *s == 92) {
                        printf("\\%03d", (unsigned char)*s);
                    } else {
                        putchar(*s);
                    }
                }
            } else {
                printf("string@");
            }
            break;
        case TOKEN_TRUE:
            printf("bool@true");
            break;
        case TOKEN_FALSE:
            printf("bool@false");
            break;
        case TOKEN_UNIT:
            printf("nil@nil");
            break;
        default:
            fprintf(stderr, "Unknown literal type: %d\n", lit->op);
    }

}

