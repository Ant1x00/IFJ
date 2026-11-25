#include <stdio.h>
#include "symtable.h"
#include <string.h>
#include <malloc.h>
#include "error.h"

static char *copyString(const char *s) {
    char *c = malloc(strlen(s) + 1);
    if (c) strcpy(c, s);
    return c;
}

void scopeStackInit(scopeStackS *s) {
    s->top = NULL;
}

bool scopeStackEmpty(scopeStackS *s) {
    return s->top == NULL;
}

int scopeStackPush(scopeStackS *s) {
    scopeNodeS *push = (scopeNodeS*)calloc(1,sizeof(scopeNodeS));
    if(push == NULL)
        return ERR_INTERNAL;
    symTableInit(&push->table);
    push->next = s->top;
    s->top = push;
    return 0;
}

int scopeStackInsert(scopeStackS *s, const char *name, symKind kind, valType type) {
    if(scopeStackEmpty(s)) return ERR_INTERNAL;
    int retVal = symTableInsert(&s->top->table, name, kind, type);
    return retVal;
}

symNodeS *scopeStackLookUp(scopeStackS *s, const char *name) {
    scopeNodeS *tmp = s->top;
    while(tmp != NULL) {
        symNodeS *retVal = symTableLookUp(&tmp->table, name);
        if(retVal != NULL) return retVal;
        tmp = tmp->next;
    }
    return NULL;
}

void scopeStackPop(scopeStackS *s) {
    if(scopeStackEmpty(s))
        return;
    scopeNodeS *pop = s->top;
    s->top = pop->next;
    symTableFree(&pop->table);
    free(pop);
}

void scopeStackFree(scopeStackS *s) {
    while(!scopeStackEmpty(s)) {
        scopeStackPop(s);
    }
}

// Look up for a node with given name
static symNodeS *symNodeLookUp(symNodeS *n, const char *name) {
    if(n == NULL) return NULL;

    int cmp = strcmp(name, n->name);
    if(cmp == 0) return n;
    if(cmp < 0)
        n = symNodeLookUp(n->left, name);
    if(cmp > 0)
        n = symNodeLookUp(n->right, name);
    return n;
}

symNodeS *symTableLookUp(symTableS *t, const char *name) {
    return symNodeLookUp(t->root, name);
}

// Initiation of symtable 
void symTableInit(symTableS *t) {
    t->root = NULL;
}

static int symNodeHigh(symNodeS *node) {
    if(node == NULL) return 0;
    return node->height;
}

static symNodeS *rightRotate(symNodeS *node){
    symNodeS *tmp = node;
    node = node->left;
    tmp->left = node->right;
    node->right = tmp;
    tmp->height = 1 + (symNodeHigh(tmp->left) > symNodeHigh(tmp->right) ? 
                        symNodeHigh(tmp->left): symNodeHigh(tmp->right));
    node->height = 1 + (symNodeHigh(node->left) > symNodeHigh(node->right) ? 
                        symNodeHigh(node->left): symNodeHigh(node->right));
    return node;
}

static symNodeS *leftRotate(symNodeS *node) {
    symNodeS *tmp = node;
    node = node->right;
    tmp->right = node->left;
    node->left = tmp;
    tmp->height = 1 + (symNodeHigh(tmp->left) > symNodeHigh(tmp->right) ? 
                        symNodeHigh(tmp->left): symNodeHigh(tmp->right));
    node->height = 1 + (symNodeHigh(node->left) > symNodeHigh(node->right) ? 
                        symNodeHigh(node->left): symNodeHigh(node->right));
    return node;
}

static symNodeS *symNodeRotate(symNodeS *node, int hight) {
    if(hight == 2 && symNodeHigh(node->left->left) - symNodeHigh(node->left->right) > 0) {
        node = rightRotate(node);
        return node;
    }
    if(hight == 2 && symNodeHigh(node->left->left) - symNodeHigh(node->left->right) < 0) {
        node->left = leftRotate(node->left);
        node = rightRotate(node);
        return node;
    }
    if(hight == -2 && symNodeHigh(node->right->left) - symNodeHigh(node->right->right) < 0) {
        node = leftRotate(node);
        return node;
    }
    
    if(hight == -2 && symNodeHigh(node->right->left) - symNodeHigh(node->right->right) > 0) {
        node->right = rightRotate(node->right);
        node = leftRotate(node);
        return node;
    }
    return node;
}

// Insert val/var 
static symNodeS *symNodeInsert(symNodeS *node, const char *name, symKind kind, valType type, int *error) {
    if(node == NULL) {
        symNodeS *n = (symNodeS*)calloc(1, sizeof(symNodeS));
        if(n == NULL) {
            *error = ERR_INTERNAL;
            return NULL;
        }
        
        n->name = copyString(name);
        if(n->name == NULL) {
            free(n);
            *error = ERR_INTERNAL;
            return NULL;
        } 
        n->kind = kind;
        n->type = type;
        n->defined = false;
        n->height = 1;
        n->left = NULL;
        n->right = NULL;

        return n;
    }
    int cmp = strcmp(name, node->name);
    if(cmp < 0) {
        node->left = symNodeInsert(node->left, name, kind, type, error);
    }
    else if (cmp > 0) {
        node->right = symNodeInsert(node->right, name, kind, type, error);
    }
    else {
        *error = ERR_SEM_REDEF;
        return node;
    }
    node->height = 1 + (symNodeHigh(node->left) > symNodeHigh(node->right) ? 
                        symNodeHigh(node->left): symNodeHigh(node->right));
    int factor;
    factor = symNodeHigh(node->left) - symNodeHigh(node->right);
    if(factor > 1 || factor < -1) 
        return symNodeRotate(node, factor);
    return node; 
}


int symTableInsertFunc(symTableS *t, const char *name, 
                       valType returnType, int paramCount, 
                       const valType *paramTypes, bool explicitReturnType,
                       bool isBuiltIn, bool isMain) {

    int error = symTableInsert(t, name, SYM_FUNC, returnType);
    if (error != 0) 
        return error;

    symNodeS *node = symTableLookUp(t, name);
    node->paramCount = paramCount;
    node->explicitReturnType = explicitReturnType;
    node->isMain = isMain;
    node->isBuiltIn = isBuiltIn;
    
    node->paramTypes = NULL;
    if (paramCount > 0) {
        node->paramTypes = malloc(paramCount * sizeof(valType));
        if(node->paramTypes == NULL) return ERR_INTERNAL;
        for (int i = 0; i < paramCount; i++) {
            node->paramTypes[i] = paramTypes[i];
        }
    }

    return 0;
}

int symTableAddBuiltIns(symTableS *t) {
    int err = 0;

    if ((err = symTableInsertFunc(t, "print", TYPE_UNIT, 1, (valType[]){TYPE_ANY}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readLine", TYPE_STRING, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readInt", TYPE_INT, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readDouble", TYPE_DOUBLE, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "toStr", TYPE_STRING, 1, (valType[]){TYPE_ANY}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "toInt", TYPE_INT, 1, (valType[]){TYPE_DOUBLE}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "strLength", TYPE_INT, 1, (valType[]){TYPE_STRING}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "subStr", TYPE_STRING, 3, (valType[]){TYPE_STRING, TYPE_INT, TYPE_INT}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "ord", TYPE_INT, 2, (valType[]){TYPE_STRING, TYPE_INT}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "chr", TYPE_STRING, 1, (valType[]){TYPE_INT}, true, true, false)) != 0) return err;

    return 0;
}

int symTableInsert(symTableS *t, const char *name, symKind kind, valType type) {
    int error = 0;
    t->root = symNodeInsert(t->root, name, kind, type, &error); 
    return error;
}

static void symNodeFree(symNodeS *n) {
    if(n != NULL) {
        // Check left and right
        symNodeFree(n->left);
        symNodeFree(n->right);
        // Free allocated memory
        free(n->name);
        free(n->paramTypes);
        free(n);
    }
}

// Free symtable 
void symTableFree(symTableS *t) {
    symNodeFree(t->root);
    t->root = NULL;
}