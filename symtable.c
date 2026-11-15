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

// Initiation of symtable 
void *symInit(symTableS *t) {
    t->root = NULL;
}

// Insert val/var 
symNodeS *symTableInsert(symNodeS *node, const char *name, symKind kind, valType type, int *error) {
    if(node == NULL) {
        symNodeS *new = (symNodeS*)calloc(1, sizeof(symNodeS));
        if(new == NULL) return ERR_INTERNAL;
        
        new->name = copyString(name);
        if(new->name == NULL) {
            free(new);
            *error = ERR_INTERNAL;
            return NULL;
        } 
        new->kind = kind;
        new->type = type;
        new->defined = false;
        new->height = 1;
        new->left = NULL;
        new->right = NULL;

        return new;
    }
    int cmp = strcmp(name, node);
    if(cmp < 0) {
        node->left = symTableInsert(node->left, name, kind, type, error);
    }
    else if (cmp > 0) {
        node->right = symTableInsert(node->right, name, kind, type, error);
    }
    else {
        *error = ERR_SEM_REDEF;
        return node;
    }
    return node; 
}

// Look up for a node with given name
symNodeS *symNodeLookUp(symTableS *t, const char *name) {
    if(t->root != NULL) {

    }   
}



// Free symtable 
void symTableFree(symTableS *t) {
    if(t->root != NULL) {
        if(t->root->left != NULL) {

        }
    }
}