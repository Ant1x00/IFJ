/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Semantic analysis of AST
 *
 * @author xsvobol01 <Jméno Příjmení>
 */


#include "ast.h"
#include "symtable.h"
#include "seman.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

static scopeStackS scopes;
static symTableS funcs;          // table of functions (whole analysis)
static astNode *curFunc;         // function whose body is checked

// Is the type numeric (Int or Double)
static bool isNum(valType type){
    return type == TYPE_INT || type == TYPE_DOUBLE;
}

// Is the type not known yet (no annotation)
static bool isUnknown(valType type){
    return type == TYPE_UNKNOWN;
}

// Can a value of type actual be used where expected is required
// (unknown type matches anything, Int is widened to Double)
static bool compatible(valType expected, valType actual){
    if (isUnknown(expected) || isUnknown(actual)){return true;}
    if (expected == actual){return true;}
    return expected == TYPE_DOUBLE && actual == TYPE_INT;
}

// Checks one node and its children, type of the expression -> *vType,
// returns 0 or the error code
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
            valType funTmp = TYPE_UNIT;
            curFunc = astN;
            int funStack = scopeStackPush(&scopes);
            if (funStack != 0){return funStack;}
            for (astNode* temp = astN->left; temp != NULL; temp = temp->next){
                int res = scopeStackInsert(&scopes, temp->name, SYM_PARAM, temp->declType);
                if (res != 0){return res;}
            }
            int resu = semNode(astN->right, &funTmp);
            if (resu != 0){return resu;}
            if (astN->right != NULL && astN->right->kind != AST_BLOCK){
                if (isUnknown(astN->declType)){
                    symNodeS *f = symTableLookUp(&funcs, astN->name);
                    if (f != NULL){f->type = funTmp;}
                }
                else if (astN->declType != TYPE_UNIT &&
                         !compatible(astN->declType, funTmp)){
                    return ERR_SEM_TYPE;
                }
            }
            scopeStackPop(&scopes);
            curFunc = NULL;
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
            if (isUnknown(astN->declType)){endType = varlType;}
            else if (compatible(astN->declType, varlType)){endType = astN->declType;}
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
            if (!compatible(tempSN->type, tempVa)){return ERR_SEM_TYPE;}
            return 0;
        }
        case AST_CALL: {
            symNodeS *f = symTableLookUp(&funcs, astN->name);
            if (f == NULL){return ERR_SEM_UNDEF;}
            if (curFunc != NULL && strcmp(curFunc->name, astN->name) == 0 &&
                isUnknown(curFunc->declType)){
                return ERR_SEM_TYPE;
            }
            int i = 0;
            for (astNode *arg = astN->left; arg != NULL; arg = arg->next){
                if (i >= f->paramCount){return ERR_SEM_PARAM;}
                valType argType;
                int e = semNode(arg, &argType);
                if (e != 0){return e;}
                if (f->paramTypes[i] != TYPE_ANY && !compatible(f->paramTypes[i], argType)){
                    return ERR_SEM_PARAM;
                }
                i++;
            }
            if (i != f->paramCount){return ERR_SEM_PARAM;}
            *vType = f->type;
            astN->exprType = *vType;
            return 0;
        }
        case AST_IF: {
            valType ifType;
            int err = semNode(astN->left, &ifType);
            if (err != 0){return err;}
            if (ifType != TYPE_BOOL && !isUnknown(ifType)){return ERR_SEM_TYPE;}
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
            if (whiType != TYPE_BOOL && !isUnknown(whiType)){return ERR_SEM_TYPE;}
            int wER = semNode(astN->right, &whiType);
            if (wER != 0){return wER;}
            return 0;
        }
        case AST_RETURN: {
            valType declared = curFunc != NULL ? curFunc->declType : TYPE_UNKNOWN;
            if (isUnknown(declared)){return ERR_SEM_TYPE;}
            valType retType = TYPE_UNIT;
            if (astN->left != NULL){
                int e = semNode(astN->left, &retType);
                if (e != 0){return e;}
            }
            if (declared == TYPE_UNIT){return 0;}
            if (astN->left == NULL){return ERR_SEM_TYPE;}
            if (!compatible(declared, retType)){return ERR_SEM_TYPE;}
            return 0;
        }
        case AST_BINOP: {
            valType leftVal, rightVal, tempVal;
            int l = semNode(astN->left, &leftVal);
            if (l != 0){return l;}
            int r = semNode(astN->right, &rightVal);
            if (r != 0){return r;}
            bool unknown = isUnknown(leftVal) || isUnknown(rightVal);
            switch (astN->op) {
                case TOKEN_PLUS:
                    if (rightVal == TYPE_STRING && leftVal == TYPE_STRING){
                        tempVal = TYPE_STRING;
                        break;
                    }
                case TOKEN_MINUS:
                case TOKEN_MUL:
                case TOKEN_DIV:
                    if (unknown){tempVal = TYPE_UNKNOWN; break;}
                    if (!isNum(rightVal) || !isNum(leftVal)){return ERR_SEM_TYPE;}
                    tempVal = (rightVal == TYPE_INT && leftVal == TYPE_INT) ? TYPE_INT : TYPE_DOUBLE;
                    break;
                case TOKEN_LESS:
                case TOKEN_LESS_EQUAL:
                case TOKEN_GREATER:
                case TOKEN_GREATER_EQUAL:
                    if (!unknown && !(isNum(rightVal) && isNum(leftVal)) &&
                        !(rightVal == TYPE_STRING && leftVal == TYPE_STRING)){return ERR_SEM_TYPE;}
                    tempVal = TYPE_BOOL;
                    break;
                case TOKEN_EQUAL:
                case TOKEN_NOT_EQUAL:
                    if (!unknown && !(isNum(rightVal) && isNum(leftVal)) &&
                        rightVal != leftVal){return ERR_SEM_TYPE;}
                    tempVal = TYPE_BOOL;
                    break;
                case TOKEN_AND:
                case TOKEN_OR:
                    if ((rightVal != TYPE_BOOL && !isUnknown(rightVal)) ||
                        (leftVal != TYPE_BOOL && !isUnknown(leftVal))){return ERR_SEM_TYPE;}
                    tempVal = TYPE_BOOL;
                    break;
                default:
                    return ERR_INTERNAL;
            }
            *vType = tempVal;
            astN->exprType = tempVal;
            return 0;
        }
        case AST_UNOP: {
            valType oneVal;
            int o = semNode(astN->left, &oneVal);
            if (o != 0){return o;}
            if (astN->op == TOKEN_NOT && (oneVal == TYPE_BOOL || isUnknown(oneVal))){
                *vType = TYPE_BOOL;
            }
            else if ((astN->op == TOKEN_PLUS || astN->op == TOKEN_MINUS) &&
                     (isNum(oneVal) || isUnknown(oneVal))){
                *vType = oneVal;
            }
            else {return ERR_SEM_TYPE;}
            astN->exprType = *vType;
            return 0;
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

// Pass 1: inserts headers of all user functions to the table of functions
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
        int err = symTableInsertFunc(&funcs, f->name, f->declType, count, types,
                                     f->declType != TYPE_UNKNOWN, false, f->isMain);
        free(types);   
        if (err != 0){return err;}
    }
    return 0;
}

// Checks rules for @main: exactly one, no parameters, returns Unit
static int checkMain(astNode *program){
    astNode *mainF = NULL;
    for (astNode *f = program->left; f != NULL; f = f->next){
        if (!f->isMain){continue;}
        if (mainF != NULL){return ERR_SEM_REDEF;}     // more than one @main
        mainF = f;
    }
    if (mainF == NULL){return ERR_SEM_UNDEF;}          // no @main
    if (mainF->left != NULL){return ERR_SEM_PARAM;}    // @main with parameters
    if (!isUnknown(mainF->declType) && mainF->declType != TYPE_UNIT){
        return ERR_SEM_TYPE;                           // @main returning a value
    }
    return 0;
}

// Entry point of the semantic analysis, returns 0 or the error code
int semantic(astNode* ast){
    valType temp;
    scopeStackInit(&scopes);
    symTableInit(&funcs);
    curFunc = NULL;
    int result = symTableAddBuiltIns(&funcs);
    if (result == 0){result = collectFuncs(ast);}     // pass 1: headers
    if (result == 0){result = checkMain(ast);}        // @main rules
    if (result == 0){result = semNode(ast, &temp);}   // pass 2: bodies
    scopeStackFree(&scopes);
    symTableFree(&funcs);
    return result;
}
