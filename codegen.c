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
static void genHelperConv(void);
static void genHelperAdd(void);
static void genHelperDiv(void);
static void genHelperNeg(void);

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
    genHelperConv();
    genHelperAdd();
    genHelperDiv();
    genHelperNeg();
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
        case AST_IF: {
            int n = ++labelCounter;
            genExpr(stmt->left);
            printf("POPS LF@%%tmp\n");
            printf("JUMPIFEQ %%if_else%d LF@%%tmp bool@false\n", n);
            genBlock(stmt->right);
            printf("JUMP %%if_end%d\n", n);
            printf("LABEL %%if_else%d\n", n);
            if (stmt->third != NULL) {
                genBlock(stmt->third);
            }
            printf("LABEL %%if_end%d\n", n);
            break;
        }
        case AST_WHILE: {
            int n = ++labelCounter;
            printf("LABEL %%while_start%d\n", n);
            genExpr(stmt->left);
            printf("POPS LF@%%tmp\n");
            printf("JUMPIFEQ %%while_end%d LF@%%tmp bool@false\n", n);
            genBlock(stmt->right);
            printf("JUMP %%while_start%d\n", n);
            printf("LABEL %%while_end%d\n", n);
            break;
        }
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
        case AST_BINOP:
            if(expr->op == TOKEN_OR || expr->op == TOKEN_AND){
                int n = ++labelCounter;
                const char *stop = (expr->op == TOKEN_AND) ? "false" : "true";
                genExpr(expr->left);
                printf("POPS LF@%%tmp\n");
                printf("JUMPIFEQ %%sc_skip%d LF@%%tmp bool@%s\n", n, stop);
                genExpr(expr->right);
                printf("JUMP %%sc_end%d\n", n);
                printf("LABEL %%sc_skip%d\n", n);
                printf("PUSHS bool@%s\n", stop);
                printf("LABEL %%sc_end%d\n", n);
                break;
            }

            genExpr(expr->left);
            genExpr(expr->right);
            switch (expr->op) {
                case TOKEN_PLUS:
                    printf("CALL $$add\n");
                    break;
                case TOKEN_MINUS:
                    printf("CALL $$conv\n");
                    printf("SUBS\n");
                    break;
                case TOKEN_MUL:
                    printf("CALL $$conv\n");
                    printf("MULS\n");
                    break;
                case TOKEN_DIV:
                    printf("CALL $$div\n");
                    break;
                case TOKEN_LESS:
                    printf("CALL $$conv\n");
                    printf("LTS\n");
                    break;
                case TOKEN_LESS_EQUAL:
                    printf("CALL $$conv\n");
                    printf("GTS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_GREATER:
                    printf("CALL $$conv\n");
                    printf("GTS\n");
                    break;
                case TOKEN_GREATER_EQUAL:
                    printf("CALL $$conv\n");
                    printf("LTS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_EQUAL:
                    printf("CALL $$conv\n");
                    printf("EQS\n");
                    break;
                case TOKEN_NOT_EQUAL:
                    printf("CALL $$conv\n");
                    printf("EQS\n");
                    printf("NOTS\n");
                    break;
                default:
                    break;
            }
            break;
        case AST_UNOP:
            genExpr(expr->left);
            switch (expr->op) {
                case TOKEN_NOT:
                    printf("NOTS\n");
                    break;
                case TOKEN_MINUS:
                    printf("CALL $$neg\n");
                    break;
                default:
                    break;
            }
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
// Generates helper function for type conversion
static void genHelperConv(void) {
    fputs("LABEL $$conv\n" // label for conversion helper
          "CREATEFRAME\n"  // create a new frame for the function
          "PUSHFRAME\n"    // push the new frame onto the stack
          "DEFVAR LF@a\n"  // define local variable a
          "DEFVAR LF@b\n"  // define local variable b
          "DEFVAR LF@ta\n" // define local variable ta for type of a
          "DEFVAR LF@tb\n" // define local variable tb for type of b
          "POPS LF@b\n"    // pop the second argument into b
          "POPS LF@a\n"    // pop the first argument into a
          "TYPE LF@ta LF@a\n" // get the type of a into ta
          "TYPE LF@tb LF@b\n" // get the type of b into tb
          "JUMPIFEQ %conv_done LF@ta LF@tb\n" // if types are equal, jump to done
          "JUMPIFEQ %conv_a LF@ta string@int\n" // if a is int, jump to convert a
          "INT2FLOAT LF@b LF@b\n" // convert b to float
          "JUMP %conv_done\n" // jump to done
          "LABEL %conv_a\n" // label for converting a
          "INT2FLOAT LF@a LF@a\n" // convert a to float
          "LABEL %conv_done\n" // label for done
          "PUSHS LF@a\n" // push a back onto the stack
          "PUSHS LF@b\n" // push b back onto the stack
          "POPFRAME\n"   // pop the frame
          "RETURN\n",stdout); // return from the function
}
static void genHelperAdd(void) {
    fputs("LABEL $$add\n"
          "CALL $$conv\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@b\n"
          "DEFVAR LF@ta\n"
          "POPS LF@b\n"
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"
          "JUMPIFEQ %add_str LF@ta string@string\n"
          "ADD LF@a LF@a LF@b\n"
          "JUMP %add_done\n"
          "LABEL %add_str\n"
          "CONCAT LF@a LF@a LF@b\n"
          "LABEL %add_done\n"
          "PUSHS LF@a\n"
          "POPFRAME\n"
          "RETURN\n",stdout);
}
static void genHelperDiv(void) {
    fputs("LABEL $$div\n"
          "CALL $$conv\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@b\n"
          "DEFVAR LF@ta\n"
          "POPS LF@b\n"
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"
          "JUMPIFEQ %div_int LF@ta string@int\n"
          "DIV LF@a LF@a LF@b\n"
          "JUMP %div_done\n"
          "LABEL %div_int\n"
          "IDIV LF@a LF@a LF@b\n"
          "LABEL %div_done\n"
          "PUSHS LF@a\n"
          "POPFRAME\n"
          "RETURN\n",stdout);
}
static void genHelperNeg(void) {
    fputs("LABEL $$neg\n"
          "CREATEFRAME\n"
          "PUSHFRAME\n"
          "DEFVAR LF@a\n"
          "DEFVAR LF@ta\n"
          "POPS LF@a\n"
          "TYPE LF@ta LF@a\n"
          "JUMPIFEQ %neg_int LF@ta string@int\n"
          "SUB LF@a float@0x0p+0 LF@a\n"
          "JUMP %neg_done\n"
          "LABEL %neg_int\n"
          "SUB LF@a int@0 LF@a\n"
          "LABEL %neg_done\n"
          "PUSHS LF@a\n"
          "POPFRAME\n"
          "RETURN\n",stdout);
}
