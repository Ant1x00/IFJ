/**
 *  IFJ 2026/27
 * 
 * Semantic analysis of ast
 * 
 * @author xsvobol01
 */

#include "ast.h"
#include "symtable.h"
#include "seman.h"
#include "error.h"
#include <stdlib.h>

static scopeStackS scopes;
static symTableS funcs;
static valType curRetType;

bool isNum(valType type){
    if (type == TYPE_INT || type == TYPE_DOUBLE){return true;}
    else {return false;}
}

static int semNode(astNode* astN, valType* vType){
    if (astN == NULL){
        return 0;
    }
    switch (astN->kind) {
        case AST_PROGRAM: {
            valType prTp;
            for (astNode* tmp = astN->left; tmp != NULL; tmp = tmp->next){
                int rs = semNode(tmp, &prTp);
                if (rs != 0){return rs;}
            }
            return 0;
        }
        case AST_FUNC: {
            valType funTmp;
            curRetType = (astN->declType == TYPE_UNKNOWN) ? TYPE_UNIT : astN->declType;
            int funStack = scopeStackPush(&scopes);
            if (funStack != 0){return funStack;}
            for (astNode* temp = astN->left; temp != NULL; temp = temp->next){
                int res = scopeStackInsert(&scopes, temp->name, SYM_PARAM, temp->declType);
                if (res != 0){return res;}
            }
            int resu = semNode(astN->right, &funTmp);
            if (resu != 0){return resu;}
            if (astN->right != NULL && astN->right->kind != AST_BLOCK &&
                funTmp != curRetType &&
                !(curRetType == TYPE_DOUBLE && funTmp == TYPE_INT)){
                return ERR_SEM_TYPE;
            }
            scopeStackPop(&scopes);
            return 0;
        }
        case AST_PARAM: break;
        case AST_BLOCK: {
            int repStack = scopeStackPush(&scopes);
            if (repStack != 0){return repStack;}
            valType tmpStackT;
            for (astNode* stmt = astN->left; stmt != NULL; stmt = stmt->next){
                int b = semNode(stmt, &tmpStackT);
                if (b != 0){return b;}
            }
            scopeStackPop(&scopes);
            return 0;
        }
        case AST_VAR:
        case AST_VAL: {
            valType varlType, endType;
            int v = semNode(astN->left, &varlType);
            if (v != 0){return v;}
            if (astN->declType == TYPE_UNKNOWN){endType = varlType;}
            else if (astN->declType == varlType){endType = astN->declType;}
            else if (astN->declType == TYPE_DOUBLE && varlType == TYPE_INT){endType = TYPE_DOUBLE;}
            else {return ERR_SEM_TYPE;}
            return scopeStackInsert(&scopes, astN->name, astN->kind == AST_VAL ? SYM_VAL : SYM_VAR, endType);
        }
        case AST_ASSIGN: {
            symNodeS* tempSN = scopeStackLookUp(&scopes, astN->name);
            if (tempSN == NULL){return ERR_SEM_UNDEF;}
            valType tempVa;
            if (tempSN->kind == SYM_VAL || tempSN->kind == SYM_PARAM){return ERR_SEM_ASSIGN;}
            int err = semNode(astN->left, &tempVa);
            if (err != 0){return err;}
            if (tempVa != tempSN->type && !(tempSN->type ==TYPE_DOUBLE && tempVa == TYPE_INT)) {return ERR_SEM_TYPE;}
            return 0;
        }
        case AST_CALL: {
            symNodeS* err = symTableLookUp(&funcs, astN->name);
            if (err == 0){return ERR_SEM_UNDEF;}

            int i = 0;
            for (astNode *arg = astN->left; arg != NULL; arg = arg->next) {
                if(i >= err->paramCount){return ERR_SEM_PARAM;}
                valType argType;
                int e = semNode(arg, &argType);
                if(e != 0){return e;};
                if(err->paramTypes[i] != TYPE_ANY && err->paramTypes[i] != argType){return ERR_SEM_PARAM;}
                i++;
            }
            if(i != err->paramCount){return ERR_SEM_PARAM;}
            *vType = (err->type == TYPE_UNKNOWN) ? TYPE_UNIT: err->type;
            astN->exprType = *vType;
            return 0;
        } 
        case AST_IF: {
            valType ifType;
            int err = semNode(astN->left, &ifType);
            if (err != 0){return err;}
            if (ifType != TYPE_BOOL){return ERR_SEM_TYPE;}
            int erR = semNode(astN->right, &ifType);
            if (erR != 0){return erR;}
            int eRr = semNode(astN->third, &ifType);
            if (eRr != 0){return eRr;}
            return 0;
        }
        case AST_WHILE: {
            valType whiType;
            int wEr = semNode(astN->left, &whiType);
            if (wEr != 0){return wEr;}
            if (whiType != TYPE_BOOL){return ERR_SEM_TYPE;}
            int wER = semNode(astN->right, &whiType);
            if (wER != 0){return wER;}
            return 0;
        }
        case AST_RETURN: {
            valType retType = TYPE_UNIT;
            if(astN->left != NULL) {
                int e = semNode(astN->left, &retType);
                if (e != 0){return e;}
            }
            if (retType != curRetType &&
                !(curRetType == TYPE_DOUBLE && retType == TYPE_INT)){
                return ERR_SEM_TYPE;
            }
            return 0;
        }
        case AST_BINOP: {
            valType leftVal, rightVal, tempVal;
            int l = semNode(astN->left, &leftVal);
            if (l != 0){return l;}
            int r = semNode(astN->right, &rightVal);
            if (r != 0){return r;}
            switch (astN->op) {
                case TOKEN_PLUS: {
                    if (rightVal == TYPE_STRING && leftVal == TYPE_STRING){
                        tempVal = rightVal;
                        break;
                    }
                }
                case TOKEN_MINUS:
                case TOKEN_MUL:
                case TOKEN_DIV: {
                    if (!isNum(rightVal) || !isNum(leftVal)){return ERR_SEM_TYPE;}
                    else if (rightVal == TYPE_INT && leftVal == TYPE_INT){tempVal = TYPE_INT; break;}
                    else {tempVal = TYPE_DOUBLE; break;}
                }
                case TOKEN_LESS:
                case TOKEN_LESS_EQUAL:
                case TOKEN_GREATER:
                case TOKEN_GREATER_EQUAL: {
                    if (!(isNum(rightVal) && isNum(leftVal)) &&
                        !(rightVal == TYPE_STRING && leftVal == TYPE_STRING)){return ERR_SEM_TYPE;}
                    else {tempVal = TYPE_BOOL; break;}
                }
                case TOKEN_EQUAL:
                case TOKEN_NOT_EQUAL:
                    if ((isNum(rightVal) && isNum(leftVal)) || (rightVal == leftVal)){tempVal = TYPE_BOOL; break;}
                    else {return ERR_SEM_TYPE;}
                case TOKEN_AND:
                case TOKEN_OR:
                    if (rightVal != TYPE_BOOL || leftVal != TYPE_BOOL){return ERR_SEM_TYPE;}
                    else {tempVal = rightVal; break;}
                default: {return ERR_INTERNAL;}
            }
            *vType = tempVal;
            astN->exprType = tempVal;
            return 0;
        }
        case AST_UNOP: {
            valType oneVal;
            int o = semNode(astN->left, &oneVal);
            if (o != 0){return o;}
            if (astN->op == TOKEN_NOT && oneVal == TYPE_BOOL){
                *vType = oneVal;
                astN->exprType = *vType;
                return 0;}
            else if ((astN->op == TOKEN_PLUS || astN->op == TOKEN_MINUS) && (oneVal == TYPE_INT || oneVal == TYPE_DOUBLE)){
                *vType = oneVal;
                astN->exprType = *vType;
                return 0;}
            else{return ERR_SEM_TYPE;}
        }
        case AST_LITERAL: {
            switch (astN->op) {
                case TOKEN_NUM: *vType = TYPE_INT; break;
                case TOKEN_DOUBLE_NUM: *vType = TYPE_DOUBLE; break;
                case TOKEN_STRING: *vType = TYPE_STRING; break;
                case TOKEN_TRUE:
                case TOKEN_FALSE: *vType = TYPE_BOOL; break;
                case TOKEN_UNIT: *vType = TYPE_UNIT; break;
                default: return ERR_INTERNAL;
            }
            astN->exprType = *vType;
            return 0;
        }
        case AST_ID: {
            symNodeS* tempP = scopeStackLookUp(&scopes, astN->name);
            if (tempP == NULL){return ERR_SEM_UNDEF;}
            *vType = tempP->type;
            astN->exprType = *vType;
            return 0;
        }
        default: break;
    }
    return 0;
}

static int collectFuncs(astNode *program){
    for (astNode *f = program->left; f != NULL; f = f->next){
        // count parameters
        int count = 0;
        for (astNode *p = f->left; p != NULL; p = p->next){count++;}
        // types of parameters
        valType *types = NULL;
        if (count > 0){
            types = malloc(count * sizeof(valType));
            if (types == NULL){return ERR_INTERNAL;}
            int i = 0;
            for (astNode *p = f->left; p != NULL; p = p->next){types[i++] = p->declType;}
        }
        // redefinition (also of a built-in function) -> ERR_SEM_REDEF
        int err = symTableInsertFunc(&funcs, f->name, f->declType, count, types,
                                     f->declType != TYPE_UNKNOWN, false, f->isMain);
        free(types);   // symTableInsertFunc copies the array
        if (err != 0){return err;}
    }
    return 0;
}

int semantic(astNode* ast){
    valType temp;
    scopeStackInit(&scopes);
    symTableInit(&funcs);
    int result = symTableAddBuiltIns(&funcs);
    if (result == 0){result = collectFuncs(ast);}     // pass 1: headers
    if (result == 0){result = semNode(ast, &temp);}   // pass 2: bodies
    scopeStackFree(&scopes);
    symTableFree(&funcs);
    return result;
}