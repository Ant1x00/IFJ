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
#include "stdbool.h"
static symTableS declared;
static astNode *currentFunc;
static int labelCounter = 0;

static void genConst(astNode *lit);
static void genCall(astNode *call);
static void genStmt(astNode *stmt);
static void genBlock(astNode *block);
static void genFunction(astNode *func);
static void genExpr(astNode *expr);
static void genDefvars(astNode *block);
static void genPopParams(astNode *param);

static void genDefvar(const char *name) {
    if (symTableInsert(&declared, name, SYM_VAR, TYPE_UNKNOWN) == 0)
        printf("DEFVAR LF@%s\n", name);
}

// Generates one function: label, frame, body, return
static void genFunction(astNode *func) {
    currentFunc = func;
    printf("LABEL $%s\n", func->name);
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
    symTableInit(&declared);
    genDefvar("%tmp");
    for(astNode *param = func->left; param != NULL; param = param->next) {
        genDefvar(param->name);
    }
    if(func->right != NULL && func->right->kind == AST_BLOCK) {
        genDefvars(func->right);
    }
    genPopParams(func->left);
    if(func->right != NULL && func->right->kind == AST_BLOCK) {

        genBlock(func->right);
    }
    symTableFree(&declared);
    if(func->right->kind != AST_BLOCK){
        genExpr(func->right);
        if(func->declType == TYPE_UNIT) {
            printf("POPS LF@%%tmp\n");
            printf("PUSHS nil@nil\n");
        }
    }else{
        astNode *lastStmt = func->right->left;
        while(lastStmt != NULL && lastStmt->next != NULL) {
            lastStmt = lastStmt->next;
        }
        if (func->declType != TYPE_UNIT && lastStmt != NULL && (lastStmt->kind == AST_LITERAL || lastStmt->kind == AST_ID || lastStmt->kind == AST_CALL || lastStmt->kind == AST_BINOP || lastStmt->kind == AST_UNOP)){
            printf("PUSHS LF@%%tmp\n");
        }else{
            printf("PUSHS nil@nil\n");
        }
    }

    printf("POPFRAME\n");
    printf("RETURN\n");
}
static void genDefvars(astNode *block) {
    if (block == NULL)
        return;
    for (astNode *stmt = block->left; stmt != NULL; stmt = stmt->next) {
        if (stmt->kind == AST_VAR || stmt->kind == AST_VAL) {
            genDefvar(stmt->name);
        }
        if (stmt->kind == AST_IF){
            genDefvars(stmt->right);
            genDefvars(stmt->third);
        }
        if (stmt->kind == AST_WHILE){
            genDefvars(stmt->right);
        }
    }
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
            printf("POPS LF@%%tmp\n");
            break;
        case AST_VAR:
        case AST_VAL:
        case AST_ASSIGN:
            genExpr(stmt->left);
            printf("POPS LF@%s\n", stmt->name);
            break;
        case AST_LITERAL:
        case AST_ID:
        case AST_BINOP:
        case AST_UNOP:
            genExpr(stmt);
            printf("POPS LF@%%tmp\n");
            break;
        case AST_RETURN:
            if(stmt->left != NULL) {
                genExpr(stmt->left);
                if( currentFunc->declType == TYPE_UNIT) {
                    printf("POPS LF@%%tmp\n");
                    printf("PUSHS nil@nil\n");
                }
            }else {
                printf("PUSHS nil@nil\n");
            }
            printf("POPFRAME\n");
            printf("RETURN\n");
            break;
        default:
            break;

    }
}
static void genCall(astNode *call) {
    if (strcmp(call->name, "print") == 0) {
        int labals = ++labelCounter;
        genExpr(call->left);
        printf("POPS LF@%%tmp\n");
        printf("JUMPIFNEQ %%print_val%d LF@%%tmp nil@nil\n", labals);
        printf("WRITE string@()\n");
        printf("JUMP %%print_end%d\n", labals);
        printf("LABEL %%print_val%d\n", labals);
        printf("WRITE LF@%%tmp\n");
        printf("LABEL %%print_end%d\n", labals);
        printf("PUSHS nil@nil\n");
    }
    else{
        for (astNode *arg = call->left; arg != NULL; arg = arg->next) {
            genExpr(arg);
        }
        printf("CALL $%s\n", call->name);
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

static void genExpr(astNode *expr) {
    switch (expr->kind) {
        case AST_LITERAL:
            printf("PUSHS ");
            genConst(expr);
            printf("\n");
            break;
        case AST_ID:
            printf("PUSHS LF@%s\n", expr->name);
            break;
        case AST_CALL:
            genCall(expr);
            break;
    default:
            break;
    }
}

// Pops arguments into parameters, last parameter first
static void genPopParams(astNode *param) {
    if (param == NULL)
        return;
    genPopParams(param->next);
    printf("POPS LF@%s\n", param->name);
}
