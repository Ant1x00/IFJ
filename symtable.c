/**
 * Implementace překladače imperativního jazyka IFJ26
 * IFJ 2026/27
 *
 * Table of symbols implemented as a height-balanced binary search
 * tree (AVL) and a stack of scopes (one table for every block).
 * 
 * @author xantalm00 <Jméno Příjmení>
 */
#include <stdio.h>
#include "symtable.h"
#include <string.h>
#include "error.h"
#include <stdlib.h>

// Returns a copy of string s, NULL if allocation failed
static char *copyString(const char *s) {
    char *c = malloc(strlen(s) + 1);
    if (c) strcpy(c, s);
    return c;
}

// Initializes an empty stack of scopes
void scopeStackInit(scopeStackS *s) {
    s->top = NULL;
}

// Returns true if there is no scope
bool scopeStackEmpty(scopeStackS *s) {
    return s->top == NULL;
}

// Opens a new scope (start of a block) with an empty table
int scopeStackPush(scopeStackS *s) {
    scopeNodeS *push = (scopeNodeS*)calloc(1,sizeof(scopeNodeS));
    if(push == NULL)
        return ERR_INTERNAL;
    symTableInit(&push->table);
    push->next = s->top;
    s->top = push;
    return 0;
}

// Inserts a symbol to the current (top) scope,
// returns ERR_SEM_REDEF if it already exists in this scope
int scopeStackInsert(scopeStackS *s, const char *name, symKind kind, valType type) {
    if(scopeStackEmpty(s)) return ERR_INTERNAL;
    int retVal = symTableInsert(&s->top->table, name, kind, type);
    return retVal;
}

// Looks the symbol up from the innermost scope to the outermost,
// returns NULL if it is not defined
symNodeS *scopeStackLookUp(scopeStackS *s, const char *name) {
    scopeNodeS *tmp = s->top;
    while(tmp != NULL) {
        symNodeS *retVal = symTableLookUp(&tmp->table, name);
        if(retVal != NULL) return retVal;
        tmp = tmp->next;
    }
    return NULL;
}

// Closes the current scope (end of a block) and frees its table
void scopeStackPop(scopeStackS *s) {
    if(scopeStackEmpty(s))
        return;
    scopeNodeS *pop = s->top;
    s->top = pop->next;
    symTableFree(&pop->table);
    free(pop);
}

// Closes all scopes
void scopeStackFree(scopeStackS *s) {
    while(!scopeStackEmpty(s)) {
        scopeStackPop(s);
    }
}

// Searches the subtree by name (left = smaller, right = bigger)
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

// Returns node with given name, NULL if not found
symNodeS *symTableLookUp(symTableS *t, const char *name) {
    return symNodeLookUp(t->root, name);
}

// Initializes an empty table
void symTableInit(symTableS *t) {
    t->root = NULL;
}

// Height of subtree, 0 for empty
static int symNodeHigh(symNodeS *node) {
    if(node == NULL) return 0;
    return node->height;
}

// Right rotation: left child becomes the root of subtree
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

// Left rotation: right child becomes the root of subtree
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

// Rebalances node with balance factor +-2 (cases LL, LR, RR, RL),
// returns the new root of subtree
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

// Inserts a new node recursively and rebalances on the way back,
// *error = ERR_SEM_REDEF if name exists, ERR_INTERNAL if malloc failed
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

// Inserts a function and its signature (types of parameters are copied)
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

// Inserts all built-in functions of IFJ26
int symTableAddBuiltIns(symTableS *t) {
    int err = 0;

    if ((err = symTableInsertFunc(t, "print", TYPE_UNIT, 1, (valType[]){TYPE_ANY}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readLine", TYPE_STRING, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readInt", TYPE_INT, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "readDouble", TYPE_DOUBLE, 0, NULL, true, true, false)) != 0) return err;
    // [AI] Claude (Anthropic): built-in readBoolean for BOOLTHEN,
    // prompt: "pridaj readBoolean do vstavanych funkcii"
    if ((err = symTableInsertFunc(t, "readBoolean", TYPE_BOOL, 0, NULL, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "toStr", TYPE_STRING, 1, (valType[]){TYPE_ANY}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "toInt", TYPE_INT, 1, (valType[]){TYPE_DOUBLE}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "strLength", TYPE_INT, 1, (valType[]){TYPE_STRING}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "subStr", TYPE_STRING, 3, (valType[]){TYPE_STRING, TYPE_INT, TYPE_INT}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "ord", TYPE_INT, 2, (valType[]){TYPE_STRING, TYPE_INT}, true, true, false)) != 0) return err;
    if ((err = symTableInsertFunc(t, "chr", TYPE_STRING, 1, (valType[]){TYPE_INT}, true, true, false)) != 0) return err;

    return 0;
}

// Inserts a symbol (variable, val, parameter), returns error code
int symTableInsert(symTableS *t, const char *name, symKind kind, valType type) {
    int error = 0;
    t->root = symNodeInsert(t->root, name, kind, type, &error); 
    return error;
}

// Frees subtree in postorder (children first)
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

// Frees the whole table
void symTableFree(symTableS *t) {
    symNodeFree(t->root);
    t->root = NULL;
}