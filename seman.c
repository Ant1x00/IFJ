/**
 *  IFJ 2026/27
 * 
 * Semanthic analysis of ast
 * 
 * @author xsvobol01
 */

#include "ast.h"
#include "symtable.h"
#include <stdlib.h>

static scopeStackS scopes;



int semantic(astNode* astN, valType* vType){
    if (astN == NULL){
        return 0;
    }
    switch (astN->kind) {
        case AST_PROGRAM: break;
        case AST_FUNC: break;
        case AST_PARAM: break;
        case AST_BLOCK: {
            int repStack = scopeStackPush(&scopes);
            if (repStack != 0){return 99;}
            valType tmpStackT;
            
        }
        case AST_VAR: {
            valType varType;
            int v = semantic(astN->left, &varType);
            if (v != 0){return v;}
            if (astN->declType != TYPE_UNKNOWN && astN->declType != varType){return 6;}
            return scopeStackInsert(&scopes, astN->name, SYM_VAR, varType);
        }
        case AST_VAL: {
            valType varType;
            int v = semantic(astN->left, &varType);
            if (v != 0){return v;}
            if (astN->declType != TYPE_UNKNOWN && astN->declType != varType){return 6;}
            return scopeStackInsert(&scopes, astN->name, SYM_VAL, varType);
        }
        case AST_ASSIGN: break;
        case AST_CALL: break;
        case AST_IF: break;
        case AST_WHILE: break;
        case AST_RETURN: break;
        case AST_BINOP: {
            valType leftVal, rightVal;
            int l = semantic(astN->left, &leftVal);
            if (l != 0){return l;}
            int r = semantic(astN->right, &rightVal);
            if (r != 0){return r;}
            if (leftVal != rightVal){return 6;}
            *vType = leftVal;
            return 0;
        }
        case AST_UNOP: {
            valType oneVal;
            int o = semantic(astN->left, &oneVal);
            if (o != 0){return o;}
            if (astN->op == TOKEN_NOT && oneVal == TYPE_BOOL){*vType = oneVal; return 0;}
            else if ((astN->op == TOKEN_PLUS || astN->op == TOKEN_MINUS) && (oneVal == TYPE_INT || oneVal == TYPE_DOUBLE)){*vType = oneVal; return 0;}
            else{return 6;}
        }
        case AST_LITERAL: {
            switch (astN->op) {
                case TOKEN_NUM: *vType = TYPE_INT; break;
                case TOKEN_DOUBLE_NUM: *vType = TYPE_DOUBLE; break;
                case TOKEN_STRING: *vType = TYPE_STRING; break;
                case TOKEN_TRUE:
                case TOKEN_FALSE: *vType = TYPE_BOOL; break;
                case TOKEN_UNIT: *vType = TYPE_UNIT; break;
                default: return 0;
            }
            return 0;
        }
        case AST_ID: {
            symNodeS* tempP = scopeStackLookUp(&scopes, astN->name);
            if (tempP == NULL){return 3;}
            *vType = tempP->type;
            return 0;
        }
        default: break;
    }
    return 0;
}